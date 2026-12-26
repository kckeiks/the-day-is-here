#include "PlaygroundCharacter.h"

#include "PlaygroundMovement.h"
#include "PlaygroundGameMode.h"
#include "PlaygroundGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
    const FColor PlayerColors[] = {
        FColor(24, 210, 255), FColor(255, 130, 24), FColor(99, 239, 88), FColor(255, 90, 182),
        FColor(252, 226, 42), FColor(162, 115, 255), FColor(255, 75, 71), FColor(68, 255, 196)
    };

    constexpr float WalkSpeed = 450.f;
    constexpr float MinMantleHeight = 55.f;
    constexpr float LandingClearance = 4.f;
    constexpr float LiftDuration = 0.35f;
    constexpr float CrossDuration = 0.24f;
}

APlaygroundCharacter::APlaygroundCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UPlaygroundMovement>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick = true;
    bAlwaysRelevant = true;
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
    bUseControllerRotationYaw = true;
    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
    FirstPersonCamera->bUsePawnControlRotation = true;

    // Attach to the smoothed character mesh. Only the capsule handles collision.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Unlit(
        TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial"));
    auto AddPart = [this](FName Name, FVector Offset, FVector Scale, bool bLimb = false)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetMesh());
        Part->SetStaticMesh(Cube.Object);
        Part->SetMaterial(0, Unlit.Object);
        (bLimb ? LimbParts : BodyParts).Add(Part);
        Part->SetRelativeLocation(Offset);
        Part->SetRelativeScale3D(Scale);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetOwnerNoSee(true);
    };
    AddPart(TEXT("Head"), FVector(0, 0, 70), FVector(.34, .34, .36));
    AddPart(TEXT("Visor"), FVector(17, 0, 71), FVector(.05, .29, .12), true);
    AddPart(TEXT("Torso"), FVector(0, 0, 16), FVector(.32, .44, .70));
    AddPart(TEXT("LeftArm"), FVector(0, -30, 12), FVector(.16, .14, .68), true);
    AddPart(TEXT("RightArm"), FVector(0, 30, 12), FVector(.16, .14, .68), true);
    AddPart(TEXT("LeftLeg"), FVector(0, -12, -57), FVector(.22, .19, .78), true);
    AddPart(TEXT("RightLeg"), FVector(0, 12, -57), FVector(.22, .19, .78), true);

    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->JumpZVelocity = 500.f;
    GetCharacterMovement()->AirControl = 0.25f;
}

void APlaygroundCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        // Reuse vacated colors without changing anyone else's identity.
        bool Used[UE_ARRAY_COUNT(PlayerColors)] = {};
        for (TActorIterator<APlaygroundCharacter> It(GetWorld()); It; ++It)
        {
            if (*It != this) Used[It->ColorIndex] = true;
        }
        for (uint8 Index = 0; Index < UE_ARRAY_COUNT(PlayerColors); ++Index)
        {
            if (!Used[Index])
            {
                ColorIndex = Index;
                break;
            }
        }
    }
    ApplyPlayerColor();
}

FLinearColor APlaygroundCharacter::GetPlayerColor() const
{
    return FLinearColor::FromSRGBColor(PlayerColors[ColorIndex]);
}

void APlaygroundCharacter::ApplyPlayerColor()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    auto Tint = [](const TArray<TObjectPtr<UStaticMeshComponent>>& Parts, FLinearColor Color)
    {
        if (UMaterialInstanceDynamic* Material = Parts[0]->CreateDynamicMaterialInstance(0))
        {
            Material->SetVectorParameterValue(TEXT("Color"), Color);
            for (UStaticMeshComponent* Part : Parts) Part->SetMaterial(0, Material);
        }
    };
    Tint(BodyParts, GetPlayerColor());
    Tint(LimbParts, GetPlayerColor() * 0.36f);
}

void APlaygroundCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APlaygroundCharacter, bIsMantling);
    DOREPLIFETIME(APlaygroundCharacter, ColorIndex);
    DOREPLIFETIME(APlaygroundCharacter, ActiveDeath);
}

void APlaygroundCharacter::Die()
{
    if (!HasAuthority() || IsDead()) return;
    ActiveDeath = ++DeathCount;
    bIsMantling = false;
    ApplyLifeState();
    ForceNetUpdate();
}

void APlaygroundCharacter::ApplyLifeState()
{
    StopJumping();
    StopSprint();
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
    if (IsDead()) GetCharacterMovement()->DisableMovement();
    else GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    SetActorEnableCollision(!IsDead());
    for (const auto& Part : BodyParts) Part->SetVisibility(!IsDead());
    for (const auto& Part : LimbParts) Part->SetVisibility(!IsDead());
}

void APlaygroundCharacter::RequestRespawn()
{
    if (IsDead()) ServerRespawn(ActiveDeath);
}

void APlaygroundCharacter::ServerRespawn_Implementation(uint32 ObservedDeath)
{
    if (!IsDead() || ObservedDeath != ActiveDeath || !Controller) return;
    if (auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>())
        Mode->Respawn(*this);
}

void APlaygroundCharacter::ResetEncounter()
{
    if (!HasAuthority() || !IsLocallyControlled()) return;
    if (auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>())
        Mode->ResetEncounter();
}

void APlaygroundCharacter::ReturnToStart(const AActor& Start)
{
    if (!HasAuthority() || !Controller) return;
    RestoreSurvivor(Start.GetActorLocation(), Start.GetActorRotation(), false);
}

void APlaygroundCharacter::RestoreSurvivor(FVector Location, FRotator View, bool bDead)
{
    if (!HasAuthority() || !Controller) return;
    ActiveDeath = bDead ? ++DeathCount : 0;
    bIsMantling = false;
    TeleportTo(Location, FRotator(0, View.Yaw, 0), false, true);
    Controller->SetControlRotation(View);
    ApplyLifeState();
    // The autonomous proxy predicts its own movement, including on a live reset.
    if (!IsLocallyControlled()) ClientReturnToStart(GetActorLocation(), View);
    ForceNetUpdate();
}

void APlaygroundCharacter::ClientReturnToStart_Implementation(FVector Location, FRotator View)
{
    TeleportTo(Location, View, false, true);
    if (Controller) Controller->SetControlRotation(View);
    if (!IsDead()) ApplyLifeState();
}

void APlaygroundCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (HasAuthority() && bIsMantling)
    {
        UpdateMantle(DeltaSeconds);
    }
}

void APlaygroundCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (Game && Game->IsSteamPlay())
    {
        PlayerInputComponent->BindKey(EKeys::F5, IE_Pressed, Game, &UPlaygroundGameInstance::HostSteam);
        PlayerInputComponent->BindKey(EKeys::F6, IE_Pressed, Game, &UPlaygroundGameInstance::ShowSteamFriends);
        PlayerInputComponent->BindKey(EKeys::F7, IE_Pressed, Game, &UPlaygroundGameInstance::LeaveSteam);
    }
    PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ThisClass::RequestRespawn);
    if (HasAuthority()) PlayerInputComponent->BindKey(EKeys::F8, IE_Pressed, this, &ThisClass::ResetEncounter);
    PlayerInputComponent->BindAxis("MoveForward", this, &APlaygroundCharacter::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &APlaygroundCharacter::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &APawn::AddControllerYawInput);
    PlayerInputComponent->BindAxis("LookUp", this, &APawn::AddControllerPitchInput);
    PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &APlaygroundCharacter::JumpOrMantle);
    PlayerInputComponent->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction("Sprint", IE_Pressed, this, &APlaygroundCharacter::StartSprint);
    PlayerInputComponent->BindAction("Sprint", IE_Released, this, &APlaygroundCharacter::StopSprint);
}

void APlaygroundCharacter::MoveForward(float Value)
{
    if (!IsDead() && !bIsMantling) AddMovementInput(GetActorForwardVector(), Value);
}

void APlaygroundCharacter::MoveRight(float Value)
{
    if (!IsDead() && !bIsMantling) AddMovementInput(GetActorRightVector(), Value);
}

void APlaygroundCharacter::StartSprint()
{
    if (!IsDead()) CastChecked<UPlaygroundMovement>(GetCharacterMovement())->bWantsSprint = true;
}

void APlaygroundCharacter::StopSprint()
{
    CastChecked<UPlaygroundMovement>(GetCharacterMovement())->bWantsSprint = false;
}

void APlaygroundCharacter::JumpOrMantle()
{
    if (IsDead() || bIsMantling) return;

    if (HasAuthority())
    {
        if (!TryStartMantle()) Jump();
    }
    else
    {
        // Local trace selects the input intent only. The server revalidates from
        // its own character position and never trusts a client-supplied target.
        FVector Lift, End;
        if (FindMantleTarget(Lift, End)) ServerTryMantle();
        else Jump();
    }
}

void APlaygroundCharacter::ServerTryMantle_Implementation()
{
    TryStartMantle();
}

bool APlaygroundCharacter::FindMantleTarget(FVector& OutLift, FVector& OutEnd) const
{
    const UWorld* World = GetWorld();
    const UCapsuleComponent* Capsule = GetCapsuleComponent();
    const UCharacterMovementComponent* Movement = GetCharacterMovement();
    if (!World || !Capsule || !Movement || bIsMantling || !Movement->IsMovingOnGround()) return false;

    const float Radius = Capsule->GetScaledCapsuleRadius();
    const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
    const FVector Center = GetActorLocation();
    const FVector Feet = Center - FVector(0, 0, HalfHeight);
    const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
    const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
    if (Forward.IsNearlyZero()) return false;

    const ECollisionChannel Channel = Capsule->GetCollisionObjectType();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PlaygroundMantle), false, this);
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());

    // First find a solid, near-vertical face at the player's lower body.
    FHitResult Face;
    const FVector FaceStart = Feet + FVector(0, 0, MinMantleHeight);
    if (!World->LineTraceSingleByChannel(Face, FaceStart,
        FaceStart + Forward * (Radius + MantleReach), Channel, Query, Responses)
        || Face.bStartPenetrating || !Face.GetComponent() || Cast<APawn>(Face.GetActor())
        || FMath::Abs(Face.ImpactNormal.Z) > 0.35f
        || FVector::DotProduct(Face.ImpactNormal, Forward) > -0.45f)
    {
        return false;
    }

    // Probe down just inside the face, far enough to land a full capsule.
    FVector Probe = Face.ImpactPoint + Forward * (Radius + 10.f);
    Probe.Z = Feet.Z + MaxMantleHeight + 5.f;
    FVector ProbeEnd = Probe;
    ProbeEnd.Z = Feet.Z + MinMantleHeight - 5.f;

    FHitResult Top;
    if (!World->LineTraceSingleByChannel(Top, Probe, ProbeEnd, Channel, Query, Responses)
        || Top.bStartPenetrating || Top.GetComponent() != Face.GetComponent()
        || !Movement->IsWalkable(Top))
    {
        return false;
    }
    const float Height = Top.ImpactPoint.Z - Feet.Z;
    if (Height < MinMantleHeight || Height > MaxMantleHeight) return false;

    // A ledge must support the landing footprint, not just the center point.
    const float SupportRadius = Radius * 0.85f;
    const FVector SupportOffsets[] = {
        Forward * SupportRadius, -Forward * SupportRadius,
        Right * SupportRadius, -Right * SupportRadius
    };
    for (const FVector& Offset : SupportOffsets)
    {
        FHitResult Support;
        const FVector Point = Top.ImpactPoint + Offset;
        if (!World->LineTraceSingleByChannel(Support, Point + FVector(0, 0, 8),
            Point - FVector(0, 0, 12), Channel, Query, Responses)
            || Support.GetComponent() != Top.GetComponent() || !Movement->IsWalkable(Support))
        {
            return false;
        }
    }

    OutEnd = Top.ImpactPoint + FVector(0, 0, HalfHeight + LandingClearance);
    OutLift = FVector(Center.X, Center.Y, OutEnd.Z);

    // Preflight both segments slightly inset to avoid contact-only hits on the
    // floor or face. Actual movement below sweeps the full character capsule.
    const FCollisionShape Clearance = FCollisionShape::MakeCapsule(Radius - 2.f, HalfHeight - 2.f);
    FHitResult ClearanceHit;
    if (World->OverlapBlockingTestByChannel(OutEnd, FQuat::Identity, Channel, Clearance, Query, Responses)
        || World->SweepSingleByChannel(ClearanceHit, Center, OutLift, FQuat::Identity, Channel, Clearance, Query, Responses)
        || World->SweepSingleByChannel(ClearanceHit, OutLift, OutEnd, FQuat::Identity, Channel, Clearance, Query, Responses))
    {
        return false;
    }
    return true;
}

bool APlaygroundCharacter::TryStartMantle()
{
    if (IsDead() || !HasAuthority()) return false;
    FVector Lift, End;
    if (!FindMantleTarget(Lift, End)) return false;

    MantleStart = GetActorLocation();
    MantleLift = Lift;
    MantleEnd = End;
    MantleElapsed = 0.f;
    bIsMantling = true;
    StopJumping();
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    ForceNetUpdate();
    return true;
}

bool APlaygroundCharacter::MoveAlongMantle(const FVector& Target)
{
    FHitResult Hit;
    if (Target.Equals(GetActorLocation(), 0.1f)) return true;
    SetActorLocation(Target, true, &Hit, ETeleportType::None);
    return !Hit.bBlockingHit && GetActorLocation().Equals(Target, 1.f);
}

void APlaygroundCharacter::UpdateMantle(float DeltaSeconds)
{
    const float Previous = MantleElapsed;
    MantleElapsed += DeltaSeconds;

    // Even if a long frame crosses the segment boundary, reach the lift point
    // before moving forward; never sweep diagonally through the obstacle.
    if (Previous < LiftDuration)
    {
        const float Alpha = FMath::Clamp(MantleElapsed / LiftDuration, 0.f, 1.f);
        if (!MoveAlongMantle(FMath::Lerp(MantleStart, MantleLift, FMath::SmoothStep(0.f, 1.f, Alpha))))
        {
            FinishMantle();
            return;
        }
    }
    if (MantleElapsed >= LiftDuration)
    {
        const float Alpha = FMath::Clamp((MantleElapsed - LiftDuration) / CrossDuration, 0.f, 1.f);
        if (!MoveAlongMantle(FMath::Lerp(MantleLift, MantleEnd, FMath::SmoothStep(0.f, 1.f, Alpha))) || Alpha >= 1.f)
        {
            FinishMantle();
        }
    }
}

void APlaygroundCharacter::FinishMantle()
{
    bIsMantling = false;
    GetCharacterMovement()->StopMovementImmediately();
    // Falling rechecks the floor naturally after either success or interruption.
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    ForceNetUpdate();
}
