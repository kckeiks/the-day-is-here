#include "PlaygroundSave.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldRoundTrip, "Playground.Save.Owner",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FWorldRoundTrip::RunTest(const FString&)
{
    FPlaygroundSave World;
    World.Zombies = {{0, FVector::ZeroVector}, {1, FVector::ZeroVector}, {2, FVector::ZeroVector}};
    World.Name = TEXT("Old Port");
    World.OwnerId = FGuid::NewGuid().ToString();
    World.Owner.Location = FVector(-811, 42, 98);
    World.Owner.View = FRotator(-12, 175, 0);
    World.Owner.Status.Health = 75;
    World.Owner.ContactingEnemies = {0, 2};
    World.Owner.Status.Stamina = 42.125f;
    World.Owner.Status.Hunger = 63.375f;
    World.Owner.Status.Thirst = 13.625f;
    World.Owner.Status.Slots[1] = EStarterSupply::Empty;
    World.Owner.Status.SelectedSlot = 1;
    FString Json;
    TestTrue(TEXT("Encode"), World.Encode(Json));
    FPlaygroundSave Loaded;
    TestTrue(TEXT("Decode"), Loaded.Decode(Json, World.Id, World.OwnerId));
    TestEqual(TEXT("Name"), Loaded.Name, FString(TEXT("Old Port")));
    TestEqual(TEXT("Position"), Loaded.Owner.Location, FVector(-811, 42, 98));
    TestEqual(TEXT("View"), Loaded.Owner.View, FRotator(-12, 175, 0));
    TestTrue(TEXT("Reload again"), Loaded.Decode(Json, World.Id, World.OwnerId));
    TestEqual(TEXT("Health"), Loaded.Owner.Status.Health, 75);
    TestTrue(TEXT("Continuous contact survives reload"), Loaded.Owner.ContactingEnemies == TArray<int32>({0, 2}));
    TestTrue(TEXT("Exact stamina"), Loaded.Owner.Status.Stamina == 42.125f);
    TestTrue(TEXT("Exact hunger"), Loaded.Owner.Status.Hunger == 63.375f);
    TestTrue(TEXT("Exact thirst"), Loaded.Owner.Status.Thirst == 13.625f);
    TestTrue(TEXT("Consumed food stays empty"), Loaded.Owner.Status.SelectedSupply() == EStarterSupply::Empty);
    TestTrue(TEXT("Knife remains"), Loaded.Owner.Status.Slots[0] == EStarterSupply::Knife);
    TestFalse(TEXT("Wrong owner"), Loaded.Decode(Json, World.Id, TEXT("different")));
    TestFalse(TEXT("Wrong world"), Loaded.Decode(Json, FGuid::NewGuid(), World.OwnerId));
    World.Schema = 1;
    World.Encode(Json);
    TestFalse(TEXT("Incompatible schema"), Loaded.Decode(Json, World.Id, World.OwnerId));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuestRoundTrip, "Playground.Save.Guests",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FGuestRoundTrip::RunTest(const FString&)
{
    FPlaygroundSave World, Other;
    World.Zombies = Other.Zombies = {{0, FVector::ZeroVector}, {1, FVector::ZeroVector}, {2, FVector::ZeroVector}};
    World.OwnerId = Other.OwnerId = TEXT("local");
    World.Guests.Add(TEXT("76561198000000001")).Location = FVector(300, 100, 98);
    World.Guests.Add(TEXT("76561198000000002")).View = FRotator(12, 35, 0);
    FString Json;
    World.Encode(Json);
    FPlaygroundSave Loaded;
    if (!TestTrue(TEXT("Read guests"), Loaded.Decode(Json, World.Id, World.OwnerId))) return false;
    TestEqual(TEXT("First guest"), Loaded.Guests.FindRef(TEXT("76561198000000001")).Location, FVector(300, 100, 98));
    TestEqual(TEXT("Second guest"), Loaded.Guests.FindRef(TEXT("76561198000000002")).View, FRotator(12, 35, 0));
    TestFalse(TEXT("First visit"), Loaded.Guests.Contains(TEXT("76561198000000003")));
    Other.Encode(Json);
    TestTrue(TEXT("Switch worlds"), Loaded.Decode(Json, Other.Id, Other.OwnerId));
    TestTrue(TEXT("No shared survivors"), Loaded.Guests.IsEmpty());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEncounterRoundTrip, "Playground.Save.Encounter",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FEncounterRoundTrip::RunTest(const FString&)
{
    FPlaygroundSave World, Loaded;
    World.OwnerId = TEXT("local");
    World.Owner.bDead = true;
    World.Owner.Status.Health = 0;
    auto& LivingGuest = World.Guests.Add(TEXT("A"));
    LivingGuest.Status.Health = 50;
    LivingGuest.Status.Stamina = 27.875f;
    LivingGuest.Status.Slots[2] = EStarterSupply::Empty;
    auto& DeadGuest = World.Guests.Add(TEXT("B"));
    DeadGuest.bDead = true;
    DeadGuest.Status.Health = 0;
    World.Zombies = {{2, FVector(600, 22, 0)}, {0, FVector(0, 88, 0)}, {1, FVector(-100, 0, 0)}};
    FString Json;
    World.Encode(Json);
    if (!TestTrue(TEXT("Reload"), Loaded.Decode(Json, World.Id, World.OwnerId))) return false;
    TestTrue(TEXT("Owner dead"), Loaded.Owner.bDead);
    TestTrue(TEXT("Guest dead"), Loaded.Guests.FindRef(TEXT("B")).bDead);
    TestFalse(TEXT("Guest alive"), Loaded.Guests.FindRef(TEXT("A")).bDead);
    const auto RestoredGuest = Loaded.Guests.FindRef(TEXT("A"));
    TestEqual(TEXT("Guest health"), RestoredGuest.Status.Health, 50);
    TestTrue(TEXT("Guest stamina"), RestoredGuest.Status.Stamina == 27.875f);
    TestTrue(TEXT("Guest drink consumed"), RestoredGuest.Status.Slots[2] == EStarterSupply::Empty);
    TestTrue(TEXT("Owner drink kept"), Loaded.Owner.Status.Slots[2] == EStarterSupply::Drink);
    TestEqual(TEXT("Zombie by ID"), Loaded.Zombies.FindRef(2), FVector(600, 22, 0));
    World.Zombies.Remove(0);
    World.Encode(Json);
    TestFalse(TEXT("Incomplete encounter"), Loaded.Decode(Json, World.Id, World.OwnerId));
    return true;
}
#endif
