#include "PlaygroundGameMode.h"

#include "PlaygroundCharacter.h"
#include "PlaygroundEnemy.h"
#include "PlaygroundGameInstance.h"
#include "PlaygroundHUD.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

APlaygroundGameMode::APlaygroundGameMode()
{
    DefaultPawnClass = APlaygroundCharacter::StaticClass();
    HUDClass = APlaygroundHUD::StaticClass();

    GameStateClass = APlaygroundGameState::StaticClass();
}

void APlaygroundGameMode::StartPlay()
{
    Super::StartPlay();
    const FVector Starts[] = {{1200, -1150, 0}, {1200, 1200, 0}, {-100, 1250, 0}};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Starts); ++Index)
    {
        auto* Enemy = GetWorld()->SpawnActor<APlaygroundEnemy>(Starts[Index], FRotator(0, 180, 0));
        if (ensure(Enemy)) Enemy->SetChaseSlot(Index);
    }
}

APlaygroundGameState::APlaygroundGameState()
{
    // The hard reference ensures Unreal's built-in placeholder cube is cooked.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    CubeMesh = Cube.Object;
}

void APlaygroundGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    for (int32 Index = 0; Index < 2; ++Index)
    {
        const FVector Location(Index == 0 ? -1000 : -400, 0, 110);
        const FRotator Rotation(0, Index == 0 ? 0 : 180, 0);
        ArenaStarts.Add(GetWorld()->SpawnActor<APlayerStart>(Location, Rotation));
    }
}

void APlaygroundGameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    const auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (Game && Game->IsSteamPlay() && ErrorMessage.IsEmpty())
    {
        if (!Game->CanAdmit(Address, UniqueId)) ErrorMessage = TEXT("Steam friends only.");
        else if (GetNumPlayers() >= 2) ErrorMessage = TEXT("The playground is full.");
    }
}

AActor* APlaygroundGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    // Prefer the start farthest from the existing player, even if they moved.
    APlayerStart* Best = nullptr;
    double BestDistance = -1;
    for (APlayerStart* Start : ArenaStarts)
    {
        if (!IsValid(Start)) continue;
        double Distance = TNumericLimits<double>::Max();
        for (TActorIterator<APawn> It(GetWorld()); It; ++It)
        {
            Distance = FMath::Min(Distance, FVector::DistSquared(Start->GetActorLocation(), It->GetActorLocation()));
        }
        if (Distance > BestDistance)
        {
            Best = Start;
            BestDistance = Distance;
        }
    }
    return Best ? Best : Super::ChoosePlayerStart_Implementation(Player);
}

void APlaygroundGameState::AddBlock(const FVector& Position, const FVector& Scale)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    // Stable names let both peers resolve the same movement base.
    Params.Name = FName(*FString::Printf(TEXT("ArenaBlock_%d"), BlockIndex++));
    AStaticMeshActor* Block = GetWorld()->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator, Params);
    if (!Block) return;

    Block->SetNetAddressable();
    UStaticMeshComponent* Mesh = Block->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Block->SetActorScale3D(Scale);

    // Expand the footprint by the chaser radius. Ignore the floor and overhead roof.
    const FVector Half = Scale * 50;
    if (HasAuthority() && Position.Z + Half.Z > 0 && Position.Z - Half.Z < 190)
    {
        const FVector Pad(Half.X + 36, Half.Y + 36, 1);
        const FVector Center(Position.X, Position.Y, 0);
        Obstacles.Emplace(Center - Pad, Center + Pad);
    }
}

void APlaygroundGameState::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    if (!ensure(CubeMesh)) return;

    // Unreal units are centimeters; built-in cube is 100 cm on each side.
    // The initial play area is 32 m square, entirely enclosed by walls.
    AddBlock(FVector(0, 0, -25), FVector(32, 32, 0.5));
    AddBlock(FVector(0, 1575, 150), FVector(32, 0.5, 3));
    AddBlock(FVector(0, -1575, 150), FVector(32, 0.5, 3));
    AddBlock(FVector(1575, 0, 150), FVector(0.5, 32, 3));
    AddBlock(FVector(-1575, 0, 150), FVector(0.5, 32, 3));

    // Jumpable steps, a long barrier, and taller line-of-sight obstacles.
    AddBlock(FVector(350, -350, 22.5), FVector(2, 2, 0.45));
    AddBlock(FVector(575, -350, 45), FVector(2, 2, 0.9));
    AddBlock(FVector(800, -350, 67.5), FVector(2, 2, 1.35));
    AddBlock(FVector(100, 550, 100), FVector(7, 1, 2));
    AddBlock(FVector(800, 750, 150), FVector(2.5, 2.5, 3));
    AddBlock(FVector(-600, 650, 125), FVector(3, 2, 2.5));

    // Dedicated mantle tests: 175 cm reachable; 120 cm under a low roof is blocked.
    AddBlock(FVector(-300, -550, 87.5), FVector(2.5, 2, 1.75));
    AddBlock(FVector(-500, -1050, 60), FVector(2, 2, 1.2));
    AddBlock(FVector(-500, -1050, 270), FVector(2.6, 2.6, 0.4));
    if (HasAuthority()) BuildChaseRoutes();

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // Movable lighting works without a lighting bake.
    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(
        FVector(0, 0, 1000), FRotator(-50, -35, 0), Params);
    if (Sun)
    {
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sun->GetLightComponent()->SetIntensity(4.f);
        if (UDirectionalLightComponent* SunComponent = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
        {
            SunComponent->SetForwardShadingPriority(1);
        }
    }

    ADirectionalLight* Fill = GetWorld()->SpawnActor<ADirectionalLight>(
        FVector(0, 0, 1000), FRotator(-35, 145, 0), Params);
    if (Fill)
    {
        Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fill->GetLightComponent()->SetIntensity(1.f);
        Fill->GetLightComponent()->SetCastShadows(false);
    }
}
