#include "PlaygroundGameMode.h"

#include "PlaygroundCharacter.h"
#include "PlaygroundEnemy.h"
#include "PlaygroundGameInstance.h"
#include "PlaygroundHUD.h"
#include "Components/CapsuleComponent.h"
#include "Engine/NetConnection.h"
#include "GameFramework/PlayerState.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

APlaygroundGameMode::APlaygroundGameMode()
{
    DefaultPawnClass = APlaygroundCharacter::StaticClass();
    HUDClass = APlaygroundHUD::StaticClass();
    PlayerControllerClass = APlaygroundPlayerController::StaticClass();

    GameStateClass = APlaygroundGameState::StaticClass();
}

void APlaygroundGameMode::StartPlay()
{
    Super::StartPlay();
    const FVector Starts[] = {{1200, -1150, 0}, {1200, 1200, 0}, {-100, 1250, 0}};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Starts); ++Index)
    {
        auto* Enemy = GetWorld()->SpawnActor<APlaygroundEnemy>(Starts[Index], FRotator(0, 180, 0));
        if (ensure(Enemy)) Enemy->InitializeEncounter(Index);
    }
}

APlaygroundGameState::APlaygroundGameState()
{
    // The hard reference ensures Unreal's built-in placeholder cube is cooked.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    CubeMesh = Cube.Object;
}

void APlaygroundGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    ActiveWorld.OwnerId = GetGameInstance<UPlaygroundGameInstance>()->GetLocalProfile();
    // The last three starts are reserves if enemies cover the original pair.
    const FVector Locations[] = {{-1000,0,110}, {-400,0,110}, {-1300,-1300,110}, {1300,0,110}, {-1300,1300,110}};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Locations); ++Index)
    {
        const FVector Location = Locations[Index];
        const FRotator Rotation(0, Index == 0 ? 0 : 180, 0);
        ArenaStarts.Add(GetWorld()->SpawnActor<APlayerStart>(Location, Rotation));
    }
}

void APlaygroundGameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    const auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (Game && Game->IsSteamPlay() && ErrorMessage.IsEmpty())
    {
        if (!Game->CanAdmit(Address, UniqueId)) ErrorMessage = TEXT("Steam friends only.");
        else if (GetNumPlayers() >= 2) ErrorMessage = TEXT("The playground is full.");
    }
}

APlayerController* APlaygroundGameMode::Login(UPlayer* Player, ENetRole InRemoteRole, const FString& Portal,
    const FString& Options, const FUniqueNetIdRepl& Id, FString& Error)
{
    // Two connections can pass PreLogin before either has a controller.
    if (Cast<UNetConnection>(Player) && GetGameInstance<UPlaygroundGameInstance>()->IsSteamPlay()
        && GetNumPlayers() >= 2)
    {
        Error = TEXT("The playground is full.");
        return nullptr;
    }
    return Super::Login(Player, InRemoteRole, Portal, Options, Id, Error);
}

FString APlaygroundGameMode::GuestKey(const APlayerController* Player) const
{
    if (!Player || Player->IsLocalPlayerController() || !Player->PlayerState) return {};
    const auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (!Game || !Game->IsSteamPlay())
    {
#if UE_BUILD_DEVELOPMENT
        // One synthetic guest for unattended loopback regression tests only.
        if (FApp::IsUnattended() && (FParse::Param(FCommandLine::Get(), TEXT("TestReconnect"))
            || FParse::Param(FCommandLine::Get(), TEXT("TestPersistence"))))
            return TEXT("TestGuest");
#endif
        return {};
    }
    // PreLogin has matched this ID to the authenticated Steam Sockets peer.
    const auto& Id = Player->PlayerState->GetUniqueId();
    return Id.IsValid() && Id.GetUniqueNetId()->GetType() == STEAM_SUBSYSTEM
        ? Id.GetUniqueNetId()->ToString() : FString();
}

void APlaygroundPlayerController::PawnLeavingGame()
{
    // Logout runs after the base controller has already destroyed its pawn.
    if (auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>())
        Mode->RememberGuest(this);
    Super::PawnLeavingGame();
}

static FSurvivorSave CaptureSurvivor(APlaygroundCharacter& Pawn, const APlayerController& PC)
{
    FSurvivorSave State{Pawn.GetActorLocation(), PC.GetControlRotation(), Pawn.IsDead(), Pawn.GetSurvivorStatus(), {}};
    for (TActorIterator<APlaygroundEnemy> It(Pawn.GetWorld()); It; ++It)
        if (It->HasContinuousContact(Pawn)) State.ContactingEnemies.Add(It->GetEncounterId());
    return State;
}

static void RestoreSurvivorContacts(APlaygroundCharacter& Pawn, const FSurvivorSave& State)
{
    if (State.ContactingEnemies.IsEmpty() || Pawn.IsDead()) return;
    for (TActorIterator<APlaygroundEnemy> It(Pawn.GetWorld()); It; ++It)
        if (State.ContactingEnemies.Contains(It->GetEncounterId())) It->RestoreContact(Pawn);
}

void APlaygroundGameMode::RememberGuest(APlayerController* Guest)
{
    const FString Key = GuestKey(Guest);
    if (Key.IsEmpty() || !IsValid(Guest->GetPawn())) return;
    auto* Pawn = Cast<APlaygroundCharacter>(Guest->GetPawn());
    if (!Pawn) return;
    const auto State = CaptureSurvivor(*Pawn, *Guest);
    ActiveWorld.Guests.Add(Key, State);
    UE_LOG(LogTemp, Display, TEXT("Guest left at %s view %s"), *State.Location.ToString(), *State.View.ToString());
}

bool APlaygroundGameMode::CanSpawnAt(const FVector& Location, const AActor* Ignore) const
{
    const auto* Capsule = GetDefault<APlaygroundCharacter>()->GetCapsuleComponent();
    return !Location.ContainsNaN() && FMath::Abs(Location.X) < 1550 && FMath::Abs(Location.Y) < 1550
        && Location.Z > 0 && Location.Z < 1200
        && !GetWorld()->OverlapBlockingTestByProfile(Location, FQuat::Identity,
            Capsule->GetCollisionProfileName(), Capsule->GetCollisionShape(), FCollisionQueryParams(NAME_None, false, Ignore));
}

TMap<int32, FVector> APlaygroundGameMode::ZombiePositions() const
{
    TMap<int32, FVector> Positions;
    for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It)
        Positions.Add(It->GetEncounterId(), It->GetActorLocation());
    return Positions;
}

bool APlaygroundGameMode::SaveWorld()
{
    FPlaygroundSave Snapshot = ActiveWorld;
    bool bOwner = false;
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        auto* PC = It->Get();
        auto* Pawn = PC ? Cast<APlaygroundCharacter>(PC->GetPawn()) : nullptr;
        if (!Pawn) return false;
        const auto State = CaptureSurvivor(*Pawn, *PC);
        if (PC->IsLocalPlayerController())
        {
            Snapshot.Owner = State;
            bOwner = true;
        }
        else
        {
            const FString Key = GuestKey(PC);
            if (Key.IsEmpty()) return false;
            Snapshot.Guests.Add(Key, State);
        }
    }
    Snapshot.Zombies = ZombiePositions();
    return bOwner && Snapshot.Zombies.Num() == 3 && Snapshot.Write();
}

bool APlaygroundGameMode::NewWorld(FString Name)
{
    Name.TrimStartAndEndInline();
    if (Name.IsEmpty() || GetNetMode() != NM_Standalone || !GetGameInstance<UPlaygroundGameInstance>()->IsIdle()) return false;
    ActiveWorld = FPlaygroundSave();
    ActiveWorld.OwnerId = GetGameInstance<UPlaygroundGameInstance>()->GetLocalProfile();
    ActiveWorld.Name = Name.Left(24);
    ResetEncounter(true);
    return true;
}

EWorldLoadResult APlaygroundGameMode::LoadWorld(FGuid Id)
{
    if (GetNetMode() != NM_Standalone || !GetGameInstance<UPlaygroundGameInstance>()->IsIdle())
        return EWorldLoadResult::Unavailable;
    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Pawn = PC ? Cast<APlaygroundCharacter>(PC->GetPawn()) : nullptr;
    if (!Pawn) return EWorldLoadResult::Unavailable;
    FPlaygroundSave Loaded;
    const EWorldLoadResult Result = Loaded.Read(Id, ActiveWorld.OwnerId);
    if (Result != EWorldLoadResult::Loaded) return Result;
    const auto& SavedOwner = Loaded.Owner;
    FVector Location = SavedOwner.Location;
    if (!CanSpawnAt(Location, Pawn))
    {
        auto* Safe = SafeStart(Loaded.Zombies, Pawn);
        if (!Safe) return EWorldLoadResult::Unavailable;
        Location = Safe->GetActorLocation();
    }
    for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It)
        It->RestorePosition(Loaded.Zombies.FindChecked(It->GetEncounterId()));
    Pawn->RestoreSurvivor(Location, SavedOwner.View, SavedOwner.bDead, SavedOwner.Status);
    RestoreSurvivorContacts(*Pawn, SavedOwner);
    ActiveWorld = MoveTemp(Loaded);
    return EWorldLoadResult::Loaded;
}

void APlaygroundGameMode::RestartPlayer(AController* Player)
{
    auto* PC = Cast<APlayerController>(Player);
    const FString Key = GuestKey(PC);
    const FSurvivorSave* Saved = ActiveWorld.Guests.Find(Key);
    if (!Saved || PC->GetPawn())
    {
        Super::RestartPlayer(Player);
        return;
    }

    const bool bClear = CanSpawnAt(Saved->Location);
    if (bClear)
        RestartPlayerAtTransform(PC, FTransform(FRotator(0, Saved->View.Yaw, 0), Saved->Location));
    if (!PC->GetPawn())
    {
        if (auto* Start = SafeStart(ZombiePositions())) RestartPlayerAtPlayerStart(PC, Start);
    }
    if (!PC->GetPawn()) return;

    auto* Pawn = CastChecked<APlaygroundCharacter>(PC->GetPawn());
    Pawn->RestoreSurvivor(Pawn->GetActorLocation(), Saved->View, Saved->bDead, Saved->Status);
    RestoreSurvivorContacts(*Pawn, *Saved);
    // The controller can restore view pitch even if the new pawn has not arrived yet.
    PC->ClientSetRotation(Saved->View, true);
    UE_LOG(LogTemp, Display, TEXT("Guest return %s at %s view %s"), bClear ? TEXT("clear") : TEXT("fallback"),
        *PC->GetPawn()->GetActorLocation().ToString(), *Saved->View.ToString());
    ActiveWorld.Guests.Remove(Key);
}

AActor* APlaygroundGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    // Prefer the start farthest from the existing player, even if they moved.
    APlayerStart* Best = nullptr;
    double BestDistance = -1;
    for (int32 Index = 0; Index < 2; ++Index)
    {
        APlayerStart* Start = ArenaStarts[Index];
        if (!IsValid(Start) || !CanSpawnAt(Start->GetActorLocation())) continue;
        double Distance = TNumericLimits<double>::Max();
        for (TActorIterator<APawn> It(GetWorld()); It; ++It)
        {
            Distance = FMath::Min(Distance, FVector::DistSquared(Start->GetActorLocation(), It->GetActorLocation()));
        }
        if (Distance > BestDistance)
        {
            Best = Start;
            BestDistance = Distance;
        }
    }
    return Best ? Best : Super::ChoosePlayerStart_Implementation(Player);
}

void APlaygroundGameMode::Respawn(APlaygroundCharacter& Player)
{
    if (!Player.IsDead()) return;
    if (auto* Start = SafeStart(ZombiePositions())) Player.ReturnToStart(*Start);
}

APlayerStart* APlaygroundGameMode::SafeStart(const TMap<int32, FVector>& Zombies, const AActor* Ignore) const
{
    APlayerStart* Best = nullptr;
    double Clearance = 300;
    for (APlayerStart* Start : ArenaStarts)
    {
        if (!IsValid(Start) || !CanSpawnAt(Start->GetActorLocation(), Ignore)) continue;
        double Distance = TNumericLimits<double>::Max();
        for (const auto& Zombie : Zombies)
            Distance = FMath::Min(Distance, FVector::Dist2D(Start->GetActorLocation(), Zombie.Value));
        if (Distance > Clearance)
        {
            Best = Start;
            Clearance = Distance;
        }
    }
    return Best;
}

void APlaygroundGameMode::ResetEncounter(bool bNewWorld)
{
    TArray<APlaygroundCharacter*> Players;
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        auto* Pawn = Cast<APlaygroundCharacter>(It->Get()->GetPawn());
        if (!Pawn) continue;
        if (It->Get()->IsLocalController()) Players.Insert(Pawn, 0);
        else Players.Add(Pawn);
    }
    if (Players.Num() > ArenaStarts.Num()) return;
    // Vacate both capsules first so even swapped starts are safe.
    for (auto* Player : Players) Player->SetActorEnableCollision(false);
    for (int32 I = 0; I < Players.Num(); ++I)
        Players[I]->ReturnToStart(*ArenaStarts[I], bNewWorld);
    for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It)
        It->ResetEncounter();
    // Returning guests use a safe start after a reset and keep their survivor state.
    for (auto& Guest : ActiveWorld.Guests)
    {
        Guest.Value.Location = FVector::ZeroVector;
        Guest.Value.ContactingEnemies.Reset();
    }
}

void APlaygroundGameState::AddBlock(const FVector& Position, const FVector& Scale)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    // Stable names let both peers resolve the same movement base.
    Params.Name = FName(*FString::Printf(TEXT("ArenaBlock_%d"), BlockIndex++));
    AStaticMeshActor* Block = GetWorld()->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator, Params);
    if (!Block) return;

    Block->SetNetAddressable();
    UStaticMeshComponent* Mesh = Block->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Block->SetActorScale3D(Scale);

    // Expand the footprint by the chaser radius. Ignore the floor and overhead roof.
    const FVector Half = Scale * 50;
    if (HasAuthority() && Position.Z + Half.Z > 0 && Position.Z - Half.Z < 190)
    {
        const FVector Pad(Half.X + APlaygroundEnemy::BodyRadius, Half.Y + APlaygroundEnemy::BodyRadius, 1);
        const FVector Center(Position.X, Position.Y, 0);
        Obstacles.Emplace(Center - Pad, Center + Pad);
    }
}

void APlaygroundGameState::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    if (!ensure(CubeMesh)) return;

    // Unreal units are centimeters; built-in cube is 100 cm on each side.
    // The initial play area is 32 m square, entirely enclosed by walls.
    AddBlock(FVector(0, 0, -25), FVector(32, 32, 0.5));
    AddBlock(FVector(0, 1575, 150), FVector(32, 0.5, 3));
    AddBlock(FVector(0, -1575, 150), FVector(32, 0.5, 3));
    AddBlock(FVector(1575, 0, 150), FVector(0.5, 32, 3));
    AddBlock(FVector(-1575, 0, 150), FVector(0.5, 32, 3));

    // Jumpable steps, a long barrier, and taller line-of-sight obstacles.
    AddBlock(FVector(350, -350, 22.5), FVector(2, 2, 0.45));
    AddBlock(FVector(575, -350, 45), FVector(2, 2, 0.9));
    AddBlock(FVector(800, -350, 67.5), FVector(2, 2, 1.35));
    AddBlock(FVector(100, 550, 100), FVector(7, 1, 2));
    AddBlock(FVector(800, 750, 150), FVector(2.5, 2.5, 3));
    AddBlock(FVector(-600, 650, 125), FVector(3, 2, 2.5));

    // Dedicated mantle tests: 175 cm reachable; 120 cm under a low roof is blocked.
    AddBlock(FVector(-300, -550, 87.5), FVector(2.5, 2, 1.75));
    AddBlock(FVector(-500, -1050, 60), FVector(2, 2, 1.2));
    AddBlock(FVector(-500, -1050, 270), FVector(2.6, 2.6, 0.4));
    if (HasAuthority()) BuildChaseRoutes();

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // Movable lighting works without a lighting bake.
    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(
        FVector(0, 0, 1000), FRotator(-50, -35, 0), Params);
    if (Sun)
    {
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sun->GetLightComponent()->SetIntensity(4.f);
        if (UDirectionalLightComponent* SunComponent = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
        {
            SunComponent->SetForwardShadingPriority(1);
        }
    }

    ADirectionalLight* Fill = GetWorld()->SpawnActor<ADirectionalLight>(
        FVector(0, 0, 1000), FRotator(-35, 145, 0), Params);
    if (Fill)
    {
        Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fill->GetLightComponent()->SetIntensity(1.f);
        Fill->GetLightComponent()->SetCastShadows(false);
    }
}
