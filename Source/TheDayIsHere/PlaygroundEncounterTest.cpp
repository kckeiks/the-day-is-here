#if UE_BUILD_DEVELOPMENT
#include "PlaygroundCharacter.h"
#include "PlaygroundEnemy.h"
#include "PlaygroundHUD.h"
#include "PlaygroundGameMode.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "InputKeyEventArgs.h"

void APlaygroundGameState::RunEncounterTest()
{
    UWorld* World = GetWorld();
    enum class EStep { LateJoin, Wipe, Respawn, Alive, Repeat, Revive, Reset, Verify, Done };
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(World,
        [World, Step = EStep::LateJoin, Wait = 0, ContactPass = 0, HittingGuest = false]() mutable
    {
        if (Step == EStep::Done) return;
        const bool Server = World->GetNetMode() == NM_ListenServer;
        auto* PC = World->GetFirstPlayerController();
        auto* Local = PC ? Cast<APlaygroundCharacter>(PC->GetPawn()) : nullptr;
        if (!Local) return;
        APlaygroundCharacter* Other = nullptr;
        for (TActorIterator<APlaygroundCharacter> It(World); It; ++It)
        {
            if (*It == Local) continue;
            if (Other) return; // Duplicate survivor.
            Other = *It;
        }
        auto* Host = Server ? Local : Other;
        auto* Guest = Server ? Other : Local;
        TArray<APlaygroundEnemy*> Enemies;
        for (TActorIterator<APlaygroundEnemy> It(World); It; ++It) Enemies.Add(*It);
        if (!Host || Enemies.Num() != 3) return;
        // Place the real enemy bodies so contact entry is repeatable without relying on chase routes.
        auto DriveContacts = [&](APlaygroundCharacter& Target)
        {
            const FVector Feet(Target.GetActorLocation().X, Target.GetActorLocation().Y, 0);
            for (int32 Index = 0; Index < Enemies.Num(); ++Index)
            {
                auto* Enemy = Enemies[Index];
                Enemy->SetActorTickEnabled(false);
                const bool bTouch = ContactPass < 5 ? Index == 0 : ContactPass == 6;
                const FVector Contact = Feet + FVector(60, 0, 0).RotateAngleAxis(Index * 120.f, FVector::UpVector);
                Enemy->SetActorLocation(bTouch ? Contact : FVector(900, 100, 0));
                Enemy->UpdateSurvivorContacts();
            }
            const int32 ExpectedHealth = ContactPass < 6 ? 75 : 0;
            if (Target.GetSurvivorStatus().Health != ExpectedHealth)
            {
                UE_LOG(LogTemp, Error, TEXT("Encounter contact %d expected %d health, got %d"),
                    ContactPass, ExpectedHealth, Target.GetSurvivorStatus().Health);
                Step = EStep::Done;
                return false;
            }
            if (++ContactPass < 7) return false;
            ContactPass = 0;
            return true;
        };
        const bool Frozen = Local->GetCharacterMovement()->MovementMode == MOVE_None;
        const bool Wiped = Guest && Guest->IsDead() && Host->IsDead() && Frozen;
        const bool Alive = Guest && !Guest->IsDead() && !Host->IsDead() && !Frozen
            && PC->GetViewTarget() == Local && Local->GetActorEnableCollision();
        auto Press = [PC](FKey Key)
        {
            for (EInputEvent Event : {IE_Pressed, IE_Released})
                PC->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Key, Event, FPlatformTime::Cycles64()));
        };
        switch (Step)
        {
        case EStep::LateJoin:
            if (Server && !Host->IsDead() && !DriveContacts(*Host)) return;
            if (!Host->IsDead()) return;
            UE_LOG(LogTemp, Display, TEXT("Encounter host dead"));
            if (Server)
                for (auto* Enemy : Enemies) Enemy->SetActorLocation(FVector(1000,0,0));
            Step = EStep::Wipe;
            break;
        case EStep::Wipe:
            if (Server && Guest && !Guest->IsDead() && !DriveContacts(*Guest)) return;
            if (!Wiped) return;
            UE_LOG(LogTemp, Display, TEXT("Encounter both dead"));
            // Make the same start the safest for both. The guest must avoid the host.
            if (Server)
                for (auto* Enemy : Enemies)
                {
                    Enemy->SetActorTickEnabled(false);
                    Enemy->SetActorLocation(FVector(900,100,0));
                }
            Step = EStep::Respawn;
            break;
        case EStep::Respawn:
            if (Server ? ++Wait < 10 : Host->IsDead()) return;
            if (auto* HUD = Cast<APlaygroundHUD>(PC->GetHUD()))
            {
                if (!PC->bShowMouseCursor || !PC->bEnableClickEvents) return;
                HUD->NotifyHitBoxClick(TEXT("Respawn"));
                Step = EStep::Alive;
            }
            break;
        case EStep::Alive:
            if (!Alive || PC->bShowMouseCursor || PC->bEnableClickEvents
                || FVector::Dist2D(Host->GetActorLocation(), FVector(-1300,-1300,0)) > 5
                || FVector::Dist2D(Guest->GetActorLocation(), FVector(-1300,1300,0)) > 5) return;
            if (Local->GetSurvivorStatus().Health != 100) return;
            Press(EKeys::R); // A second request while alive must be harmless.
            UE_LOG(LogTemp, Display, TEXT("Encounter both respawned"));
            Wait = 0;
            Step = EStep::Repeat;
            break;
        case EStep::Repeat:
            if (Server)
            {
                if (++Wait < 10) return;
                if (!HittingGuest)
                {
                    HittingGuest = DriveContacts(*Host);
                    return;
                }
                if (Guest && !Guest->IsDead() && !DriveContacts(*Guest)) return;
            }
            if (!Wiped) return;
            UE_LOG(LogTemp, Display, TEXT("Encounter second deaths"));
            Wait = 0;
            Local->ServerRespawn(1); // Delayed request for the first death must not clear the second.
            if (!Server) Press(EKeys::F8);
            Step = EStep::Revive;
            break;
        case EStep::Revive:
            if (!Frozen || ++Wait < 6) return;
            Press(EKeys::R);
            Wait = 0;
            Step = EStep::Reset;
            break;
        case EStep::Reset:
            if (!Alive) return;
            if (!Wait) UE_LOG(LogTemp, Display, TEXT("Encounter second recovery"));
            if (Server)
            {
                if (++Wait < 10) return;
                for (auto* Enemy : Enemies) Enemy->SetActorTickEnabled(false);
                Press(EKeys::F8);
            }
            Step = EStep::Verify;
            break;
        case EStep::Verify:
            if (!Alive || FVector::Dist2D(Host->GetActorLocation(), FVector(-1000,0,0)) > 5
                || FVector::Dist2D(Guest->GetActorLocation(), FVector(-400,0,0)) > 5) return;
            for (FVector Start : {FVector(1200,-1150,0), FVector(1200,1200,0), FVector(-100,1250,0)})
                if (!Enemies.ContainsByPredicate([Start](auto* Enemy) {
                    return Enemy->GetActorLocation().Equals(Start, 2);
                })) return;
            UE_LOG(LogTemp, Display, TEXT("Encounter reset"));
            Step = EStep::Done;
            break;
        case EStep::Done:
            break;
        }
    }), .1f, true);
}
#endif
