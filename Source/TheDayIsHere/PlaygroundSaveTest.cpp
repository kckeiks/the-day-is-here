#include "PlaygroundSave.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldWriteRecovery, "Playground.Save.WriteRecovery",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FWorldWriteRecovery::RunTest(const FString&)
{
    FPlaygroundSave World;
    World.OwnerId = TEXT("TestOwner");
    World.Zombies = {{0, FVector::ZeroVector}, {1, FVector::ZeroVector}, {2, FVector::ZeroVector}};
    const FVector OriginalPosition(-811, 42, 98);
    World.Owner.Location = OriginalPosition;
    const FString Path = FPaths::ProjectSavedDir() / TEXT("Worlds")
        / FString::Printf(TEXT("v%d"), FPlaygroundSave::CurrentSchema) / (World.Id.ToString() + TEXT(".json"));
    IFileManager& Files = IFileManager::Get();
    const FString Partial = Path + TEXT(".interrupted.tmp");
    ON_SCOPE_EXIT
    {
        Files.Delete(*Path);
        Files.Delete(*Partial);
    };

    if (!TestTrue(TEXT("Write the original snapshot"), World.Write())) return false;

    World.Owner.Location.X += 200;
#if PLATFORM_WINDOWS
    // An open reader prevents Windows from replacing the destination.
    TUniquePtr<IFileHandle> Locked(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path));
    if (!TestTrue(TEXT("Lock the existing save"), Locked.IsValid())) return false;
    TestFalse(TEXT("Replacing a locked save fails"), World.Write());
    Locked.Reset();
#endif
    TestTrue(TEXT("Simulate an interrupted write"), FFileHelper::SaveStringToFile(TEXT("{"), *Partial));

    World.Schema = FPlaygroundSave::CurrentSchema + 1;
    TestFalse(TEXT("An incompatible snapshot cannot replace the last save"), World.Write());
    FPlaygroundSave Loaded;
    TestTrue(TEXT("The original snapshot still loads"), Loaded.Read(World.Id, World.OwnerId) == EWorldLoadResult::Loaded);
    TestEqual(TEXT("The original position is preserved"), Loaded.Owner.Location, OriginalPosition);

    World.Schema = FPlaygroundSave::CurrentSchema;
    TestTrue(TEXT("Retry can replace the previous save"), World.Write());
    TestTrue(TEXT("The retried save loads"), Loaded.Read(World.Id, World.OwnerId) == EWorldLoadResult::Loaded);
    TestEqual(TEXT("The retried position was saved"), Loaded.Owner.Location, FVector(-611, 42, 98));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldLoadFailures, "Playground.Save.LoadFailures",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FWorldLoadFailures::RunTest(const FString&)
{
    FPlaygroundSave Prior, Broken, Loaded;
    Prior.OwnerId = Broken.OwnerId = TEXT("TestOwner");
    Prior.Zombies = Broken.Zombies = {{0, FVector::ZeroVector}, {1, FVector::ZeroVector}, {2, FVector::ZeroVector}};
    Prior.Owner.Location = FVector(-900, 0, 98);
    const FString Root = FPaths::ProjectSavedDir() / TEXT("Worlds");
    const FString Directory = Root / FString::Printf(TEXT("v%d"), FPlaygroundSave::CurrentSchema);
    const FString Path = Directory / (Broken.Id.ToString() + TEXT(".json"));
    const FString PriorPath = Directory / (Prior.Id.ToString() + TEXT(".json"));
    const FString OldDirectory = Root / TEXT("v1");
    const FString OldPath = OldDirectory / (Broken.Id.ToString() + TEXT(".json"));
    IFileManager& Files = IFileManager::Get();
    ON_SCOPE_EXIT
    {
        Files.Delete(*Path);
        Files.Delete(*OldPath);
        Files.Delete(*PriorPath);
    };
    if (!TestTrue(TEXT("Save a valid world"), Prior.Write())) return false;
    if (!TestTrue(TEXT("Load the valid world"), Loaded.Read(Prior.Id, Prior.OwnerId) == EWorldLoadResult::Loaded))
        return false;

    TestTrue(TEXT("Missing file reported"), Loaded.Read(Broken.Id, Prior.OwnerId) == EWorldLoadResult::Missing);
    TestTrue(TEXT("Create malformed fixture"), FFileHelper::SaveStringToFile(TEXT("{"), *Path));
    TestTrue(TEXT("Malformed JSON reported"), Loaded.Read(Broken.Id, Prior.OwnerId) == EWorldLoadResult::Corrupt);
    TestTrue(TEXT("Malformed file kept"), Files.FileExists(*Path));
    Broken.Schema = 1;
    FString Json;
    Broken.Encode(Json);
    TestTrue(TEXT("Create incompatible fixture"), FFileHelper::SaveStringToFile(Json, *Path));
    TestTrue(TEXT("Incompatible schema reported"),
        Loaded.Read(Broken.Id, Prior.OwnerId) == EWorldLoadResult::Incompatible);

    Files.MakeDirectory(*OldDirectory, true);
    if (TestTrue(TEXT("Create previous-version world"), FFileHelper::SaveStringToFile(Json, *OldPath)))
    {
        Files.Delete(*Path);
        TestTrue(TEXT("Previous-version world is listed"), FPlaygroundSave::List().Contains(Broken.Id));
        TestTrue(TEXT("Previous-version directory reported"),
            Loaded.Read(Broken.Id, Prior.OwnerId) == EWorldLoadResult::Incompatible);
    }
    TestEqual(TEXT("Failed loads leave current world intact"), Loaded.Id, Prior.Id);
    TestTrue(TEXT("The valid world remains loadable"), Loaded.Read(Prior.Id, Prior.OwnerId) == EWorldLoadResult::Loaded);
    TestEqual(TEXT("Previously saved position is intact"), Loaded.Owner.Location, FVector(-900, 0, 98));
    return true;
}
#endif
