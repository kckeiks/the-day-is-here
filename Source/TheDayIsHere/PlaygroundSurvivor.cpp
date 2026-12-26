#include "PlaygroundSurvivor.h"

EStarterSupply FSurvivorStatus::SelectedSupply() const
{
    return Slots.IsValidIndex(SelectedSlot) ? Slots[SelectedSlot] : EStarterSupply::Empty;
}

bool FSurvivorStatus::CanConsume() const
{
    const auto Supply = SelectedSupply();
    return (Supply == EStarterSupply::Food && Hunger < 100.f)
        || (Supply == EStarterSupply::Drink && Thirst < 100.f);
}

bool FSurvivorStatus::Consume()
{
    if (!CanConsume()) return false;
    float& Meter = SelectedSupply() == EStarterSupply::Food ? Hunger : Thirst;
    Meter = FMath::Min(100.f, Meter + 50.f);
    Slots[SelectedSlot] = EStarterSupply::Empty;
    return true;
}

void FSurvivorStatus::Refill()
{
    Health = 100;
    Stamina = Hunger = Thirst = 100.f;
    HealthRecoveryIn = StaminaRecoveryIn = 0.f;
}

void FSurvivorStatus::Advance(float DeltaSeconds, bool bSprinting)
{
    if (Health == 0) return;
    if (Health < 100)
    {
        HealthRecoveryIn -= DeltaSeconds;
        while (HealthRecoveryIn <= 0.f && Health < 100)
        {
            ++Health;
            HealthRecoveryIn += HealthRecoveryInterval;
        }
        if (Health == 100) HealthRecoveryIn = 0.f;
    }

    if (bSprinting)
    {
        Stamina = FMath::Max(0.f, Stamina - 20.f * DeltaSeconds);
        StaminaRecoveryIn = 1.f;
    }
    else
    {
        const float RecoverySeconds = FMath::Max(0.f, DeltaSeconds - StaminaRecoveryIn);
        StaminaRecoveryIn = FMath::Max(0.f, StaminaRecoveryIn - DeltaSeconds);
        Stamina = FMath::Min(100.f, Stamina + 20.f * RecoverySeconds);
    }

    Hunger = FMath::Max(0.f, Hunger - DeltaSeconds * (100.f / 600.f));
    Thirst = FMath::Max(0.f, Thirst - DeltaSeconds * (100.f / 300.f));
}

bool FSurvivorStatus::IsValidForLifeState(bool bDead) const
{
    const auto InRange = [](float Value, float Max)
    {
        return FMath::IsFinite(Value) && Value >= 0.f && Value <= Max;
    };
    if (Health < 0 || Health > 100 || (Health == 0) != bDead
        || !InRange(Stamina, 100.f) || !InRange(Hunger, 100.f) || !InRange(Thirst, 100.f)
        || !InRange(HealthRecoveryIn, FirstRecoveryIn) || !InRange(StaminaRecoveryIn, 1.f)
        || Slots.Num() != SlotCount || (SelectedSlot != INDEX_NONE && !Slots.IsValidIndex(SelectedSlot)))
    {
        return false;
    }
    const EStarterSupply Starter[] = {EStarterSupply::Knife, EStarterSupply::Food, EStarterSupply::Drink};
    for (int32 Index = 0; Index < SlotCount; ++Index)
        if (Slots[Index] != EStarterSupply::Empty && Slots[Index] != Starter[Index]) return false;
    return true;
}
