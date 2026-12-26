#include "PlaygroundGameMode.h"
#include "PlaygroundEnemy.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"
#include "PlaygroundMovement.h"
#include "Kismet/GameplayStatics.h"

#if UE_BUILD_DEVELOPMENT
namespace
{
    enum class EPhase
    {
        Setup, NoPlayers, Sprint, Cover, Joining, GuestVisible, ReturnHost, HideGuest,
        SwitchPlayer, ApproachGuest, OnStep, LeaveStep, Reacquire, Disconnect,
        Unreachable, Resume, Done
    };

    // Keep the pawn connected and fully occluded from every possible search point.
    void ConcealInPillar(APawn* Pawn)
    {
        Pawn->SetActorEnableCollision(false);
        Pawn->GetMovementComponent()->Deactivate();
        Pawn->SetActorLocation(FVector(800,750,98));
    }

    FString EnemyPositions(UWorld* World)
    {
        FString Result;
        for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
        {
            const FVector Point = It->GetActorLocation();
            Result += FString::Printf(TEXT(" %.0f,%.0f"), Point.X, Point.Y);
        }
        return Result;
    }

    // Same visible sprint, opposite turns behind the barrier. Compare replicated
    // actor coordinates in the two fixed-step runs until a player could reappear.
    void TestHiddenRoute(UWorld* World)
    {
        FTimerHandle Sample;
        World->GetTimerManager().SetTimer(Sample, FTimerDelegate::CreateWeakLambda(World,
            [World, Step = 0, BeforePause = FString()]() mutable
        {
            auto* Host = World->GetFirstPlayerController();
            APawn* Pawn = Host ? Host->GetPawn() : nullptr;
            auto* Movement = Pawn ? Cast<UPlaygroundMovement>(Pawn->GetMovementComponent()) : nullptr;
            if (!Movement) return;
            ++Step;
            if (Step == 1)
            {
                Pawn->TeleportTo(FVector(-440,250,98), FRotator::ZeroRotator);
                Movement->bWantsSprint = true;
                Movement->GroundFriction = Movement->BrakingDecelerationWalking = 0;
                Movement->Velocity = FVector(700,0,0);
                for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
                    It->SetActorLocation(FVector(-300,-150,0));
            }
            if (Step == 3)
            {
                if (Pawn->GetVelocity().X >= 690) UE_LOG(LogTemp, Display, TEXT("Trail sprint observed"));
                Movement->StopMovementImmediately();
                Pawn->TeleportTo(FVector(0,850,98), FRotator::ZeroRotator);
            }
            if (Step == 5)
            {
                const double X = FParse::Param(FCommandLine::Get(), TEXT("DoubleBack")) ? -120 : 120;
                Pawn->TeleportTo(FVector(X,850,98), FRotator::ZeroRotator);
            }
            if (Step == 20) ConcealInPillar(Pawn);
            if (Step >= 160 && Step <= 205)
                UE_LOG(LogTemp, Display, TEXT("Trail wander%s"), *EnemyPositions(World));
            if (Step >= 4 && Step <= 30)
                UE_LOG(LogTemp, Display, TEXT("Trail sample%s"), *EnemyPositions(World));
            if (Step == 20)
            {
                int32 Projected = 0;
                for (TActorIterator<APlaygroundEnemy> It(World); It; ++It)
                {
                    const FVector P = It->GetActorLocation();
                    if (P.X > 100 && FMath::Abs(P.Y - 250) < 5) ++Projected;
                }
                if (Projected == 3) UE_LOG(LogTemp, Display, TEXT("Trail sprint projected"));
            }
            if (Step == 30)
            {
                BeforePause = EnemyPositions(World);
                const double Start = World->GetTimeSeconds();
                UGameplayStatics::SetGamePaused(World, true);
                // Advance the core ticker beyond the longest search while world time is frozen.
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(World,
                    [World, Start, BeforePause](float)
                {
                    if (World->IsPaused() && World->GetTimeSeconds() == Start && EnemyPositions(World) == BeforePause)
                    {
                        UE_LOG(LogTemp, Display, TEXT("Trail clock frozen"));
                    }
                    UGameplayStatics::SetGamePaused(World, false);
                    return false;
                }), 13.f);
            }
            if (Step == 33 && EnemyPositions(World) != BeforePause)
                UE_LOG(LogTemp, Display, TEXT("Trail pause passed"));
        }), .1f, true);
    }
}
#endif

void APlaygroundGameState::BeginPlay()
{
    Super::BeginPlay();
#if UE_BUILD_DEVELOPMENT
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(), TEXT("DirectLAN"))) return;
    if (FParse::Param(FCommandLine::Get(), TEXT("TestPersistence")))
        return RunPersistenceTest();
    if (FParse::Param(FCommandLine::Get(), TEXT("TestEncounter")))
        return RunEncounterTest();
    if (!FParse::Param(FCommandLine::Get(), TEXT("TestChase"))) return;

    FTimerHandle Sample;
    if (GetNetMode() == NM_Standalone) return TestHiddenRoute(GetWorld());
    GetWorldTimerManager().SetTimer(Sample, FTimerDelegate::CreateWeakLambda(this,
        [this, Phase = EPhase::Setup, Time = 0, WasSearching = false, Resting = TWeakObjectPtr<APawn>(),
         LastSeen = TMap<APlaygroundEnemy*, double>(),
         Paused = TSet<APlaygroundEnemy*>(), Resumed = TSet<APlaygroundEnemy*>()]() mutable
    {
        const FVector Start(0,300,98), Across(800,100,98), Finish(-1350,100,98);
        const FVector Step(350,-350,143);
        int32 Count = 0;
        bool AtStart = true, AtGuest = true, AtFinish = true, LeftGuest = true, MovingWest = true;
        bool Searching = true, Roaming = true, Investigating = true;

        for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It)
        {
            ++Count;
            if (HasAuthority() && Phase == EPhase::Setup)
            {
                // Measure sustained approach slots without ending pursuit on first touch.
                It->bDamageOnContact = false;
                It->SetActorLocation(FVector((Count-2)*100, -100, 0));
            }
            const FVector P = It->GetActorLocation();

            AtStart &= FVector::Dist2D(P, Start) < 80;
            MovingWest &= P.X < -10;
            AtGuest &= FVector::Dist2D(P, Across) < 80;
            AtFinish &= FVector::Dist2D(P, Finish) < 80;
            LeftGuest &= P.X < 600 && P.Y > 0;
            if (HasAuthority())
            {
                using Mode = APlaygroundEnemy::EActivity;
                Searching &= It->Activity == Mode::Search;
                Investigating &= It->Activity == Mode::Investigate;
                Roaming &= It->Activity == Mode::Roam;
                if (Phase == EPhase::Sprint) LastSeen.Add(*It, It->SeenAt);
                if (Phase == EPhase::Cover && (!It->Sighting.Equals(FVector(0,300,0), 2) || It->SeenAt != LastSeen.FindRef(*It)))
                    UE_LOG(LogTemp, Error, TEXT("Chase hidden observation changed"));
                if (Phase == EPhase::Resume && It->Activity == Mode::Roam)
                {
                    if (!It->HasDestination && It->ResumeAt > GetWorld()->GetTimeSeconds()) Paused.Add(*It);
                    if (Paused.Contains(*It) && It->HasDestination && It->PreviousStop &&
                        FVector::Distance(P, It->PreviousStop.GetValue()) > 50) Resumed.Add(*It);
                }
            }
            if (!ClearPath(P, P)) UE_LOG(LogTemp, Error, TEXT("Chase obstacle violation"));
        }
        UE_LOG(LogTemp, Display, TEXT("Chase sample %d%s"), Count, *EnemyPositions(GetWorld()));
        if (Count != 3) return;
        if (!HasAuthority())
        {
            if (AtGuest && Phase == EPhase::Setup)
            {
                UE_LOG(LogTemp, Display, TEXT("Chase guest synchronized"));
                Phase = EPhase::Done;
            }
            return;
        }
        APlayerController* Host = GetWorld()->GetFirstPlayerController();
        APlayerController* Guest = nullptr;
        for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
            if (It->Get() != Host) Guest = It->Get();
        if (Phase == EPhase::Setup && Host && Host->GetPawn())
        {
            Resting = Host->GetPawn();
            Host->UnPossess();
            for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It) It->StartRoaming();
            Phase = EPhase::NoPlayers;
        }
        else if (Phase == EPhase::NoPlayers && ++Time >= 5 && Resting.IsValid())
        {
            if (Roaming) UE_LOG(LogTemp, Display, TEXT("Chase roaming without players"));
            int32 Index = 0;
            for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It)
                It->SetActorLocation(FVector((Index++ - 1)*100, -100, 0));
            Host->Possess(Resting.Get());
            Resting->TeleportTo(Start, FRotator::ZeroRotator);
            Time = 0;
            Phase = EPhase::Sprint;
        }
        else if (Phase == EPhase::Sprint && ++Time == 2)
        {
            // Break sight during active pursuit, then move laterally behind the wall.

            Host->GetPawn()->TeleportTo(FVector(0,850,98), FRotator::ZeroRotator);
            Time = 0;
            Phase = EPhase::Cover;
        }
        else if (Phase == EPhase::Cover)
        {
            if (Time == 0 && Investigating) UE_LOG(LogTemp, Display, TEXT("Chase investigating"));
            if (++Time == 1) Host->GetPawn()->TeleportTo(FVector(150,850,98), FRotator::ZeroRotator);
            if (Time >= 3 && Searching)
            {
                UE_LOG(LogTemp, Display, TEXT("Chase searched frozen sighting"));
                ConcealInPillar(Host->GetPawn());
                WasSearching = true;
                Phase = EPhase::Joining;
            }
        }
        else if (Phase == EPhase::Joining)
        {
            if (Guest && Guest->GetPawn())
            {
                Guest->GetPawn()->TeleportTo(Start, FRotator::ZeroRotator);
                Phase = EPhase::GuestVisible;
            }
            else WasSearching = Searching;
        }
        else if (Phase == EPhase::GuestVisible && Guest && Guest->GetPawn())
        {
            bool Switched = WasSearching;
            for (TActorIterator<APlaygroundEnemy> It(GetWorld()); It; ++It)
                Switched &= It->Activity == APlaygroundEnemy::EActivity::Chase && It->WitnessedPawn.Get() == Guest->GetPawn();
            if (Switched) UE_LOG(LogTemp, Display, TEXT("Chase guest interrupted search"));
            Guest->GetPawn()->TeleportTo(FVector(0,850,98), FRotator::ZeroRotator);
            APawn* Pawn = Host->GetPawn();
            Pawn->SetActorLocation(Start);
            Pawn->SetActorEnableCollision(true);
            Pawn->GetMovementComponent()->Activate();
            Phase = EPhase::ReturnHost;
        }
        else if (Phase == EPhase::ReturnHost && AtStart)
        {
            UE_LOG(LogTemp, Display, TEXT("Chase reached host"));
            Phase = EPhase::HideGuest;
        }
        else if (Phase == EPhase::HideGuest && Guest && Guest->GetPawn())
        {
            Host->GetPawn()->TeleportTo(Finish, FRotator::ZeroRotator);
            Guest->GetPawn()->TeleportTo(FVector(0,850,98), FRotator::ZeroRotator);
            Phase = EPhase::SwitchPlayer;
        }
        else if (Phase == EPhase::SwitchPlayer && Guest && Guest->GetPawn())
        {
            if (MovingWest) UE_LOG(LogTemp, Display, TEXT("Chase ignored closer hidden guest"));
            Guest->GetPawn()->TeleportTo(Across, FRotator::ZeroRotator);
            Phase = EPhase::ApproachGuest;
        }
        else if (Phase == EPhase::ApproachGuest && AtGuest && Guest)
        {
            UE_LOG(LogTemp, Display, TEXT("Chase reached guest"));
            Time = 0;
            Phase = EPhase::OnStep;
        }
        else if (Phase == EPhase::OnStep && Guest && Guest->GetPawn() && ++Time == 5)
        {
            // The low step leaves the guest visible but too far from every edge.
            Guest->GetPawn()->TeleportTo(Step, FRotator::ZeroRotator);
            Time = 0;
            Phase = EPhase::LeaveStep;
        }
        else if (Phase == EPhase::LeaveStep && Guest && Guest->GetPawn() && ++Time == 3)
        {
            if (LeftGuest && Guest->GetPawn()->GetActorLocation().Equals(Step, 4))
                UE_LOG(LogTemp, Display, TEXT("Chase switched from unreachable guest"));
            Guest->GetPawn()->TeleportTo(Across, FRotator::ZeroRotator);
            Phase = EPhase::Reacquire;
        }
        else if (Phase == EPhase::Reacquire && Guest && AtGuest)
        {
            UE_LOG(LogTemp, Display, TEXT("Chase reacquired guest"));
            Phase = EPhase::Disconnect;
        }
        else if (Phase == EPhase::Disconnect && !Guest && AtFinish)
        {
            UE_LOG(LogTemp, Display, TEXT("Chase retargeted host"));

            Time = 0;
            Host->GetPawn()->TeleportTo(Step, FRotator::ZeroRotator);
            Phase = EPhase::Unreachable;
        }
        else if (Phase == EPhase::Unreachable)
        {
            if (++Time == 2 && Roaming)
            {
                UE_LOG(LogTemp, Display, TEXT("Chase roaming after unreachable host"));
                Host->UnPossess();
                Phase = EPhase::Resume;
            }
        }
        else if (Phase == EPhase::Resume && Resumed.Num() == 3)
        {
            UE_LOG(LogTemp, Display, TEXT("Chase resumed roaming"));
            Phase = EPhase::Done;
        }
    }), .2f, true);
#endif
}
