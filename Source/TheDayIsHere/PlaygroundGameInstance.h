#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "PlaygroundGameInstance.generated.h"

// One Steam lobby per process. The session survives travel into a friend's world.
UCLASS()
class THEDAYISHERE_API UPlaygroundGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void Shutdown() override;
    const FString& GetLocalProfile() const { return LocalProfile; }
    bool IsSteamPlay() const { return bSteamPlay; }
    bool CanAdmit(const FString& Address, const FUniqueNetIdRepl& PlayerId) const;
    const FString& GetSteamStatus() const { return Status; }
    bool HasSteam() const { return Sessions.IsValid(); }
    bool IsHosting() const { return Phase == EPhase::Hosting; }
    bool IsGuest() const { return Phase == EPhase::Playing; }
    bool IsIdle() const { return Phase == EPhase::Idle; }
    bool IsSearching() const { return bSearching; }
    bool HasLastHost() const { return !LastHost.IsEmpty(); }
    const TArray<FOnlineSessionSearchResult>& GetHosts() const { return Hosts; }
    static FString BuildLabel();

    UFUNCTION(Exec)
    void RefreshHosts();
    void JoinHost(int32 Index);
    void RejoinHost();

    UFUNCTION(Exec)
    void HostSteam();
    void ShowSteamFriends();
    UFUNCTION(Exec)
    void LeaveSteam();

private:
    enum class EPhase { Idle, Creating, Hosting, Joining, Connecting, Playing };
    EPhase Phase = EPhase::Idle;
    bool bSteamPlay = false;
    FString Status;
    IOnlineSessionPtr Sessions;
    FDelegateHandle CreatedHandle, JoinedHandle, InviteHandle;
    FTimerHandle Timeout;
    FDelegateHandle SearchHandle;
    TArray<FUniqueNetIdRef> Candidates;
    TArray<FOnlineSessionSearchResult> Hosts;
    FUniqueNetIdPtr SearchingFor;
    FString LastHost;
    FString LocalProfile;
    FString OwnerSteamId;
    bool bSearching = false;
    bool bRejoining = false;

    void FriendsRead(int32 User, bool bSuccess, const FString& List, const FString& Error);
    void SearchNext();
    void FriendFound(int32 User, bool bSuccess, const TArray<FOnlineSessionSearchResult>& Results);
    void ResumeForTravel();

    void SetStatus(const FString& Message);
    bool Ready();
    void Created(FName Name, bool bSuccess);
    void InviteAccepted(bool bSuccess, int32 LocalUser, FUniqueNetIdPtr User, const FOnlineSessionSearchResult& Result);
    void Joined(FName Name, EOnJoinSessionCompleteResult::Type Result);
    void MapLoaded(UWorld* World);
    void NetworkFailed(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Failure, const FString& Reason);
    void TravelFailed(UWorld* World, ETravelFailure::Type Failure, const FString& Reason);
    void TimedOut();
    void ResetSession(const FString& Message);
};
