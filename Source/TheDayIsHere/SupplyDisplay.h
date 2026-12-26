#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Survival.h"
#include "SupplyDisplay.generated.h"

struct FSupplySpot
{
    ESupply Item;
    FVector Feet;
};

// Cosmetic only. The server replicates the collected mask and held slot.
UCLASS()
class ASupplyDisplay : public AActor
{
    GENERATED_BODY()
public:
    ASupplyDisplay();
    void Build(ESupply Item);
    static TConstArrayView<FSupplySpot> Spots();
    static const TCHAR* Label(ESupply Item);
    static FColor Tint(ESupply Item);

private:
    UPROPERTY() TObjectPtr<UStaticMesh> Block;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
};
