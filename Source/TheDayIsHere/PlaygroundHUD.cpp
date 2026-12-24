#include "PlaygroundHUD.h"

#include "Engine/Canvas.h"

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
}
