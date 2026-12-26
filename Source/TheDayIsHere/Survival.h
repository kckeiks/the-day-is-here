#pragma once

#include "CoreMinimal.h"
#include "Survival.generated.h"

// Slot numbers are also the number keys. Keep their order stable in saves.
UENUM()
enum class ESupply : uint8 { None, Water, Food, Bandage, Bat, Plank };

USTRUCT()
struct FSurvival
{
    GENERATED_BODY()

    UPROPERTY() FString Name;
    UPROPERTY() float Health = 100;
    UPROPERTY() float Stamina = 100;
    UPROPERTY() float Food = 100;
    UPROPERTY() float Water = 100;
    UPROPERTY() bool bExhausted = false;
    UPROPERTY() TArray<int32> Stacks = {0, 0, 0, 0, 0};
    UPROPERTY() ESupply Held = ESupply::None;

    UPROPERTY() float HitCooldown = 0;

    void Hit();
    void Advance(float Seconds, bool bSprinting);
    int32 Count(ESupply Item) const;
    bool Equip(ESupply Item);
    bool Use();
    bool Collect(ESupply Item);
    bool IsValid() const;
};
