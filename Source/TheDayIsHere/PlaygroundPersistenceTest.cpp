#if UE_BUILD_DEVELOPMENT
#include "PlaygroundGameMode.h"
#include "PlaygroundCharacter.h"
#include "PlaygroundEnemy.h"
#include "PlaygroundHUD.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "HAL/PlatformFileManager.h"
#include "InputKeyEventArgs.h"

// Unattended DirectLAN only. Start solo, drive the menu, then listen for the test guest.
void APlaygroundGameState::RunPersistenceTest()
{
    if (GetNetMode() != NM_Standalone && GetNetMode() != NM_Client) return;
    const bool bReload = FParse::Param(FCommandLine::Get(), TEXT("ReloadWorld"));
    const bool bDepart = FParse::Param(FCommandLine::Get(), TEXT("DepartFirst"));
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
        [this, bReload, bDepart, Step = 0, Delay = 0](float) mutable
    {
        auto* World = GetWorld();
        const bool Server = HasAuthority();
        auto* PC = World->GetFirstPlayerController();
        auto* HUD = PC ? Cast<APlaygroundHUD>(PC->GetHUD()) : nullptr;
        auto* Local = PC ? Cast<APlaygroundCharacter>(PC->GetPawn()) : nullptr;
        if (!HUD || !Local) return true;
        const FVector A(-820, 200, 98), B(-625, 255, 98), BeforeExit(-980, 200, 98);
        const FRotator LookA(15, 85, 0), LookB(-12, 65, 0);
        auto* Mode = World->GetAuthGameMode<APlaygroundGameMode>();
        if (Server && Step == 0)
        {
            if (Delay == 0) HUD->NotifyHitBoxClick("Worlds");
            if (bReload) HUD->NotifyHitBoxClick("Load_0");
            else
            {
                if (Delay == 0) HUD->NotifyHitBoxClick("New");
                const FKey Keys[] = {EKeys::P, EKeys::O, EKeys::R, EKeys::T};
                if (Delay < 4)
                {
                    for (EInputEvent Event : {IE_Pressed, IE_Released})
                        PC->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Keys[Delay], Event, FPlatformTime::Cycles64()));
                    ++Delay;
                    return true;
                }
                HUD->NotifyHitBoxClick("Create");
            }
            if (Mode->CurrentWorld().Name != TEXT("PORT"))
            {
                UE_LOG(LogTemp, Error, TEXT("Persistence menu failed: %s"), *Mode->CurrentWorld().Name);
                return false;
            }
            HUD->SetMenu(false);
            if (!bReload) Local->RestoreSurvivor(bDepart ? A : BeforeExit, LookA, bDepart);
            for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
            {
                It->SetActorTickEnabled(false);
                const FVector Spot(1120, -950 + 500*It->GetEncounterId(), 0);
                if (!bReload) It->SetActorLocation(Spot);
                if (!It->GetActorLocation().Equals(Spot, .1)) return false;
            }
            FURL URL = World->URL;
            if (!World->Listen(URL)) return false;
            ++Step;
            return true;
        }
        APlaygroundCharacter* Other = nullptr;
        for (TActorIterator<APlaygroundCharacter> It(World); It; ++It)
            if (*It != Local) Other = *It;
        if (!bReload)
        {
            if (!Server) return false;
            if (Step == 1)
            {
                if (!Other) return true;
                FSurvivorStatus Status;
                Status.Health = 75;
                Status.HealthRecoveryIn = FSurvivorStatus::FirstRecoveryIn;
                Status.Stamina = bDepart ? 2.125f : 42.125f;
                Status.StaminaRecoveryIn = 1.f;
                Status.Hunger = 11.25f;
                Status.Thirst = 17.5f;
                Status.SelectedSlot = 1;
                Status.Consume();
                Status.SelectedSlot = 2;
                Status.Consume();
                Other->RestoreSurvivor(B, LookB, !bDepart, Status);
                ++Step;
                return true;
            }
            if (bDepart && Other) return true;
            if (!bDepart && !Other) return false;
            HUD->SetMenu(true);
            HUD->NotifyHitBoxClick("Worlds");
            HUD->NotifyHitBoxClick("Save");
            FPlaygroundSave Saved;
            if (Saved.Read(Mode->CurrentWorld().Id, TEXT("TestOwner")) != EWorldLoadResult::Loaded) return false;
            const auto* Guest = Saved.Guests.Find(TEXT("TestGuest"));
            if (Guest && Guest->Status.Health == (bDepart ? 75 : 0)
                && Guest->Status.Stamina < 100.f && Guest->Status.Hunger > 60.f && Guest->Status.Thirst > 65.f
                && Guest->Status.Slots[1] == EStarterSupply::Empty && Guest->Status.Slots[2] == EStarterSupply::Empty
                && Saved.Owner.Status.Slots[1] == EStarterSupply::Food && Saved.Owner.Status.Slots[2] == EStarterSupply::Drink
                && Saved.Owner.Location.Equals(bDepart ? A : BeforeExit, 4))
            {
                UE_LOG(LogTemp, Display, TEXT("Persistence saved PASS"));
            }
            else return false;

            if (bDepart) return false;
            Local->RestoreSurvivor(A, LookA, false);
            HUD->ToggleMenu();
#if PLATFORM_WINDOWS
            const FString Path = FPaths::ProjectSavedDir() / TEXT("Worlds")
                / FString::Printf(TEXT("v%d"), FPlaygroundSave::CurrentSchema) / (Saved.Id.ToString() + TEXT(".json"));
            TUniquePtr<IFileHandle> Locked(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path));
            auto* Viewport = World->GetGameViewport();
            if (!Locked || !Viewport || Viewport->WindowCloseRequested()) return false;
            Locked.Reset();
            if (Saved.Read(Saved.Id, TEXT("TestOwner")) != EWorldLoadResult::Loaded
                || !Saved.Owner.Location.Equals(BeforeExit, 4)) return false;
            HUD->NotifyHitBoxClick("CancelExit");
            UE_LOG(LogTemp, Display, TEXT("Persistence exit recovery PASS"));
#endif
            HUD->NotifyHitBoxClick("Quit");
            return false;
        }
        if (!Other) return true;
        if (Step == 3)
        {
            // Give the guest time to observe the respawn before resuming pursuit.
            if (Server && ++Delay == 4)
                for (TActorIterator<APlaygroundEnemy> It(World); It; ++It) It->SetActorTickEnabled(true);
            for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
            {
                if (It->GetActorLocation().X > 1000) continue;
                UE_LOG(LogTemp, Display, TEXT("Persistence pursuit PASS"));
                return false;
            }
            return true;
        }
        int32 Count = 0;
        for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
        {
            if (FMath::Abs(It->GetActorLocation().X - 1120) > 1) return true;
            ++Count;
        }
        if (Count != 3) return true;
        auto* Host = Server ? Local : Other;
        auto* Guest = Server ? Other : Local;
        if (Step < 2)
        {
            if (Host->IsDead() != bDepart || Guest->IsDead() == bDepart
                || !Host->GetActorLocation().Equals(A, 4) || !Guest->GetActorLocation().Equals(B, 4)
                || !PC->GetControlRotation().Equals(Server ? LookA : LookB, .5)) return true;
            const auto& Status = Local->GetSurvivorStatus();
            if (Server)
            {
                if (Status.Slots[1] != EStarterSupply::Food || Status.Slots[2] != EStarterSupply::Drink) return true;
            }
            else
            {
                if (Status.Health != (bDepart ? 75 : 0)
                    || Status.Slots[1] != EStarterSupply::Empty || Status.Slots[2] != EStarterSupply::Empty) return true;
                if (bDepart)
                {
                    if (Status.Stamina <= 2.125f || Status.Stamina >= 100.f
                        || Status.Hunger <= 60.f || Status.Hunger >= 61.25f
                        || Status.Thirst <= 65.f || Status.Thirst >= 67.5f) return true;
                }
                else if (Status.Stamina != 42.125f || Status.Hunger != 61.25f || Status.Thirst != 67.5f)
                    return true;
            }
            UE_LOG(LogTemp, Display, TEXT("Persistence restored PASS"));
            Step = 2;
        }
        if (Local->IsDead() && ++Delay == 7) Local->RequestRespawn();
        if (Host->IsDead() || Guest->IsDead()) return true;
        if (FVector::Dist2D((bDepart ? Host : Guest)->GetActorLocation(), bDepart ? A : B) < 100) return true;
        if (!Server && (Local->GetSurvivorStatus().Slots[1] != EStarterSupply::Empty
            || Local->GetSurvivorStatus().Slots[2] != EStarterSupply::Empty)) return true;
        Delay = 0;
        UE_LOG(LogTemp, Display, TEXT("Persistence respawn PASS"));
        Step = 3;
        return true;
    }), .15f);
}
#endif
