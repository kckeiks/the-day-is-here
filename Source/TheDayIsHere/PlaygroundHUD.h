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
    enum class EPage { Home, Friends, Settings, Worlds, Name, SaveFailed };
    enum class EExitAction { Quit, StopHosting };
    EExitAction PendingExit = EExitAction::Quit;
    bool bQuitApproved = false;
    bool bSaveFromTitle = false;
    bool HandleWindowClose();
    bool SaveBeforeExit(EExitAction Action);
    void FinishExit(EExitAction Action);
    void RequestLeaveSession();
    EPage Page = EPage::Home;
    void RefreshWorlds(class UPlaygroundGameInstance* Game);
    void TypeName(FKey Key);
    FString WorldName;
    FString WorldStatus;
    TArray<FGuid> Slots;
    TArray<FString> Labels;
    int32 FirstSlot = 0;
    bool bMenu = false;
    bool bCursorActive = false;
    void UpdateCursor();
    void DrawDeathScreen();
    void DrawSurvivorStatus(const class APlaygroundCharacter& Survivor, bool bDead);
    void DrawTeammates(const APlayerController& Local, bool bShowWorldLabels);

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
