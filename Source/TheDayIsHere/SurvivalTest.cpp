#include "Survival.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivalRules, "Playground.Survival.Vitals",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FSurvivalRules::RunTest(const FString&)
{
    FSurvival Player;
    Player.Hit();
    Player.Hit();
    TestEqual(TEXT("Simultaneous hits only count once"), Player.Health, 75.f);
    Player.Advance(1.5f, true);
    Player.Hit();
    TestEqual(TEXT("New hit after cooldown"), Player.Health, 50.f);
    Player.Advance(10, true);
    TestTrue(TEXT("Sprinting exhausts"), Player.bExhausted && Player.Stamina == 0);
    Player.Advance(1, false);
    TestTrue(TEXT("Rest refills stamina"), Player.Stamina > 0 && Player.bExhausted);
    Player.Advance(10, false);
    TestTrue(TEXT("Sprint available"), !Player.bExhausted && Player.Stamina == 100);
    TestTrue(TEXT("Food and water depleted"), Player.Food < 100 && Player.Water < 100);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSupplyRules, "Playground.Survival.Inventory",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FSupplyRules::RunTest(const FString&)
{
    FSurvival Player;
    TestFalse(TEXT("No empty slot equip"), Player.Equip(ESupply::Bat));
    Player.Collect(ESupply::Bandage);
    TestFalse(TEXT("Keep bandage at full health"), Player.Use());
    Player.Hit();
    TestTrue(TEXT("Heal"), Player.Use());
    TestEqual(TEXT("Health cap"), Player.Health, 100.f);
    TestTrue(TEXT("Last item clears hand"), Player.Held == ESupply::None);
    Player.Food = Player.Water = 40;
    Player.Collect(ESupply::Water);
    Player.Collect(ESupply::Water);
    Player.Collect(ESupply::Food);
    Player.Use();
    TestEqual(TEXT("Can restores food"), Player.Food, 75.f);
    Player.Equip(ESupply::Water);
    Player.Use();
    TestEqual(TEXT("Drink"), Player.Water, 80.f);
    TestEqual(TEXT("One bottle left"), Player.Count(ESupply::Water), 1);
    Player.Collect(ESupply::Plank);
    TestFalse(TEXT("Plank is equipment"), Player.Use());
    TestEqual(TEXT("Equipment stays"), Player.Count(ESupply::Plank), 1);
    return true;
}
#endif
