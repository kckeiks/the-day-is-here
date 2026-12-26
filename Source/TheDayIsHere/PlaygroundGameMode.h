#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "PlaygroundSave.h"
#include "PlaygroundGameMode.generated.h"

class UStaticMesh;
class APlayerStart;

UCLASS()
class THEDAYISHERE_API APlaygroundPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PawnLeavingGame() override;
};

UCLASS()
class THEDAYISHERE_API APlaygroundGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    APlaygroundGameMode();
    virtual void StartPlay() override;
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual APlayerController* Login(UPlayer* Player, ENetRole InRemoteRole, const FString& Portal,
        const FString& Options, const FUniqueNetIdRepl& Id, FString& Error) override;
    virtual void RestartPlayer(AController* Player) override;
    void Respawn(class APlaygroundCharacter& Player);
    void ResetEncounter(bool bNewWorld = false);
    void RememberGuest(APlayerController* Guest);

    bool SaveWorld();
    EWorldLoadResult LoadWorld(FGuid Id);
    bool NewWorld(FString Name);
    const FPlaygroundSave& CurrentWorld() const { return ActiveWorld; }

private:
    FPlaygroundSave ActiveWorld;
    TMap<int32, FVector> ZombiePositions() const;
    APlayerStart* SafeStart(const TMap<int32, FVector>& Zombies, const AActor* Ignore = nullptr) const;
    FString GuestKey(const APlayerController* Player) const;
    bool CanSpawnAt(const FVector& Location, const AActor* Ignore = nullptr) const;

    UPROPERTY()
    TArray<TObjectPtr<APlayerStart>> ArenaStarts;
};

// GameState exists once per world on the server and on every joining client.
UCLASS()
class THEDAYISHERE_API APlaygroundGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    APlaygroundGameState();
    virtual void BeginPlay() override;
    virtual void PostInitializeComponents() override;
    bool FindChaseWaypoint(const FVector& From, const FVector& Player, const FVector& Offset, FVector& Next, FVector& StandingSpot) const;
    bool FindGroundWaypoint(const FVector& From, const FVector& End, FVector& Next) const;
    const TArray<FVector>& GetRouteCorners() const { return Corners; }

private:
#if UE_BUILD_DEVELOPMENT
    void RunEncounterTest();
    void RunPersistenceTest();
#endif
    // Ground-plane visibility graph built from the same boxes as the arena.
    TArray<FBox> Obstacles;
    TArray<FVector> Corners;
    TArray<TArray<double>> PathLengths;
    bool IsOpenGround(const FVector& Point) const;
    bool ClearPath(const FVector& From, const FVector& To) const;
    void BuildChaseRoutes();

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    int32 BlockIndex = 0;
    void AddBlock(const FVector& Position, const FVector& Scale);
};
