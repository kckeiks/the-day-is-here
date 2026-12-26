#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PlaygroundHUD.generated.h"

UCLASS()
class THEDAYISHERE_API APlaygroundHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
    virtual void NotifyHitBoxClick(FName BoxName) override;
    void SetMenu(bool bOpen);

    UFUNCTION(Exec)
    void ToggleMenu();

private:
    enum class EPage { Home, Friends, Settings };
    EPage Page = EPage::Home;
    bool bMenu = false;
    bool bCursorActive = false;
    void UpdateCursor();
    void DrawDeathScreen();

    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> DeathBackground;

    bool bStarted = false;
    bool bPausedHere = false;
    int32 FirstHost = 0;
    int32 ViewAngle = 90;
    void DrawMenu(class UPlaygroundGameInstance* Game);
    void DrawMenuBackground();

    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> MenuBackground;
};
