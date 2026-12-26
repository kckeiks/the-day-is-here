#include "PlaygroundHUD.h"
#include "PlaygroundCharacter.h"
#include "PlaygroundGameMode.h"
#include "PlaygroundGameInstance.h"

#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Components/InputComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

namespace
{
    FString SurvivorName(const APlayerState& Player)
    {
        const FString Name = Player.GetPlayerName();
        return Name.IsEmpty() ? FString::Printf(TEXT("Player %d"), Player.GetPlayerId()) : Name;
    }

    const TCHAR* WorldLoadError(EWorldLoadResult Result)
    {
        switch (Result)
        {
        case EWorldLoadResult::Missing: return TEXT("Save file is missing");
        case EWorldLoadResult::Unreadable: return TEXT("Save file cannot be read");
        case EWorldLoadResult::Corrupt: return TEXT("Save file is damaged");
        case EWorldLoadResult::Incompatible: return TEXT("Incompatible save version");
        case EWorldLoadResult::WrongProfile: return TEXT("Save belongs to another profile");
        default: return TEXT("World cannot be loaded here");
        }
    }

    const TCHAR* SupplyName(EStarterSupply Supply)
    {
        switch (Supply)
        {
        case EStarterSupply::Knife: return TEXT("Knife");
        case EStarterSupply::Food: return TEXT("Food");
        case EStarterSupply::Drink: return TEXT("Drink");
        default: return TEXT("Empty");
        }
    }
}

void APlaygroundHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;

    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (bMenu && Game)
    {
        DrawMenu(Game);
        return;
    }
    const float X = Canvas->ClipX * 0.5f;
    const float Y = Canvas->ClipY * 0.5f;
    APlayerController* Local = GetOwningPlayerController();
    const auto* Self = Local ? Cast<APlaygroundCharacter>(Local->GetPawn()) : nullptr;
    const bool bDead = Self && Self->IsDead();
    if (bDead) DrawDeathScreen();
    else
    {
        DrawLine(X - 6.f, Y, X + 6.f, Y, FLinearColor::White, 1.f);
        DrawLine(X, Y - 6.f, X, Y + 6.f, FLinearColor::White, 1.f);
        DrawText(TEXT("WASD  Move   |   Mouse  Look   |   Shift  Sprint   |   Space  Jump / Mantle"),
            FLinearColor::White, 24.f, 24.f);
        if (Local && Local->HasAuthority())
            DrawText(TEXT("F8  Reset encounter"), FLinearColor::White, 24, 48);
    }

    if (Self) DrawSurvivorStatus(*Self, bDead);
    if (Local) DrawTeammates(*Local, !bDead);
    if (bDead) return;

    if (Game && Game->IsSteamPlay())
    {
        DrawRect(FLinearColor(0, 0, 0, .7f), 14, Canvas->ClipY - 48, 530, 36);
        DrawText(TEXT("Esc  Menu    |    ") + Game->GetSteamStatus(), FLinearColor::White, 24, Canvas->ClipY - 37);
    }
}

void APlaygroundHUD::DrawSurvivorStatus(const APlaygroundCharacter& Survivor, bool bDead)
{
    const auto& Status = Survivor.GetSurvivorStatus();
    const auto* Player = Survivor.GetPlayerState();
    constexpr float Left = 24.f;
    constexpr float Width = 208.f;
    float Row = bDead ? 24.f : 80.f;
    DrawRect(FLinearColor(0, 0, 0, .76f), Left - 8, Row - 6, Width + 16, 226.f);
    DrawText(Player ? SurvivorName(*Player) : TEXT("Survivor"), Survivor.GetPlayerColor(), Left, Row);
    Row += 22;
    const auto Meter = [this, &Row](const TCHAR* Label, float Value, FLinearColor Color)
    {
        const FString Number = FString::SanitizeFloat(Value, 0);
        DrawText(FString::Printf(TEXT("%s  %s / 100"), Label, *Number), FLinearColor::White, Left, Row);
        DrawRect(FLinearColor(.12f, .14f, .16f), Left, Row + 17, Width, 5);
        if (Value > 0.f) DrawRect(Color, Left, Row + 17, Width * Value / 100.f, 5);
        Row += 29;
    };
    Meter(TEXT("Health"), Survivor.IsDead() ? 0.f : Status.Health, FLinearColor(.89f, .24f, .24f));
    Meter(TEXT("Stamina"), Status.Stamina, FLinearColor(.39f, .84f, .46f));
    Meter(TEXT("Hunger"), Status.Hunger, FLinearColor(.94f, .65f, .28f));
    Meter(TEXT("Thirst"), Status.Thirst, FLinearColor(.32f, .71f, 1.f));
    for (int32 Slot = 0; Slot < FSurvivorStatus::SlotCount; ++Slot)
    {
        const bool bSelected = Slot == Status.SelectedSlot;
        if (bSelected) DrawRect(FLinearColor(.2f, .27f, .34f), Left - 3, Row, Width + 6, 19);
        DrawText(FString::Printf(TEXT("%d   %s%s"), Slot + 1, SupplyName(Status.Slots[Slot]),
            bSelected ? TEXT("  (selected)") : TEXT("")), FLinearColor::White, Left, Row);
        Row += 20;
    }
    if (!bDead && Status.CanConsume())
        DrawText(Status.SelectedSupply() == EStarterSupply::Food ? TEXT("E   Eat food") : TEXT("E   Drink"),
            FLinearColor::White, Left, Row);
}

void APlaygroundHUD::DrawTeammates(const APlayerController& Local, bool bShowWorldLabels)
{
    const AGameStateBase* State = GetWorld()->GetGameState();
    if (!State || !Local.PlayerState || GetNetMode() == NM_Standalone) return;
    const TCHAR* SessionRole = GetNetMode() == NM_ListenServer ? TEXT("Host") : TEXT("Guest");
    const FString Session = FString::Printf(TEXT("%s  |  Player %d  |  Connected: %d"),
        SessionRole, Local.PlayerState->GetPlayerId(), State->PlayerArray.Num());
    const float Right = Canvas->ClipX - 24.f;
    float Width, Height;
    GetTextSize(Session, Width, Height);
    DrawRect(FLinearColor(0, 0, 0, .76f), Right - Width - 8, 22, Width + 16, Height + 4);
    DrawText(Session, FLinearColor::White, Right - Width, 24);
    float Row = 32.f + Height;
    for (const APlayerState* Other : State->PlayerArray)
    {
        if (!Other || Other == Local.PlayerState) continue;
        const auto* Pawn = Cast<APlaygroundCharacter>(Other->GetPawn());
        if (!Pawn) continue;
        const FString Name = SurvivorName(*Other);
        const FString Entry = FString::Printf(TEXT("%s  |  %s"), *Name, Pawn->IsDead() ? TEXT("Dead") : TEXT("Alive"));
        float EntryWidth, EntryHeight;
        GetTextSize(Entry, EntryWidth, EntryHeight);
        DrawRect(FLinearColor(0, 0, 0, .76f), Right - EntryWidth - 8, Row - 2, EntryWidth + 16, EntryHeight + 4);
        DrawText(Entry, Pawn->GetPlayerColor(), Right - EntryWidth, Row);
        Row += EntryHeight + 8;
        if (!bShowWorldLabels || Pawn->IsDead() || !Local.LineOfSightTo(Pawn)) continue;
        FVector2D Screen;
        if (Local.ProjectWorldLocationToScreen(Pawn->GetActorLocation() + FVector(0, 0, 110), Screen, true))
        {
            float LabelWidth, LabelHeight;
            GetTextSize(Name, LabelWidth, LabelHeight);
            DrawRect(FLinearColor(0, 0, 0, .7f), Screen.X - LabelWidth / 2 - 5, Screen.Y - 2, LabelWidth + 10, LabelHeight + 4);
            DrawText(Name, Pawn->GetPlayerColor(), Screen.X - LabelWidth / 2, Screen.Y);
        }
    }
}

void APlaygroundHUD::DrawDeathScreen()
{
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    if (W <= 0 || H <= 0) return;
    DrawRect(FLinearColor(.035f, .004f, .007f, 1), 0, 0, W, H);
    // In the 1672 x 941 artwork the painted button spans (641,510) to (1031,588).
    // Anchor the art and hit box together, preserving the title on extreme aspect ratios.
    const FVector2D Center(W / 2, H / 2);
    const float Scale = FMath::Min(FMath::Max(W / 1672.f, H / 784.f), FMath::Min(W / 700.f, H / 580.f));
    const FVector2D Size(390 * Scale, 78 * Scale);
    const FVector2D Pos = Center - Size / 2;
    if (DeathBackground)
    {
        DrawTexture(DeathBackground, Center.X - 836*Scale, Center.Y - 549*Scale,
            1672*Scale, 941*Scale, 0, 0, 1, 1, FLinearColor::White, BLEND_Opaque);
    }
    else
    {
        DrawRect(FLinearColor(.24f,.02f,.02f), Pos.X, Pos.Y, Size.X, Size.Y);
        auto Label = [&](const TCHAR* Text, float Offset)
        {
            FCanvasTextItem Item(Center + FVector2D(0, Offset*Scale), FText::FromString(Text),
                FSlateFontInfo(GEngine->GetMediumFont(), 26*Scale, TEXT("Bold")), FLinearColor::White);
            Item.bCentreX = Item.bCentreY = true;
            Canvas->DrawItem(Item);
        };
        Label(TEXT("YOU DIED"), -110);
        Label(TEXT("Respawn"), 0);
    }

    float MX, MY;
    if (GetOwningPlayerController()->GetMousePosition(MX, MY)
        && MX >= Pos.X && MX < Pos.X + Size.X && MY >= Pos.Y && MY < Pos.Y + Size.Y)
    {
        DrawRect(FLinearColor(1,.32f,.22f,.12f), Pos.X, Pos.Y, Size.X, Size.Y);
    }
    AddHitBox(Pos, Size, TEXT("Respawn"), true);
}

void APlaygroundHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateCursor();
}

void APlaygroundHUD::UpdateCursor()
{
    auto* PC = GetOwningPlayerController();
    if (!PC) return;
    const auto* Self = Cast<APlaygroundCharacter>(PC->GetPawn());
    const bool Show = bMenu || (Self && Self->IsDead());
    if (Show == bCursorActive) return;
    bCursorActive = Show;
    PC->bShowMouseCursor = PC->bEnableClickEvents = Show;
    PC->SetIgnoreLookInput(Show);
    PC->SetIgnoreMoveInput(Show);
    if (Show)
    {
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        PC->FlushPressedKeys();
    }
    else PC->SetInputMode(FInputModeGameOnly());
}

void APlaygroundHUD::BeginPlay()
{
    Super::BeginPlay();
    const FString ImagePath = FPaths::ProjectContentDir() / TEXT("UI/DeathScreen/DeathScreen.png");
    DeathBackground = FImageUtils::ImportFileAsTexture2D(ImagePath);
    if (!DeathBackground) UE_LOG(LogTemp, Warning, TEXT("Death artwork unavailable at %s"), *ImagePath);
#if UE_BUILD_DEVELOPMENT
    if (FApp::IsUnattended() && GetNetMode() == NM_Standalone
        && FParse::Param(FCommandLine::Get(), TEXT("TestDeathScreen")))
    {
        FTimerHandle Sample;
        GetWorldTimerManager().SetTimer(Sample, FTimerDelegate::CreateWeakLambda(this, [this, Step = 0]() mutable
        {
            auto* PC = GetOwningPlayerController();
            auto* Self = PC ? Cast<APlaygroundCharacter>(PC->GetPawn()) : nullptr;
            if (!Self || !DeathBackground || Step >= 3) return;
            if (Step == 0 && Self->IsDead() && GetHitBoxWithName(TEXT("Respawn")))
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectSavedDir() / TEXT("DeathScreen.png")), false, false);
                ++Step;
            }
            else if (Step == 1 && !FScreenshotRequest::IsScreenshotRequested())
            {
                int32 W, H;
                PC->GetViewportSize(W, H);
                if (PC->bShowMouseCursor && PC->bEnableClickEvents
                    && !UpdateAndDispatchHitBoxClickEvents(FVector2D(1, 1), IE_Pressed)
                    && UpdateAndDispatchHitBoxClickEvents(FVector2D(W/2, H/2), IE_Pressed)) ++Step;
            }
            else if (Step == 2 && !Self->IsDead() && !PC->bShowMouseCursor && !GetHitBoxWithName(TEXT("Respawn")))
            {
                UE_LOG(LogTemp, Display, TEXT("Death screen center click passed"));
                ++Step;
            }
        }), .25f, true);
    }
#endif
    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (!Game || Game->GetLocalProfile().IsEmpty()) return;
    if (!GIsEditor)
        if (auto* Viewport = Game->GetGameViewportClient())
            Viewport->OnWindowCloseRequested().BindUObject(this, &ThisClass::HandleWindowClose);
    auto* PC = GetOwningPlayerController();
    EnableInput(PC);
    if (Game->IsSteamPlay())
        InputComponent->BindKey(EKeys::F7, IE_Pressed, this, &ThisClass::RequestLeaveSession);
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ThisClass::ToggleMenu).bExecuteWhenPaused = true;
    auto& Typing = InputComponent->BindKey(EKeys::AnyKey, IE_Pressed, this, &ThisClass::TypeName);
    Typing.bExecuteWhenPaused = true;
    Typing.bConsumeInput = false;
    GConfig->GetInt(TEXT("Playground"), TEXT("FOV"), ViewAngle, GGameUserSettingsIni);
    ViewAngle = FMath::Clamp(ViewAngle, 70, 110);
    if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetFOV(ViewAngle);
    if (GetNetMode() == NM_Standalone && Game->IsIdle())
    {
        MenuBackground = FImageUtils::ImportFileAsTexture2D(
            FPaths::ProjectContentDir() / TEXT("UI/MainMenu/PortlandTitle.png"));
        SetMenu(true);
    }
    else bStarted = true;
}

void APlaygroundHUD::SetMenu(bool bOpen)
{
    APlayerController* PC = GetOwningPlayerController();
    if (!PC || bMenu == bOpen) return;
    bMenu = bOpen;
    Page = EPage::Home;
    UpdateCursor();
    if (bMenu)
    {
        bPausedHere = GetNetMode() == NM_Standalone && GetGameInstance<UPlaygroundGameInstance>()->IsIdle() && PC->SetPause(true);
    }
    else
    {
        bStarted = true;
        MenuBackground = nullptr;
        if (bPausedHere) PC->SetPause(false);
        bPausedHere = false;
    }
    UE_LOG(LogTemp, Display, TEXT("Playground menu open=%d paused=%d mode=%d"), bMenu, GetWorld()->IsPaused(), int32(GetNetMode()));
}

void APlaygroundHUD::TypeName(FKey Key)
{
    if (!bMenu || Page != EPage::Name) return;
    if (Key == EKeys::BackSpace) WorldName.LeftChopInline(1);
    else if (Key == EKeys::Enter) NotifyHitBoxClick("Create");
    else if (WorldName.Len() < 24)
    {
        const FString Letter = Key.GetDisplayName().ToString();
        if (Key == EKeys::SpaceBar) WorldName += TEXT(" ");
        else if (Letter.Len() == 1 && FChar::IsAlnum(Letter[0])) WorldName += Letter;
    }
}

void APlaygroundHUD::ToggleMenu()
{
    if (bMenu && Page != EPage::Home)
    {
        if (Page == EPage::SaveFailed) WorldStatus.Reset();
        Page = EPage::Home;
    }
    else SetMenu(!bMenu);
}

bool APlaygroundHUD::HandleWindowClose()
{
    if (bQuitApproved) return true;
    bQuitApproved = SaveBeforeExit(EExitAction::Quit);
    return bQuitApproved;
}

bool APlaygroundHUD::SaveBeforeExit(EExitAction Action)
{
    auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>();
    if (!Mode || Mode->CurrentWorld().OwnerId.IsEmpty()) return true;
    if (!bStarted && !bSaveFromTitle && GetNetMode() == NM_Standalone
        && !GetGameInstance<UPlaygroundGameInstance>()->IsHosting()) return true;
    if (Mode->SaveWorld()) return true;

    PendingExit = Action;
    SetMenu(true);
    Page = EPage::SaveFailed;
    WorldStatus = TEXT("Save failed. Check disk space and permissions, then retry.");
    UE_LOG(LogTemp, Warning, TEXT("Save on exit failed for world %s"), *Mode->CurrentWorld().Id.ToString());
    return false;
}

void APlaygroundHUD::FinishExit(EExitAction Action)
{
    if (Action == EExitAction::Quit)
    {
        bQuitApproved = true;
        UKismetSystemLibrary::QuitGame(this, GetOwningPlayerController(), EQuitPreference::Quit, false);
        return;
    }
    GetGameInstance<UPlaygroundGameInstance>()->LeaveSteam();
    WorldStatus.Reset();
    SetMenu(false);
}

void APlaygroundHUD::RequestLeaveSession()
{
    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (!Game->IsHosting()) Game->LeaveSteam();
    else if (SaveBeforeExit(EExitAction::StopHosting)) FinishExit(EExitAction::StopHosting);
}

void APlaygroundHUD::RefreshWorlds(UPlaygroundGameInstance* Game)
{
    FirstSlot = 0;
    Slots.Reset();
    Labels.Reset();
    if (Game->IsIdle() && GetNetMode() == NM_Standalone)
    {
        Slots = FPlaygroundSave::List();
        for (const auto& Id : Slots)
        {
            FPlaygroundSave Record;
            const EWorldLoadResult Result = Record.Read(Id, Game->GetLocalProfile());
            Labels.Add((Result == EWorldLoadResult::Loaded ? Record.Name.Left(24) : FString(WorldLoadError(Result)))
                + TEXT("  /  ") + Id.ToString().Left(6));
        }
    }
}

void APlaygroundHUD::NotifyHitBoxClick(FName Key)
{
    if (!bMenu)
    {
        if (Key == "Respawn")
            if (auto* Self = Cast<APlaygroundCharacter>(GetOwningPlayerController()->GetPawn()))
                Self->RequestRespawn();
        return;
    }
    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>();
    if (Page == EPage::SaveFailed)
    {
        if (Key == "RetryExit" && SaveBeforeExit(PendingExit)) FinishExit(PendingExit);
        else if (Key == "DiscardExit") FinishExit(PendingExit);
        else if (Key == "CancelExit") ToggleMenu();
        return;
    }
    if (Key == "Worlds" && Mode)
    {
        Page = EPage::Worlds;
        RefreshWorlds(Game);
    }
    else if (Key == "Save" && Mode)
    {
        if (Mode->SaveWorld())
        {
            bSaveFromTitle = true;
            WorldStatus = TEXT("Saved ") + Mode->CurrentWorld().Name;
            RefreshWorlds(Game);
        }
        else WorldStatus = TEXT("Save failed. Check disk space and permissions.");
    }
    else if (Key == "New")
    {
        Page = EPage::Name;
        WorldName.Reset();
    }
    else if (Key == "Create" && Mode && Page == EPage::Name)
    {
        if (Mode->NewWorld(WorldName))
        {
            bSaveFromTitle = true;
            WorldStatus = TEXT("Created ") + Mode->CurrentWorld().Name;
            Page = EPage::Worlds;
        }
    }
    else if (Key == "Older") FirstSlot += 3;
    else if (Key == "Newer") FirstSlot = FMath::Max(0, FirstSlot - 3);
    else if (Page == EPage::Worlds && Mode && Key.ToString().StartsWith(TEXT("Load_")))
    {
        const int32 Index = FCString::Atoi(*Key.ToString().RightChop(5));
        const EWorldLoadResult Result = Slots.IsValidIndex(Index)
            ? Mode->LoadWorld(Slots[Index]) : EWorldLoadResult::Missing;
        if (Result == EWorldLoadResult::Loaded)
        {
            bSaveFromTitle = true;
            WorldStatus = TEXT("Loaded ") + Mode->CurrentWorld().Name;
            Page = EPage::Home;
        }
        else
        {
            WorldStatus = FString(WorldLoadError(Result)) + TEXT(".");
            if (Result == EWorldLoadResult::Incompatible) WorldStatus += TEXT(" Create a new world to start fresh.");
        }
    }
    else if (Key == "Resume") SetMenu(false);
    else if (Key == "Host") Game->HostSteam();
    else if (Key == "Invite") Game->ShowSteamFriends();
    else if (Key == "Leave") RequestLeaveSession();
    else if (Key == "Friends" || Key == "Refresh")
    {
        Page = EPage::Friends;
        FirstHost = 0;
        Game->RefreshHosts();
    }
    else if (Key == "Rejoin") Game->RejoinHost();
    else if (Key == "Back") Page = EPage::Home;
    else if (Key == "Next") FirstHost += 4;
    else if (Key == "Prev") FirstHost = FMath::Max(FirstHost - 4, 0);
    else if (Key == "Settings") Page = EPage::Settings;
    else if (Key == "View")
    {
        ViewAngle = ViewAngle >= 110 ? 70 : ViewAngle + 10;
        GetOwningPlayerController()->PlayerCameraManager->SetFOV(ViewAngle);
        GConfig->SetInt(TEXT("Playground"), TEXT("FOV"), ViewAngle, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    else if (Key == "FPS")
    {
        auto* Options = UGameUserSettings::GetGameUserSettings();
        const float FPS = Options->GetFrameRateLimit();
        Options->SetFrameRateLimit(FPS == 0 ? 60 : FPS == 60 ? 120 : 0);
        Options->ApplyNonResolutionSettings();
        Options->SaveSettings();
    }
    else if (Key == "Quit" && SaveBeforeExit(EExitAction::Quit)) FinishExit(EExitAction::Quit);
    else if (Page == EPage::Friends && Key.ToString().StartsWith(TEXT("Join_")))
        Game->JoinHost(FCString::Atoi(*Key.ToString().RightChop(5)));
}

void APlaygroundHUD::DrawMenu(UPlaygroundGameInstance* Game)
{
    const float S = FMath::Min(Canvas->ClipX / 900.f, Canvas->ClipY / 720.f);
    const bool bTitleScreen = !bStarted && GetNetMode() == NM_Standalone && MenuBackground;
    const float X = Canvas->ClipX * .055f;
    const float Y = (Canvas->ClipY - 720 * S) / 2 - (bTitleScreen ? 58*S : 0);
    const FLinearColor White = FLinearColor::White;
    if (bTitleScreen) DrawMenuBackground();
    else DrawRect(FLinearColor(.003f,.008f,.012f,.78f), 0, 0, Canvas->ClipX, Canvas->ClipY);
    auto Text = [&](const FString& Value, float Left, float Top, float Size, FLinearColor Color, bool Bold = false)
    {
        FCanvasTextItem Item(FVector2D(X + Left*S, Y + Top*S), FText::FromString(Value),
            FSlateFontInfo(GEngine->GetMediumFont(), Size*S, Bold ? TEXT("Bold") : TEXT("Regular")), Color);
        Item.EnableShadow(FLinearColor(0, 0, 0, .75f), FVector2D(S, S));
        Canvas->DrawItem(Item);
    };
    float MX = -1, MY = -1;
    GetOwningPlayerController()->GetMousePosition(MX, MY);
    auto Button = [&](FName Name, const FString& Label, float Top, bool Active = true, bool Primary = false,
                      float Left = 0, float Width = 394)
    {
        if (Page == EPage::Home && bTitleScreen) Width = FMath::Min(Width, 312.f);
        const FVector2D Pos(X + Left*S, Y + Top*S), Size(Width*S, 48*S);
        const bool Hover = Active && MX >= Pos.X && MX < Pos.X+Size.X && MY >= Pos.Y && MY < Pos.Y+Size.Y;
        const float Opacity = Hover ? .88f : Primary ? .72f : .52f;
        DrawRect(FLinearColor(.008f, .011f, .012f, Opacity), Pos.X, Pos.Y, Size.X, Size.Y);
        if (Hover || Primary) DrawRect(White, Pos.X, Pos.Y, 3*S, Size.Y);
        Text(Label, Left+16, Top+11, 15, Active ? White : FLinearColor(1, 1, 1, .48f), true);
        if (Active) AddHitBox(Pos, Size, Name, true);
    };

    // The title is part of the supplied art. Only the pause view needs a heading.
    if (!bTitleScreen)
    {
        DrawRect(White, X, Y+54*S, S*31, S*4);
        Text(bPausedHere ? TEXT("SOLO   /   PAUSED") : TEXT("SESSION   /   LIVE"), 42, 46, 11, White, true);
        Text(TEXT("THE DAY"), -3, 71, 51, White, true);
        Text(TEXT("IS HERE"), -3, 137, 51, White, true);
    }
    const bool Online = Game->HasSteam() && !Game->IsSearching();
    if (Page == EPage::Home)
    {
        Button("Resume", bStarted || !Game->IsIdle() ? TEXT("Resume") : TEXT("Play Solo"), 249, true, true);
        if (Game->IsIdle())
        {
            Button("Host", TEXT("Host Game"), 305, Online);
            Button("Friends", TEXT("Join Friend"), 361, Online);
            Button("Rejoin", TEXT("Rejoin Last Session"), 417, Online && Game->HasLastHost());
        }
        else
        {
            if (Game->IsHosting()) Button("Invite", TEXT("Invite Steam Friend"), 305);
            Button("Leave", Game->IsHosting() ? TEXT("Stop Hosting and Play Solo") :
                Game->IsGuest() ? TEXT("Leave Game") : TEXT("Cancel Connection"), 361);
        }
        Button("Settings", TEXT("Settings"), 473);
        Button("Quit", TEXT("Quit"), 529, true, false, 0, 115);
        if (GetWorld()->GetAuthGameMode() && (Game->IsIdle() || Game->IsHosting()))
            Button("Worlds", TEXT("Worlds"), 529, true, false, 123, 189);
    }
    else if (Page == EPage::SaveFailed)
    {
        Text(TEXT("Leaving now will lose progress since your last save."), 0, 241, 13, White);
        Button("RetryExit", TEXT("Retry Save"), 278, true, true);
        Button("CancelExit", TEXT("Cancel Exit"), 334);
        Button("DiscardExit", PendingExit == EExitAction::Quit ? TEXT("Quit Without Saving")
            : TEXT("Stop Hosting Without Saving"), 390);
    }
    else if (Page == EPage::Name)
    {
        Text(TEXT("TYPE A WORLD NAME   /   LETTERS AND NUMBERS"), 0, 248, 12, White, true);
        Text(WorldName + TEXT("_"), 0, 292, 18, White);
        Button("Create", TEXT("Create World"), 350, !WorldName.TrimStartAndEnd().IsEmpty(), true);
        Button("Back", TEXT("Back"), 406);
    }
    else if (Page == EPage::Worlds)
    {
        auto* Mode = GetWorld()->GetAuthGameMode<APlaygroundGameMode>();
        if (Mode) Text(TEXT("CURRENT   /   ") + Mode->CurrentWorld().Name, 0, 228, 13, White, true);
        Button("Save", TEXT("Save World"), 254, true, true, 0, 190);
        if (Game->IsIdle() && GetNetMode() == NM_Standalone)
        {
            Button("New", TEXT("New World"), 254, true, false, 198, 196);
            Text(TEXT("LOAD WORLD   /   NEW OR LOAD DISCARDS UNSAVED PLAY"), 0, 318, 11, White);
            if (Slots.IsEmpty()) Text(TEXT("No saved worlds found."), 0, 355, 13, White);
            for (int32 I = FirstSlot; I < FMath::Min(FirstSlot + 3, Slots.Num()); ++I)
                Button(FName(*FString::Printf(TEXT("Load_%d"), I)), Labels[I], 345 + 54*(I-FirstSlot));
            Button("Newer", TEXT("Newer"), 510, FirstSlot > 0, false, 0, 115);
            Button("Older", TEXT("Older"), 510, FirstSlot+3 < Slots.Num(), false, 123, 115);
        }
        Button("Back", TEXT("Back"), 510, true, false, 246, 148);
    }
    else if (Page == EPage::Friends)
    {
        const auto& Hosts = Game->GetHosts();
        Text(TEXT("FRIENDS HOSTING"), 0, 238, 12, White, true);
        for (int32 i = FirstHost; i < FMath::Min(FirstHost + 4, Hosts.Num()); ++i)
        {
            const auto& Lobby = Hosts[i].Session;
            const int32 Capacity = Lobby.SessionSettings.NumPublicConnections;
            const float Row = 268 + (i - FirstHost)*55;
            Text(Lobby.OwningUserName.Left(16), 0, Row+11, 14, White, true);
            Text(FString::Printf(TEXT("%d / %d"), Capacity - Lobby.NumOpenPublicConnections, Capacity), 215, Row+12, 13, White);
            const bool Open = Lobby.NumOpenPublicConnections > 0;
            Button(FName(*FString::Printf(TEXT("Join_%d"), i)), Open ? TEXT("Join") : TEXT("Full"), Row, Open, true, 285, 109);
        }
        if (Hosts.IsEmpty()) Text(Game->IsSearching() ? TEXT("Checking Steam friends...") : TEXT("No compatible games found."), 0, 295, 15, White);
        Button("Refresh", TEXT("Refresh"), 495, !Game->IsSearching(), false, 0, 180);
        Button("Prev", TEXT("Prev"), 495, FirstHost > 0, false, 188, 99);
        Button("Next", TEXT("Next"), 495, Hosts.Num() > FirstHost+4, false, 295, 99);
        Button("Back", TEXT("Back"), 551);
    }
    else
    {
        Text(TEXT("SETTINGS    /    CLICK TO CHANGE"), 0, 245, 12, White, true);
        Button("View", FString::Printf(TEXT("Field of view     %d"), ViewAngle), 284);
        const int32 FPS = int32(UGameUserSettings::GetGameUserSettings()->GetFrameRateLimit());
        Button("FPS", FPS > 0 ? FString::Printf(TEXT("Frame limit       %d FPS"), FPS) : TEXT("Frame limit       Unlimited"), 340);
        Button("Back", TEXT("Back"), 422, true, true);
    }
    Text(WorldStatus, 0, 590, 12, White, true);
    Text(Game->GetSteamStatus(), 0, 620, 12, White);
    Text(Game->BuildLabel(), 0, 655, 11, White, true);
}

void APlaygroundHUD::DrawMenuBackground()
{
    const float W = Canvas->ClipX;
    const float H = Canvas->ClipY;
    if (!MenuBackground || W <= 0 || H <= 0)
    {
        DrawRect(FLinearColor(.008f, .011f, .012f), 0, 0, W, H);
        return;
    }

    // Keep the title at the top on ultrawide screens and preserve its full width on narrow ones.
    const float Aspect = float(MenuBackground->GetSizeX()) / MenuBackground->GetSizeY();
    const float U = FMath::Clamp(W / (H * Aspect), .64f, 1.f);
    const float V = FMath::Min(1.f, H * Aspect / W);
    const float ImageHeight = FMath::Min(H, W / (Aspect * U));
    if (ImageHeight < H) DrawRect(FLinearColor::Black, 0, ImageHeight, W, H-ImageHeight);
    DrawTexture(MenuBackground, 0, 0, W, ImageHeight, (1-U)*.82f, 0, U, V,
        FLinearColor::White, BLEND_Opaque);

    // Fade the contrast layer out before the center of the street.
    constexpr int32 Bands = 128;
    const float Step = FMath::Min(.38f*W, .055f*W + H*.65f) / Bands;
    for (int32 i = 0; i < Bands; ++i)
    {
        const float Alpha = .54f * (1.f - FMath::SmoothStep(.24f, 1.f, float(i) / Bands));
        DrawRect(FLinearColor(0, 0, 0, Alpha), i*Step, 0, Step, H);
    }
}
