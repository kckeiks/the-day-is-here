#include "PlaygroundHUD.h"
#include "PlaygroundCharacter.h"
#include "PlaygroundGameInstance.h"

#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Components/InputComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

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
    if (Self && Self->IsDead())
    {
        DrawRect(FLinearColor(.08f, .005f, .01f, .84f), 0, 0, Canvas->ClipX, Canvas->ClipY);
        DrawText(TEXT("YOU DIED"), FLinearColor::White, X - 80, Y - 62, nullptr, 3);
        DrawText(TEXT("Press R to respawn"), FLinearColor::White, X - 80, Y, nullptr, 1.5f);
    }
    else
    {
        DrawLine(X - 6.f, Y, X + 6.f, Y, FLinearColor::White, 1.f);
        DrawLine(X, Y - 6.f, X, Y + 6.f, FLinearColor::White, 1.f);
        DrawText(TEXT("THE DAY IS HERE"), FLinearColor::White, 24.f, 24.f);
        DrawText(TEXT("WASD  Move   |   Mouse  Look   |   Shift  Run   |   Space  Jump / Mantle"),
            FLinearColor::White, 24.f, 48.f);
    }
    if (Local && Local->HasAuthority())
        DrawText(TEXT("F8  Reset encounter"), FLinearColor::White, 24, 96);

    if (Game && Game->IsSteamPlay())
    {
        DrawRect(FLinearColor(0, 0, 0, .7f), 14, Canvas->ClipY - 48, 530, 36);
        DrawText(TEXT("Esc  Menu    |    ") + Game->GetSteamStatus(), FLinearColor::White, 24, Canvas->ClipY - 37);
    }
    const AGameStateBase* State = GetWorld()->GetGameState();
    if (!State || !Local || !Local->PlayerState || GetNetMode() == NM_Standalone) return;

    const TCHAR* SessionRole = GetNetMode() == NM_ListenServer ? TEXT("Host") : TEXT("Guest");
    DrawText(FString::Printf(TEXT("%s  |  Player %d  |  Connected: %d"), SessionRole,
        Local->PlayerState->GetPlayerId(), State->PlayerArray.Num()), Self ? Self->GetPlayerColor() : FLinearColor::White, 24, 72);

    float Row = 120;
    for (const APlayerState* Other : State->PlayerArray)
    {
        const auto* Pawn = Other ? Cast<APlaygroundCharacter>(Other->GetPawn()) : nullptr;
        if (!Pawn || Pawn == Self) continue;
        if (Pawn->IsDead())
        {
            DrawText(FString::Printf(TEXT("Player %d died"), Other->GetPlayerId()), Pawn->GetPlayerColor(), 24, Row);
            Row += 22;
            continue;
        }
        if (!Local->LineOfSightTo(Pawn)) continue;
        FVector2D Screen;
        if (Local->ProjectWorldLocationToScreen(Pawn->GetActorLocation() + FVector(0, 0, 110), Screen, true))
        {
            const FString Label = FString::Printf(TEXT("Player %d"), Other->GetPlayerId());
            float Width, Height;
            GetTextSize(Label, Width, Height);
            DrawRect(FLinearColor(0, 0, 0, .7f), Screen.X - Width / 2 - 5, Screen.Y - 2, Width + 10, Height + 4);
            DrawText(Label, Pawn->GetPlayerColor(), Screen.X - Width / 2, Screen.Y);
        }
    }
}

void APlaygroundHUD::BeginPlay()
{
    Super::BeginPlay();
    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (!Game || !Game->IsSteamPlay()) return;
    auto* PC = GetOwningPlayerController();
    EnableInput(PC);
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ThisClass::ToggleMenu).bExecuteWhenPaused = true;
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
    PC->bShowMouseCursor = PC->bEnableClickEvents = bMenu;
    PC->SetIgnoreLookInput(bMenu);
    PC->SetIgnoreMoveInput(bMenu);
    if (bMenu)
    {
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        PC->FlushPressedKeys();
        bPausedHere = GetNetMode() == NM_Standalone && GetGameInstance<UPlaygroundGameInstance>()->IsIdle() && PC->SetPause(true);
    }
    else
    {
        bStarted = true;
        MenuBackground = nullptr;
        if (bPausedHere) PC->SetPause(false);
        bPausedHere = false;
        PC->SetInputMode(FInputModeGameOnly());
    }
    UE_LOG(LogTemp, Display, TEXT("Playground menu open=%d paused=%d mode=%d"), bMenu, GetWorld()->IsPaused(), int32(GetNetMode()));
}

void APlaygroundHUD::ToggleMenu()
{
    if (bMenu && Page != EPage::Home) Page = EPage::Home;
    else SetMenu(!bMenu);
}

void APlaygroundHUD::NotifyHitBoxClick(FName Key)
{
    if (!bMenu) return;
    auto* Game = GetGameInstance<UPlaygroundGameInstance>();
    if (Key == "Resume") SetMenu(false);
    else if (Key == "Host") Game->HostSteam();
    else if (Key == "Invite") Game->ShowSteamFriends();
    else if (Key == "Leave")
    {
        const bool bHost = Game->IsHosting();
        Game->LeaveSteam();
        if (bHost) SetMenu(false);
    }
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
    else if (Key == "Quit") UKismetSystemLibrary::QuitGame(this, GetOwningPlayerController(), EQuitPreference::Quit, false);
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
        if (Page == EPage::Home && bTitleScreen) Width = 312;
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
        Button("Quit", TEXT("Quit"), 529);
    }
    else if (Page == EPage::Friends)
    {
        const auto& Hosts = Game->GetHosts();
        Text(TEXT("FRIENDS HOSTING"), 0, 238, 12, White, true);
        for (int32 i = FirstHost; i < FMath::Min(FirstHost + 4, Hosts.Num()); ++i)
        {
            const auto& Lobby = Hosts[i].Session;
            const int32 Slots = Lobby.SessionSettings.NumPublicConnections;
            const float Row = 268 + (i - FirstHost)*55;
            Text(Lobby.OwningUserName.Left(16), 0, Row+11, 14, White, true);
            Text(FString::Printf(TEXT("%d / %d"), Slots - Lobby.NumOpenPublicConnections, Slots), 215, Row+12, 13, White);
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
