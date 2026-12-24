#include "PlaygroundHUD.h"

#if UE_BUILD_DEVELOPMENT
#include "PlaygroundGameInstance.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

// Run explicitly in an unattended Development build. This creates a real Steam lobby.
static FAutoConsoleCommandWithWorld MenuCheck(TEXT("Playground.TestMenu"),
    TEXT("Check solo pause, host in place and return to solo."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
{
    if (!FApp::IsUnattended() || !World || World->GetNetMode() != NM_Standalone) return;
    auto* PC = World->GetFirstPlayerController();
    auto* HUD = PC ? Cast<APlaygroundHUD>(PC->GetHUD()) : nullptr;
    if (!HUD || !PC->GetPawn() || !World->IsPaused()) return;
    HUD->NotifyHitBoxClick(TEXT("Resume"));
    // Use real time so the test can advance even when the world is paused.
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(HUD,
        [HUD, World, PC, Pawn = PC->GetPawn(), Step = 0, Start = World->GetTimeSeconds(),
         Location = FVector::ZeroVector, Rotation = FRotator::ZeroRotator](float) mutable
    {
        auto* Game = World->GetGameInstance<UPlaygroundGameInstance>();
        const float Now = World->GetTimeSeconds();
        bool Passed = PC->GetPawn() == Pawn;
        switch (Step)
        {
        case 0:
            Passed &= Now > Start;
            Pawn->SetActorLocation(FVector(-830, 90, Pawn->GetActorLocation().Z));
            PC->SetControlRotation(FRotator(-10, 35, 0));
            Location = Pawn->GetActorLocation();
            Rotation = PC->GetControlRotation();
            HUD->ToggleMenu();
            Passed &= World->IsPaused();
            break;
        case 1:
            Passed &= Now == Start;
            HUD->NotifyHitBoxClick(TEXT("Friends"));
            break;
        case 2:
            if (Game->IsSearching()) return true;
            HUD->NotifyHitBoxClick(TEXT("Back"));
            HUD->NotifyHitBoxClick(TEXT("Host"));
            Passed &= !World->IsPaused();
            break;
        case 3:
            if (!Game->IsHosting() && !Game->IsIdle()) return true;
            Passed &= Game->IsHosting() && World->GetNetMode() == NM_ListenServer;
            HUD->ToggleMenu();
            Passed &= !World->IsPaused();
            break;
        case 4:
            Passed &= Now > Start;
            HUD->NotifyHitBoxClick(TEXT("Leave"));
            break;
        case 5:
            Passed &= World->GetNetMode() == NM_Standalone && Game->IsIdle();
            HUD->ToggleMenu();
            Passed &= World->IsPaused();
            break;
        }
        Passed &= Location.Equals(Pawn->GetActorLocation(), 1.f) && Rotation.Equals(PC->GetControlRotation(), .1f);
        UE_LOG(LogTemp, Display, TEXT("Menu check %d: %s"), Step, Passed ? TEXT("PASS") : TEXT("FAIL"));
        Start = Now;
        return Passed && ++Step <= 5;
    }), .7f);
}));
#endif
