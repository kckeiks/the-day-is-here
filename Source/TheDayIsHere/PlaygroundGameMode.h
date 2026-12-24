#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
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
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<APlayerStart> ArenaStart;

    void AddBlock(const FVector& Position, const FVector& Scale);
    void CreateArena();
};
