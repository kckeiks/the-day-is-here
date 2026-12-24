#include "PlaygroundGameMode.h"

#include "PlaygroundCharacter.h"
#include "PlaygroundHUD.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "UObject/ConstructorHelpers.h"

APlaygroundGameMode::APlaygroundGameMode()
{
    DefaultPawnClass = APlaygroundCharacter::StaticClass();
    HUDClass = APlaygroundHUD::StaticClass();

    // The hard reference ensures Unreal's built-in placeholder cube is cooked.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    CubeMesh = Cube.Object;
}

void APlaygroundGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    CreateArena();
}

AActor* APlaygroundGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    return IsValid(ArenaStart) ? ArenaStart.Get() : Super::ChoosePlayerStart_Implementation(Player);
}

void APlaygroundGameMode::AddBlock(const FVector& Position, const FVector& Scale)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AStaticMeshActor* Block = GetWorld()->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator, Params);
    if (!Block) return;

    UStaticMeshComponent* Mesh = Block->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Block->SetActorScale3D(Scale);
}

void APlaygroundGameMode::CreateArena()
{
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

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ArenaStart = GetWorld()->SpawnActor<APlayerStart>(FVector(-1000, 0, 110), FRotator::ZeroRotator, Params);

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
