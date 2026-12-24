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
    virtual void PostInitializeComponents() override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    int32 BlockIndex = 0;
    void AddBlock(const FVector& Position, const FVector& Scale);
};
