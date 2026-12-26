#include "SupplyDisplay.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

TConstArrayView<FSupplySpot> ASupplyDisplay::Spots()
{
    // Bit indices are persistent. Append new spots instead of reordering.
    static const FSupplySpot Supplies[] = {
        {ESupply::Water, {-870,0,1}}, {ESupply::Food, {-860,-100,1}},
        {ESupply::Bandage, {-860,100,1}}, {ESupply::Bat, {-750,-45,1}},
        {ESupply::Plank, {-750,85,1}}, {ESupply::Water, {-530,0,1}},
        {ESupply::Food, {-530,130,1}}, {ESupply::Bandage, {-530,-130,1}},
        {ESupply::Bat, {-340,255,1}}, {ESupply::Plank, {-150,-210,1}},
        {ESupply::Water, {450,100,1}}, {ESupply::Food, {800,-350,136}},
        {ESupply::Bandage, {-1000,920,1}}, {ESupply::Water, {-1160,-800,1}},
        {ESupply::Bandage, {1020,1120,1}}, {ESupply::Food, {1060,-1000,1}}
    };
    static_assert(UE_ARRAY_COUNT(Supplies) <= 31);
    return Supplies;
}

const TCHAR* ASupplyDisplay::Label(ESupply Item)
{
    static const TCHAR* Names[] = {TEXT("Empty"), TEXT("Water"), TEXT("Canned food"),
        TEXT("Bandage"), TEXT("Baseball bat"), TEXT("Plank")};
    return Names[int32(Item)];
}

FColor ASupplyDisplay::Tint(ESupply Item)
{
    static const FColor Colors[] = {FColor::White, {87,198,255}, {244,173,65},
        {252,100,91}, {229,197,139}, {192,128,79}};
    return Colors[int32(Item)];
}

ASupplyDisplay::ASupplyDisplay()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Grip")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Unlit(
        TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial"));
    Block = Cube.Object;
    Paint = Unlit.Object;
}

void ASupplyDisplay::Build(ESupply Item)
{
    const FColor Color = Tint(Item), Dark(47,42,39), White(245,240,219);
    auto Part = [this](FVector At, FVector Size, FColor Shade)
    {
        auto* Mesh = NewObject<UStaticMeshComponent>(this);
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetStaticMesh(Block);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetRelativeLocation(At);
        Mesh->SetRelativeScale3D(Size / 100);
        Mesh->SetCastShadow(false);
        auto* Material = UMaterialInstanceDynamic::Create(Paint, this);
        Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Shade));
        Mesh->SetMaterial(0, Material);
        Mesh->RegisterComponent();
    };
    switch (Item)
    {
    case ESupply::Water:
        Part({0,0,12}, {10,10,24}, Color);
        Part({0,0,12}, {10.5,10.5,7}, White);
        Part({0,0,25}, {6,6,3}, Color);
        Part({0,0,28}, {7,7,3}, {20,85,167});
        break;
    case ESupply::Food:
        Part({0,0,9}, {15,15,18}, White);
        Part({0,0,9}, {15.5,15.5,14}, Color);
        Part({0,0,6}, {16,16,3}, {145,53,33});
        Part({0,0,18}, {7,3,1}, Dark);
        break;
    case ESupply::Bandage:
        Part({0,0,7}, {12,20,14}, White);
        Part({0,0,7}, {13,4,11}, Color);
        Part({0,0,7}, {13,11,4}, Color);
        Part({0,0,14}, {10,4,1}, Color);
        Part({0,0,14}, {4,11,1}, Color);
        break;
    case ESupply::Bat:
        Part({0,0,12}, {5,5,24}, Dark);
        Part({0,0,2}, {8,8,4}, Color);
        Part({0,0,32}, {6,6,20}, Color);
        Part({0,0,57}, {9,9,32}, Color);
        Part({0,0,65}, {9.3,9.3,4}, {158,57,34});
        break;
    case ESupply::Plank:
        Part({0,0,35}, {6,17,70}, Color);
        Part({0,4,39}, {6.3,1,48}, {150,88,48});
        Part({0,-4,24}, {6.3,1,35}, {142,87,54});
        Part({0,0,64}, {6.4,3,3}, Dark);
        break;
    default: break;
    }
}
