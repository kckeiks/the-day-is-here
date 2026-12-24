#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "PlaygroundGameMode.generated.h"

class UStaticMesh;
class APlayerStart;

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

private:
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
