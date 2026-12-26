#if UE_BUILD_DEVELOPMENT
#include "PlaygroundGameMode.h"
#include "PlaygroundCharacter.h"
#include "PlaygroundEnemy.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

// Connect three short-lived LAN clients in sequence to the same unattended host.
static FAutoConsoleCommandWithWorld ReconnectCheck(TEXT("Playground.TestReconnect"),
    TEXT("Check guest cleanup, restore and occupied fallback."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
{
    if (!FApp::IsUnattended() || !World || World->GetNetMode() != NM_ListenServer
        || !FParse::Param(FCommandLine::Get(), TEXT("TestReconnect"))
        || !FParse::Param(FCommandLine::Get(), TEXT("DirectLAN"))) return;
    auto* Host = World->GetFirstPlayerController();
    if (!Host || !Host->GetPawn()) return;
    // Keep the host alive to block the saved position on the third connection.
    for (TActorIterator<APlaygroundEnemy> It(World); It; ++It) It->SetActorTickEnabled(false);
    Host->GetPawn()->TeleportTo(FVector(-820, 200, 100), FRotator::ZeroRotator);
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(Host,
        [World, Host, Owner = Host->GetPawn(), Step = 0](float) mutable
    {
        APlayerController* Guest = nullptr;
        for (auto It = World->GetPlayerControllerIterator(); It; ++It)
            if (It->Get() != Host) Guest = It->Get();
        const bool Joining = Step % 2 == 0;
        if (Joining != (Guest != nullptr) || (Guest && !Guest->GetPawn())) return true;
        int32 Pawns = 0;
        for (TActorIterator<APlaygroundCharacter> It(World); It; ++It) ++Pawns;
        const int32 Expected = Joining ? 2 : 1;
        bool Passed = Host->GetPawn() == Owner && Pawns == Expected
            && World->GetGameState()->PlayerArray.Num() == Expected;
        const FVector Spot(-625, 255, 98);
        const FRotator View(-12, 65, 0);
        if (Step == 0)
        {
            Passed &= Guest->GetPawn()->TeleportTo(Spot, FRotator(0, View.Yaw, 0));
            Guest->SetControlRotation(View);
            Guest->ClientSetRotation(View, true);
            CastChecked<APlaygroundCharacter>(Guest->GetPawn())->Die();
        }
        if (Step == 2 || Step == 4)
            Passed &= CastChecked<APlaygroundCharacter>(Guest->GetPawn())->IsDead();
        if (Step == 2)
            Passed &= Guest->GetPawn()->GetActorLocation().Equals(Spot, 3)
                && Guest->GetControlRotation().Equals(View, .5);
        if (Step == 3)
        {
            Passed &= Owner->TeleportTo(Spot, FRotator::ZeroRotator);
            // The saved capsule and both normal starts are unsafe.
            for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
                if (It->GetEncounterId() < 2)
                    It->SetActorLocation(FVector(-1000 + 600 * It->GetEncounterId(), 0, 0));
        }
        if (Step == 4)
        {
            const FVector Here = Guest->GetPawn()->GetActorLocation();
            Passed &= FVector::Dist2D(Here, Spot) > 100 && FMath::Abs(FMath::Abs(Here.X) - 1300) < 1;
            for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
                Passed &= FVector::Dist2D(Here, It->GetActorLocation()) > 300;
        }
        UE_LOG(LogTemp, Display, TEXT("Reconnect check %d: %s pawns=%d"), Step, Passed ? TEXT("PASS") : TEXT("FAIL"), Pawns);
        return Passed && ++Step < 6;
    }), .5f);
}));
#endif
