#pragma once

#include "CoreMinimal.h"
#include "PlaygroundSurvivor.generated.h"

UENUM()
enum class EStarterSupply : uint8
{
    Empty,
    Knife,
    Food,
    Drink
};

USTRUCT()
struct FSurvivorStatus
{
    GENERATED_BODY()

    static constexpr int32 SlotCount = 3;
    static constexpr float HealthRecoveryDelay = 10.f;
    static constexpr float HealthRecoveryInterval = 5.f;
    static constexpr float FirstRecoveryIn = HealthRecoveryDelay + HealthRecoveryInterval;
    UPROPERTY() int32 Health = 100;
    UPROPERTY() float Stamina = 100.f;
    UPROPERTY() float Hunger = 100.f;
    UPROPERTY() float Thirst = 100.f;
    UPROPERTY() float HealthRecoveryIn = 0.f;
    UPROPERTY() float StaminaRecoveryIn = 0.f;
    UPROPERTY() TArray<EStarterSupply> Slots = {EStarterSupply::Knife, EStarterSupply::Food, EStarterSupply::Drink};
    UPROPERTY() int32 SelectedSlot = INDEX_NONE;

    EStarterSupply SelectedSupply() const;
    bool CanConsume() const;
    bool Consume();
    void Refill();
    void Advance(float DeltaSeconds, bool bSprinting);
    bool IsValidForLifeState(bool bDead) const;
};
