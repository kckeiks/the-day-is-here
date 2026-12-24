#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PlaygroundHUD.generated.h"

UCLASS()
class THEDAYISHERE_API APlaygroundHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
