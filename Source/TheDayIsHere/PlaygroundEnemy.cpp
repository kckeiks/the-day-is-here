#include "PlaygroundEnemy.h"
#include "PlaygroundCharacter.h"
#include "PlaygroundGameMode.h"
#include "PlaygroundMovement.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

APlaygroundEnemy::APlaygroundEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bAlwaysRelevant = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(40);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Feet")));
    Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
    Body->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Unlit(
        TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial"));
    auto Part = [this](FName Name, FVector Position, FVector Size)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(Body);
        Mesh->SetStaticMesh(Cube.Object);
        Mesh->SetMaterial(0, Unlit.Object);
        Mesh->SetRelativeLocation(Position);
        Mesh->SetRelativeScale3D(Size / 100);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parts.Add(Mesh);
    };
    Part(TEXT("LeftLeg"), {0,-13,37}, {20,19,74});
    Part(TEXT("RightLeg"), {0,13,37}, {20,19,74});
    Part(TEXT("Chest"), {0,0,106}, {38,48,72});
    Part(TEXT("Head"), {12,0,159}, {38,38,40});
    Part(TEXT("LeftArm"), {11,-30,106}, {18,14,74});
    Part(TEXT("RightArm"), {11,30,106}, {18,14,74});
    Part(TEXT("Mask"), {31,0,161}, {4,35,16});
    Part(TEXT("Eyes"), {34,0,161}, {3,28,5});
}

void APlaygroundEnemy::BeginPlay()
{
    Super::BeginPlay();
    LastPosition = GetActorLocation();
    if (GetNetMode() == NM_DedicatedServer) return;
    const FColor Dark(70, 14, 29), Red(230, 38, 48), Crimson(150, 22, 38);
    const FColor Colors[] = {Dark, Dark, Red, Crimson, Crimson, Crimson, Dark, FColor(255, 212, 70)};
    for (int32 I = 0; I < Parts.Num(); ++I)
        if (auto* Material = Parts[I]->CreateDynamicMaterialInstance(0))
            Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Colors[I]));
}

void APlaygroundEnemy::InitializeEncounter(int32 Index)
{
    EncounterId = Index;
    InitialTransform = GetActorTransform();
    int32 Seed = FMath::Rand();
    FParse::Value(FCommandLine::Get(), TEXT("ZombieSeed="), Seed);
    Random.Initialize(Seed ^ (Index * 7919));
    // Spread around a stationary target instead of stacking three bodies.
    ApproachOffset = FVector(73, 0, 0).RotateAngleAxis(Index * 120.f, FVector::UpVector);
}

void APlaygroundEnemy::ResetEncounter()
{
    RestorePosition(InitialTransform.GetLocation());
}

void APlaygroundEnemy::RestorePosition(FVector Position)
{
    SnapToStart(Position, InitialTransform.Rotator());
    ContactingSurvivors.Reset();
    Random.Reset();
    PreviousStop.Reset();
    Checked.Reset();
    StartRoaming();
    ForceNetUpdate();
}

void APlaygroundEnemy::SnapToStart_Implementation(FVector Location, FRotator Rotation)
{
    SetActorLocationAndRotation(Location, Rotation);
    LastPosition = Location;
    Body->SetRelativeLocation(FVector::ZeroVector);
    Stride = 0;
}

bool APlaygroundEnemy::OverlapsSurvivor(const APlaygroundCharacter& Player) const
{
    if (Player.IsDead()) return false;
    // Enemy bodies use the same footprint for routing and contact.
    const FVector Here = GetActorLocation();
    const auto* Capsule = Player.GetCapsuleComponent();
    const FVector Center = Player.GetActorLocation();
    const double Half = Capsule->GetScaledCapsuleHalfHeight();
    return Center.Z - Half <= Here.Z + BodyHeight && Center.Z + Half >= Here.Z
        && FVector::Dist2D(Here, Center) <= BodyRadius + Capsule->GetScaledCapsuleRadius();
}

bool APlaygroundEnemy::HasContinuousContact(APlaygroundCharacter& Player) const
{
    return ContactingSurvivors.Contains(TWeakObjectPtr<APlaygroundCharacter>(&Player)) && OverlapsSurvivor(Player);
}

void APlaygroundEnemy::RestoreContact(APlaygroundCharacter& Player)
{
    if (OverlapsSurvivor(Player)) ContactingSurvivors.Add(TWeakObjectPtr<APlaygroundCharacter>(&Player));
}

void APlaygroundEnemy::UpdateSurvivorContacts()
{
    if (!bDamageOnContact) return;
    TSet<TWeakObjectPtr<APlaygroundCharacter>> CurrentContacts;
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        auto* Player = It->IsValid() ? Cast<APlaygroundCharacter>(It->Get()->GetPawn()) : nullptr;
        if (IsValid(Player) && OverlapsSurvivor(*Player))
        {
            const TWeakObjectPtr<APlaygroundCharacter> Contact(Player);
            CurrentContacts.Add(Contact);
            if (!ContactingSurvivors.Contains(Contact)) Player->TakeEnemyContactDamage();
        }
    }
    ContactingSurvivors = MoveTemp(CurrentContacts);
}

void APlaygroundEnemy::Chase(float DeltaSeconds)
{
    const FVector Here = GetActorLocation();
    const FVector Eyes = Here + FVector(0, 0, 161);
    const auto* Arena = GetWorld()->GetGameState<APlaygroundGameState>();
    if (!Arena) return;
    FVector Waypoint = Here;
    APlaygroundCharacter* Nearest = nullptr;
    bool TrailValid = false;
    FVector StandingSpot;
    double Best = TNumericLimits<double>::Max();
    for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        auto* Player = It->IsValid() ? Cast<APlaygroundCharacter>(It->Get()->GetPawn()) : nullptr;
        if (!IsValid(Player) || Player->IsDead()) continue;
        if (Player == WitnessedPawn.Get()) TrailValid = true;
        const double Distance = FVector::DistSquared(Here + FVector(0,0,96), Player->GetActorLocation());
        // Trace from the visor to first-person eye height. Low steps don't hide a player.
        const FVector PlayerEyes = Player->GetActorLocation() + FVector(0, 0, 64);
        if (Distance >= Best || GetWorld()->LineTraceTestByChannel(Eyes, PlayerEyes, ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(EnemySight), false, Player))) continue;

        if (Player == WitnessedPawn.Get()) TrailValid = false;
        // Ground chasers cannot reach a player whose feet are above their head.
        const double Feet = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (Feet > Here.Z + BodyHeight) continue;
        FVector Candidate, Spot;
        if (Arena->FindChaseWaypoint(Here, Player->GetActorLocation(), ApproachOffset, Candidate, Spot))
        {
            Waypoint = Candidate;
            StandingSpot = Spot;
            Best = Distance;
            Nearest = Player;
        }
    }
    if (!Nearest)
    {
        // Only a still-possessed pawn behind cover can leave a trail.
        if (!TrailValid && Activity != EActivity::Roam) StartRoaming();
        FollowTrail(*Arena, DeltaSeconds);
        return;
    }
    Activity = EActivity::Chase;
    WitnessedPawn = Nearest;
    SeenAt = GetWorld()->GetTimeSeconds();
    ObservedVelocity = Nearest->GetVelocity();
    ObservedVelocity.Z = 0;
    Sighting = Nearest->GetActorLocation();
    Sighting.Z = 0;
    FVector Unused;
    Destination = Arena->FindGroundWaypoint(Here, Sighting, Unused) ? Sighting : StandingSpot;
    HasDestination = true;
    const FVector PlayerPosition = Nearest->GetActorLocation();
    constexpr double Speed = UPlaygroundMovement::SprintSpeed * .8;
    const FVector Next = Here + (Waypoint - Here).GetClampedToMaxSize(Speed * DeltaSeconds);
    const FVector Facing = Best < 150 * 150 ? PlayerPosition - Here : Waypoint - Here;
    const FRotator Heading = Facing.IsNearlyZero() ? GetActorRotation() : FRotator(0, Facing.Rotation().Yaw, 0);
    SetActorLocationAndRotation(Next, Heading);
}

void APlaygroundEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (HasAuthority())
    {
        UpdateSurvivorContacts();
        Chase(DeltaSeconds);
    }
    if (GetNetMode() == NM_DedicatedServer) return;

    // Only the model interpolates on guests. The root follows replicated movement.
    const FVector Here = GetActorLocation();
    const FVector Visible = HasAuthority() ? Here : FMath::VInterpTo(LastPosition, Here, DeltaSeconds, 24);
    const float Travel = FVector::Distance(Visible, LastPosition);
    LastPosition = Visible;
    Body->SetWorldLocation(Visible);
    Stride = FMath::Fmod(Stride + Travel * .04f, 2 * PI);
    const float Swing = Travel > .1f ? 28.f * FMath::Sin(Stride) : 0;
    Parts[0]->SetRelativeRotation(FRotator(Swing, 0, 0));
    Parts[1]->SetRelativeRotation(FRotator(-Swing, 0, 0));
    Parts[4]->SetRelativeRotation(FRotator(45 - Swing, 0, 0));
    Parts[5]->SetRelativeRotation(FRotator(45 + Swing, 0, 0));
}

void APlaygroundEnemy::StartRoaming()
{
    Activity = EActivity::Roam;
    WitnessedPawn.Reset();
    HasDestination = false;
    ResumeAt = 0;
}

bool APlaygroundEnemy::PickDestination(const APlaygroundGameState& Arena)
{
    const bool Searching = Activity == EActivity::Search;
    const FVector Here = GetActorLocation();
    const FVector Origin = Searching ? Sighting : Here;
    const FVector Forward = Searching ? ObservedVelocity.GetSafeNormal() : FVector::ZeroVector;
    double BestScore = -1;
    auto Consider = [&](FVector Point, double Bonus)
    {
        const double Distance = FVector::Distance(Origin, Point);
        if (Searching)
        {
            if (Distance < 400 || Distance > 800 || FVector::Distance(Here, Point) < 150) return;
            for (const FVector& Past : Checked)
                if (FVector::Distance(Past, Point) < 200) return;
        }
        else if (PreviousStop && FVector::Distance(PreviousStop.GetValue(), Point) < 250) return;

        const double Score = Random.FRand() + Bonus +
            .35 * FVector::DotProduct(Forward, (Point - Origin).GetSafeNormal());
        FVector Next;
        if (Score > BestScore && Arena.FindGroundWaypoint(Here, Point, Next))
        {
            BestScore = Score;
            Destination = Point;
        }
    };
    if (Searching)
        for (const FVector& Corner : Arena.GetRouteCorners()) Consider(Corner, .25);
    for (int32 I = 0; I < 24; ++I)
    {
        const float Radius = Searching ? Random.FRandRange(400.f, 800.f) : Random.FRandRange(500.f, 1200.f);
        Consider(Origin + FVector(Radius, 0, 0).RotateAngleAxis(Random.FRandRange(0.f, 360.f), FVector::UpVector), 0);
        if (!Searching && BestScore >= 0) break;
    }
    if (BestScore < 0) return false;
    if (Searching) Checked.Add(Destination);
    else
    {
        PreviousStop = Here;
        RoamSpeed = Random.FRandRange(100.f, 180.f);
    }
    return true;
}

void APlaygroundEnemy::FollowTrail(const APlaygroundGameState& Arena, float DeltaSeconds)
{
    const double Now = GetWorld()->GetTimeSeconds();
    const FVector Here = GetActorLocation();
    if (Activity == EActivity::Chase) Activity = EActivity::Investigate;
    if (Activity == EActivity::Search && Now >= SearchEnd) StartRoaming();
    if (!HasDestination)
    {
        if (Activity == EActivity::Roam && Now < ResumeAt) return;
        if (!PickDestination(Arena))
        {
            StartRoaming();
            ResumeAt = Now + .25;
            return;
        }
        HasDestination = true;
    }

    FVector Waypoint;
    if (Arena.FindGroundWaypoint(Here, Destination, Waypoint))
    {
        const double Speed = Activity == EActivity::Roam ? RoamSpeed :
            Activity == EActivity::Search ? 250. : 480.;
        const FVector Move = (Waypoint - Here).GetClampedToMaxSize(Speed * DeltaSeconds);
        if (!Move.IsNearlyZero()) SetActorLocationAndRotation(Here + Move, Move.Rotation());
        if (!GetActorLocation().Equals(Destination, .1)) return;
    }
    HasDestination = false;
    if (Activity == EActivity::Roam)
    {
        ResumeAt = Now + Random.FRandRange(1.f, 4.f);
        return;
    }
    if (Activity == EActivity::Search)
    {
        if (--ChecksLeft <= 0) StartRoaming();
        return;
    }
    if (Activity == EActivity::Investigate && ObservedVelocity.Size() > 10)
    {
        const FVector Ahead = Sighting + ObservedVelocity * Random.FRandRange(.75f, 1.25f);
        if (Arena.FindGroundWaypoint(GetActorLocation(), Ahead, Waypoint))
        {
            Activity = EActivity::Predict;
            Destination = Ahead;
            HasDestination = true;
            return;
        }
    }
    Activity = EActivity::Search;
    SearchEnd = Now + Random.FRandRange(6.f, 12.f);
    ChecksLeft = Random.RandRange(2, 3);
    Checked.Reset();
    Checked.Add(GetActorLocation());
}
