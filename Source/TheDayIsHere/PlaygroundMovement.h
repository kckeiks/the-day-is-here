#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PlaygroundMovement.generated.h"

UCLASS()
class THEDAYISHERE_API UPlaygroundMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()

public:
    static constexpr float SprintSpeed = 700.f;
    bool bWantsSprint = false;
    bool IsSprintActive() const;
    virtual bool ClientUpdatePositionAfterServerUpdate() override;
    virtual float GetMaxSpeed() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};
