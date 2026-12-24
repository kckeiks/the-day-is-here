#include "PlaygroundHUD.h"
#include "PlaygroundCharacter.h"

#include "Engine/Canvas.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

void APlaygroundHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;

    const float X = Canvas->ClipX * 0.5f;
    const float Y = Canvas->ClipY * 0.5f;
    DrawLine(X - 6.f, Y, X + 6.f, Y, FLinearColor::White, 1.f);
    DrawLine(X, Y - 6.f, X, Y + 6.f, FLinearColor::White, 1.f);
    DrawText(TEXT("THE DAY IS HERE"), FLinearColor::White, 24.f, 24.f);
    DrawText(TEXT("WASD  Move   |   Mouse  Look   |   Shift  Run   |   Space  Jump / Mantle"),
        FLinearColor::White, 24.f, 48.f);

    const AGameStateBase* State = GetWorld()->GetGameState();
    APlayerController* Local = GetOwningPlayerController();
    if (!State || !Local || !Local->PlayerState || GetNetMode() == NM_Standalone) return;

    const TCHAR* SessionRole = GetNetMode() == NM_ListenServer ? TEXT("Host") : TEXT("Guest");
    const auto* Self = Cast<APlaygroundCharacter>(Local->GetPawn());
    DrawText(FString::Printf(TEXT("%s  |  Player %d  |  Connected: %d"), SessionRole,
        Local->PlayerState->GetPlayerId(), State->PlayerArray.Num()), Self ? Self->GetPlayerColor() : FLinearColor::White, 24, 72);

    for (const APlayerState* Other : State->PlayerArray)
    {
        const auto* Pawn = Other ? Cast<APlaygroundCharacter>(Other->GetPawn()) : nullptr;
        if (!Pawn || Pawn == Local->GetPawn() || !Local->LineOfSightTo(Pawn)) continue;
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
