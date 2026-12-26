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
    FString Json;
    TestTrue(TEXT("Encode"), World.Encode(Json));
    FPlaygroundSave Loaded;
    TestTrue(TEXT("Decode"), Loaded.Decode(Json, World.Id, World.OwnerId));
    TestEqual(TEXT("Name"), Loaded.Name, FString(TEXT("Old Port")));
    TestEqual(TEXT("Position"), Loaded.Owner.Location, FVector(-811, 42, 98));
    TestEqual(TEXT("View"), Loaded.Owner.View, FRotator(-12, 175, 0));
    TestFalse(TEXT("Wrong owner"), Loaded.Decode(Json, World.Id, TEXT("different")));
    TestFalse(TEXT("Wrong world"), Loaded.Decode(Json, FGuid::NewGuid(), World.OwnerId));
    World.Schema++;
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
    World.Guests.Add(TEXT("A")).bDead = false;
    World.Guests.Add(TEXT("B")).bDead = true;
    World.Zombies = {{2, FVector(600, 22, 0)}, {0, FVector(0, 88, 0)}, {1, FVector(-100, 0, 0)}};
    FString Json;
    World.Encode(Json);
    if (!TestTrue(TEXT("Reload"), Loaded.Decode(Json, World.Id, World.OwnerId))) return false;
    TestTrue(TEXT("Owner dead"), Loaded.Owner.bDead);
    TestTrue(TEXT("Guest dead"), Loaded.Guests.FindRef(TEXT("B")).bDead);
    TestFalse(TEXT("Guest alive"), Loaded.Guests.FindRef(TEXT("A")).bDead);
    TestEqual(TEXT("Zombie by ID"), Loaded.Zombies.FindRef(2), FVector(600, 22, 0));
    World.Zombies.Remove(0);
    World.Encode(Json);
    TestFalse(TEXT("Incomplete encounter"), Loaded.Decode(Json, World.Id, World.OwnerId));
    return true;
}
#endif
