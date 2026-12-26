#include "Survival.h"

void FSurvival::Hit()
{
    if (HitCooldown > 0 || Health <= 0) return;
    Health = FMath::Max(0.f, Health - 25);
    HitCooldown = 1.25f;
}

void FSurvival::Advance(float Seconds, bool bSprinting)
{
    if (Health <= 0) return;
    HitCooldown = FMath::Max(0.f, HitCooldown - Seconds);
    Stamina = FMath::Clamp(Stamina + Seconds * (bSprinting && !bExhausted ? -14.f : 12.f), 0.f, 100.f);
    if (Stamina <= 0) bExhausted = true;
    if (Stamina >= 25) bExhausted = false;
    Food = FMath::Max(0.f, Food - Seconds * .25f);
    Water = FMath::Max(0.f, Water - Seconds * .4f);
    if (Food == 0 || Water == 0) Health = FMath::Max(0.f, Health - Seconds * 2);
}

int32 FSurvival::Count(ESupply Item) const
{
    const int32 Slot = int32(Item) - 1;
    return Stacks.IsValidIndex(Slot) ? Stacks[Slot] : 0;
}

bool FSurvival::Equip(ESupply Item)
{
    if (Item != ESupply::None && Count(Item) == 0) return false;
    Held = Item;
    return true;
}

bool FSurvival::Use()
{
    if (Health <= 0 || Count(Held) == 0) return false;
    float* Meter = nullptr;
    float Amount = 0;
    switch (Held)
    {
    case ESupply::Water: Meter = &Water; Amount = 40; break;
    case ESupply::Food: Meter = &Food; Amount = 35; break;
    case ESupply::Bandage: Meter = &Health; Amount = 25; break;
    default: return false;
    }
    if (*Meter >= 100) return false;
    *Meter = FMath::Min(100.f, *Meter + Amount);
    if (--Stacks[int32(Held)-1] == 0) Held = ESupply::None;
    return true;
}

bool FSurvival::Collect(ESupply Item)
{
    const int32 Slot = int32(Item) - 1;
    if (!Stacks.IsValidIndex(Slot) || Stacks[Slot] >= 99) return false;
    ++Stacks[Slot];
    Held = Item;
    return true;
}

bool FSurvival::IsValid() const
{
    return HitCooldown >= 0 && HitCooldown <= 1.25f && Name.Len() <= 16 && Stacks.Num() == 5
        && !Stacks.ContainsByPredicate([](int32 N) { return N < 0 || N > 99; })
        && (Held == ESupply::None || Count(Held) > 0)
        && Health >= 0 && Health <= 100 && Stamina >= 0 && Stamina <= 100
        && Food >= 0 && Food <= 100 && Water >= 0 && Water <= 100;
}
