#include "PlaygroundGameInstance.h"

#include "PlaygroundHUD.h"
#include "PlaygroundGameMode.h"
#include "Engine/Engine.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSessionSettings.h"
#include "TimerManager.h"

namespace
{
    const FName ProjectKey(TEXT("TDIH"));
    // Bump when changing the playground's network protocol or incompatible content.
    const FString ProjectVersion(TEXT("TheDayIsHere-Win64-Survivors-v1"));

    bool Compatible(const FOnlineSessionSearchResult& Result)
    {
        const auto& Settings = Result.Session.SessionSettings;
        FString Version;
        return Result.IsValid() && Settings.Get(ProjectKey, Version) && Version == ProjectVersion
            && Settings.bUseLobbiesIfAvailable && Settings.bUsesPresence
            && Settings.bAllowJoinViaPresenceFriendsOnly && !Settings.bIsLANMatch;
    }

    bool IsSteamDriver(UWorld* World)
    {
        const UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
        return Driver && Driver->GetClass()->GetPathName() == TEXT("/Script/SteamSockets.SteamSocketsNetDriver");
    }

    bool IsSteamFriend(const FUniqueNetId& Id)
    {
        const auto Friends = IOnlineSubsystem::Get()->GetFriendsInterface();
        return Id.GetType() == STEAM_SUBSYSTEM && Friends && Friends->IsFriend(0, Id, FString());
    }
}

void UPlaygroundGameInstance::Init()
{
    Super::Init();
    bSteamPlay = !GIsEditor && !FParse::Param(FCommandLine::Get(), TEXT("DirectLAN"));
    if (!bSteamPlay)
    {
#if UE_BUILD_DEVELOPMENT
        if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(), TEXT("TestPersistence")))
            LocalProfile = TEXT("TestOwner");
#endif
        return;
    }

    if (!GConfig->GetString(TEXT("Playground"), TEXT("Profile"), LocalProfile, GGameUserSettingsIni) || LocalProfile.IsEmpty())
    {
        LocalProfile = FGuid::NewGuid().ToString();
        GConfig->SetString(TEXT("Playground"), TEXT("Profile"), *LocalProfile, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    IOnlineSubsystem* Online = IOnlineSubsystem::Get();
    if (Online && Online->GetSubsystemName() == STEAM_SUBSYSTEM && Online->GetAppId() == TEXT("480"))
    {
        Sessions = Online->GetSessionInterface();
    }
    if (!Sessions)
    {
        SetStatus(TEXT("Offline. Play solo or sign in to Steam and restart."));
        return;
    }
    // Only the Steam process uses the Steam driver. LAN and PIE retain IpNetDriver.
    for (auto& Driver : GEngine->NetDriverDefinitions)
    {
        if (Driver.DefName == NAME_GameNetDriver)
        {
            Driver.DriverClassName = TEXT("/Script/SteamSockets.SteamSocketsNetDriver");
            Driver.DriverClassNameFallback = Driver.DriverClassName;
        }
    }
    SearchHandle = Sessions->AddOnFindFriendSessionCompleteDelegate_Handle(0,
        FOnFindFriendSessionCompleteDelegate::CreateUObject(this, &ThisClass::FriendFound));
    CreatedHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
        FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::Created));
    JoinedHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
        FOnJoinSessionCompleteDelegate::CreateUObject(this, &ThisClass::Joined));
    InviteHandle = Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(
        FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &ThisClass::InviteAccepted));
    GEngine->OnNetworkFailure().AddUObject(this, &ThisClass::NetworkFailed);
    GEngine->OnTravelFailure().AddUObject(this, &ThisClass::TravelFailed);
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::MapLoaded);
    if (Ready())
    {
        const auto Id = Online->GetIdentityInterface()->GetUniquePlayerId(0);
        if (Id)
        {
            OwnerSteamId = Id->ToString();
            GConfig->GetString(TEXT("Playground"), *(TEXT("LastHost_") + OwnerSteamId), LastHost, GGameUserSettingsIni);
        }
        SetStatus(TEXT("Steam online. Friends only."));
    }
}

void UPlaygroundGameInstance::Shutdown()
{
    if (Sessions)
    {
        GetTimerManager().ClearTimer(Timeout);
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
        FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
        Sessions->ClearOnFindFriendSessionCompleteDelegate_Handle(0, SearchHandle);
        Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreatedHandle);
        Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinedHandle);
        Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(InviteHandle);
        if (Sessions->GetNamedSession(NAME_GameSession)) Sessions->DestroySession(NAME_GameSession);
        Sessions.Reset();
    }
    Super::Shutdown();
}

void UPlaygroundGameInstance::SetStatus(const FString& Message)
{
    Status = Message;
    UE_LOG(LogTemp, Display, TEXT("Playground Steam | %s"), *Status);
}

FString UPlaygroundGameInstance::BuildLabel()
{
    return ProjectVersion;
}

void UPlaygroundGameInstance::ResumeForTravel()
{
    if (auto* PC = GetFirstLocalPlayerController())
    {
        if (auto* HUD = Cast<APlaygroundHUD>(PC->GetHUD())) HUD->SetMenu(false);
    }
}

void UPlaygroundGameInstance::RefreshHosts()
{
    if (bSearching || !Ready()) return;
    Hosts.Reset();
    Candidates.Reset();
    bSearching = true;
    bRejoining = false;
    SetStatus(TEXT("Checking Steam friends..."));
    auto Friends = IOnlineSubsystem::Get()->GetFriendsInterface();
    if (!Friends || !Friends->ReadFriendsList(0, EFriendsLists::ToString(EFriendsLists::InGamePlayers),
            FOnReadFriendsListComplete::CreateUObject(this, &ThisClass::FriendsRead)))
        FriendsRead(0, false, FString(), FString());
}

void UPlaygroundGameInstance::FriendsRead(int32 User, bool bSuccess, const FString& List, const FString& Error)
{
    if (!bSearching || !IsIdle()) return;
    TArray<TSharedRef<FOnlineFriend>> Friends;
    if (!bSuccess || !IOnlineSubsystem::Get()->GetFriendsInterface()->GetFriendsList(User, List, Friends))
    {
        bSearching = false;
        SetStatus(TEXT("Cannot read Steam friends. Check Steam and refresh."));
        return;
    }
    for (const auto& Friend : Friends) Candidates.Add(Friend->GetUserId());
    SearchNext();
}

void UPlaygroundGameInstance::SearchNext()
{
    // Steam supports one outstanding friend lookup per subsystem.
    if (!IsIdle() || Candidates.IsEmpty())
    {
        bSearching = false;
        SearchingFor.Reset();
        if (IsIdle()) SetStatus(Hosts.IsEmpty() ? TEXT("No matching hosts. Check the build and refresh.")
            : TEXT("Select a friend to join their world."));
        return;
    }
    SearchingFor = Candidates.Pop();
    Sessions->FindFriendSession(0, *SearchingFor);
}

void UPlaygroundGameInstance::FriendFound(int32 User, bool bSuccess, const TArray<FOnlineSessionSearchResult>& Results)
{
    if (!bSearching || !SearchingFor) return;
    if (IsIdle() && bSuccess)
    {
        for (const auto& Result : Results)
        {
            const auto& Owner = Result.Session.OwningUserId;
            if (Compatible(Result) && Owner && *Owner == *SearchingFor && IsSteamFriend(*Owner))
            {
                Hosts.Add(Result);
                break;
            }
        }
    }
    if (bRejoining && IsIdle())
    {
        bSearching = false;
        SearchingFor.Reset();
        if (Hosts.IsEmpty()) SetStatus(TEXT("Previous host unavailable. Try Join Friend."));
        else JoinHost(0);
        return;
    }
    SearchNext();
}

void UPlaygroundGameInstance::JoinHost(int32 Index)
{
    if (!Hosts.IsValidIndex(Index) || !IsIdle()) return;
    const auto& Result = Hosts[Index];
    if (Result.Session.NumOpenPublicConnections <= 0)
    {
        SetStatus(TEXT("This game is full. Refresh when a spot opens."));
        return;
    }
    InviteAccepted(true, 0, nullptr, Result);
}

void UPlaygroundGameInstance::RejoinHost()
{
    if (bSearching || !HasLastHost() || !Ready()) return;
    auto Id = IOnlineSubsystem::Get()->GetIdentityInterface()->CreateUniquePlayerId(LastHost);
    if (!Id || !Id->IsValid() || !IsSteamFriend(*Id))
    {
        SetStatus(TEXT("Last host is no longer available."));
        return;
    }
    Hosts.Reset();
    Candidates.Reset();
    Candidates.Add(Id.ToSharedRef());
    bSearching = bRejoining = true;
    SetStatus(TEXT("Looking for your last host..."));
    SearchNext();
}
bool UPlaygroundGameInstance::Ready()
{
    if (!Sessions || Phase != EPhase::Idle) return false;
    const auto Identity = IOnlineSubsystem::Get()->GetIdentityInterface();
    if (!Identity || Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn)
    {
        SetStatus(TEXT("Steam is offline. Sign in and try again."));
        return false;
    }
    if (Sessions->GetNamedSession(NAME_GameSession) || (GetWorld() && GetWorld()->GetNetMode() != NM_Standalone))
    {
        SetStatus(TEXT("Waiting for the previous session to close. Try again shortly."));
        return false;
    }
    return true;
}

void UPlaygroundGameInstance::HostSteam()
{
    if (!Ready()) return;
    const auto Id = IOnlineSubsystem::Get()->GetIdentityInterface()->GetUniquePlayerId(0);
    if (!Id || (!OwnerSteamId.IsEmpty() && OwnerSteamId != Id->ToString()))
    {
        SetStatus(TEXT("Steam account changed. Restart before hosting."));
        return;
    }
    OwnerSteamId = Id->ToString();
    // Link this local survivor to the authenticated account without replacing the pawn.
    GConfig->SetString(TEXT("Playground"), *(TEXT("Profile_") + OwnerSteamId), *LocalProfile, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    ResumeForTravel();
    FOnlineSessionSettings Settings;
    Settings.NumPublicConnections = 2;
    Settings.bShouldAdvertise = true;
    Settings.bUsesPresence = true;
    Settings.bUseLobbiesIfAvailable = true;
    Settings.bAllowInvites = true;
    Settings.bAllowJoinInProgress = true;
    Settings.bAllowJoinViaPresenceFriendsOnly = true;
    Settings.Set(ProjectKey, ProjectVersion, EOnlineDataAdvertisementType::ViaOnlineService);

    Phase = EPhase::Creating;
    SetStatus(TEXT("Creating a friends-only Steam lobby..."));
    GetTimerManager().SetTimer(Timeout, this, &ThisClass::TimedOut, 35.f);
    if (!Sessions->CreateSession(0, NAME_GameSession, Settings) && Phase == EPhase::Creating)
        Created(NAME_GameSession, false);
}

void UPlaygroundGameInstance::Created(FName Name, bool bSuccess)
{
    if (Name != NAME_GameSession || Phase != EPhase::Creating) return;
    GetTimerManager().ClearTimer(Timeout);
    if (!bSuccess)
    {
        ResetSession(TEXT("Could not create a lobby. Check Steam and press F5 to retry."));
        return;
    }
    FURL URL = GetWorld()->URL;
    if (!GetWorld()->Listen(URL) || !IsSteamDriver(GetWorld()))
    {
        ResetSession(TEXT("Steam Sockets could not start. Restart Steam and the game."));
        if (GetWorld()->GetNetDriver()) UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"));
        return;
    }
    Phase = EPhase::Hosting;
    SetStatus(TEXT("Hosting. Friends can join from their menu."));
}

void UPlaygroundGameInstance::ShowSteamFriends()
{
    if (!Sessions || (Phase != EPhase::Idle && Phase != EPhase::Hosting)) return;
    const auto UI = IOnlineSubsystem::Get()->GetExternalUIInterface();
    if (!UI || !(Phase == EPhase::Hosting ? UI->ShowInviteUI(0, NAME_GameSession) : UI->ShowFriendsUI(0)))
        SetStatus(TEXT("Enable the Steam overlay, then try Shift+Tab."));
}

bool UPlaygroundGameInstance::CanAdmit(const FString& Address, const FUniqueNetIdRepl& PlayerId) const
{
    // Compare the Steam Sockets peer identity with the login ID before checking friendship.
    return Phase == EPhase::Hosting && IsSteamDriver(GetWorld()) && PlayerId.IsValid()
        && PlayerId.GetUniqueNetId().IsValid() && Address == PlayerId.GetUniqueNetId()->ToString() && IsSteamFriend(*PlayerId.GetUniqueNetId());
}

void UPlaygroundGameInstance::InviteAccepted(bool bSuccess, int32 LocalUser, FUniqueNetIdPtr User,
    const FOnlineSessionSearchResult& Result)
{
    if (Phase != EPhase::Idle)
    {
        SetStatus(TEXT("Press F7 to leave first, then ask for a new invite."));
        return;
    }
    if (!Ready()) return;
    if (!bSuccess || !Result.IsValid())
    {
        SetStatus(TEXT("Invite unavailable. Check both builds and ask for a new invite."));
        return;
    }

    if (!Compatible(Result))
    {
        SetStatus(TEXT("Wrong game or version. Both players need the same The Day Is Here ZIP."));
        return;
    }
    if (!Result.Session.OwningUserId.IsValid() || !IsSteamFriend(*Result.Session.OwningUserId))
    {
        SetStatus(TEXT("The host must be your Steam friend."));
        return;
    }

    // Result may refer to an element of Hosts. Keep it alive through JoinSession.
    const FOnlineSessionSearchResult Target = Result;
    Hosts.Reset();
    Candidates.Reset();
    SearchingFor.Reset();
    bSearching = false;
    ResumeForTravel();
    Phase = EPhase::Joining;
    SetStatus(TEXT("Joining your friend's Steam lobby..."));
    GetTimerManager().SetTimer(Timeout, this, &ThisClass::TimedOut, 35.f);
    if (!Sessions->JoinSession(0, NAME_GameSession, Target) && Phase == EPhase::Joining)
        ResetSession(TEXT("Lobby unavailable. Ask the host for a new invite."));
}

void UPlaygroundGameInstance::Joined(FName Name, EOnJoinSessionCompleteResult::Type Result)
{
    if (Name != NAME_GameSession || Phase != EPhase::Joining) return;
    if (Result != EOnJoinSessionCompleteResult::Success)
    {
        ResetSession(Result == EOnJoinSessionCompleteResult::SessionIsFull
            ? TEXT("Lobby full. Wait for a free spot.") : TEXT("Join failed. Ask for a fresh invitation."));
        return;
    }
    FString Address;
    const FNamedOnlineSession* Lobby = Sessions->GetNamedSession(Name);
    APlayerController* PC = GetFirstLocalPlayerController();
    if (!PC || !Lobby || !Lobby->OwningUserId.IsValid() || !Sessions->GetResolvedConnectString(Name, Address)
        || !Address.StartsWith(TEXT("steam.") + Lobby->OwningUserId->ToString() + TEXT(":")))
    {
        ResetSession(TEXT("Missing Steam host address. Ask the host to recreate the lobby."));
        return;
    }
    Phase = EPhase::Connecting;
    SetStatus(TEXT("Lobby joined. Connecting to the host via Steam Sockets..."));
    GetTimerManager().SetTimer(Timeout, this, &ThisClass::TimedOut, 45.f);
    PC->ClientTravel(Address, TRAVEL_Absolute);
}

void UPlaygroundGameInstance::MapLoaded(UWorld* World)
{
    if (Phase != EPhase::Connecting || !World || World->GetGameInstance() != this) return;
    GetTimerManager().ClearTimer(Timeout);
    if (World->GetNetMode() != NM_Client || !IsSteamDriver(World))
    {
        LeaveSteam();
        SetStatus(TEXT("Steam Sockets connection failed. Request a fresh invite."));
        return;
    }
    if (const auto* Lobby = Sessions->GetNamedSession(NAME_GameSession); Lobby && Lobby->OwningUserId)
    {
        LastHost = Lobby->OwningUserId->ToString();
        GConfig->SetString(TEXT("Playground"), *(TEXT("LastHost_") + OwnerSteamId), *LastHost, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    Phase = EPhase::Playing;
    SetStatus(TEXT("Connected via Steam Sockets."));
}

void UPlaygroundGameInstance::ResetSession(const FString& Message)
{
    const bool bJoinFailed = Phase == EPhase::Joining || Phase == EPhase::Connecting;
    Phase = EPhase::Idle;
    GetTimerManager().ClearTimer(Timeout);
    Hosts.Reset();
    if (Sessions->GetNamedSession(NAME_GameSession)) Sessions->DestroySession(NAME_GameSession);
    SetStatus(Message);
    if (bJoinFailed && GetWorld() && GetWorld()->GetNetMode() == NM_Standalone)
    {
        if (auto* PC = GetFirstLocalPlayerController())
            if (auto* HUD = Cast<APlaygroundHUD>(PC->GetHUD())) HUD->SetMenu(true);
    }
}

void UPlaygroundGameInstance::LeaveSteam()
{
    if (Phase == EPhase::Idle) return;
    const bool bGuest = IsGuest();
    if (IsHosting())
    {
        // Driver shutdown destroys remote pawns before controller cleanup.
        if (auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>())
            for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
                Mode->RememberGuest(It->Get());
        GEngine->ShutdownWorldNetDriver(GetWorld());
    }
    if (Phase == EPhase::Connecting) GEngine->CancelPending(GetWorld());
    ResetSession(TEXT("Session closed. Ready for another game."));
    if (bGuest) UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"));
}

void UPlaygroundGameInstance::TimedOut()
{
    LeaveSteam();
    SetStatus(TEXT("Steam timed out. Check your connection and try again."));
}

void UPlaygroundGameInstance::NetworkFailed(UWorld* World, UNetDriver* Driver,
    ENetworkFailure::Type Failure, const FString& Reason)
{
    if (Phase == EPhase::Idle || Phase == EPhase::Hosting) return;
    // Unreal's disconnect travel loads Entry. Its HUD opens the menu in Idle.
    ResetSession(IsGuest() ? TEXT("Host left or connection lost. Rejoin or choose another game.")
        : TEXT("Could not connect to host. Refresh and try again."));
}

void UPlaygroundGameInstance::TravelFailed(UWorld* World, ETravelFailure::Type Failure, const FString& Reason)
{
    if (Phase != EPhase::Idle) ResetSession(TEXT("Could not load the session. Check that both builds match."));
}
