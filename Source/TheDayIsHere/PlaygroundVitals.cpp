#include "PlaygroundHUD.h"
#include "PlaygroundCharacter.h"
#include "PlaygroundGameMode.h"
#include "SupplyDisplay.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

// This prototype requires the five-slot inventory declarations in the gameplay headers.
#if defined(WITH_FIVE_SLOT_INVENTORY) && WITH_FIVE_SLOT_INVENTORY
void APlaygroundHUD::DrawSurvival(const APlaygroundCharacter& Player)
{
    const auto& Stats = Player.GetSurvival();
    const float S = FMath::Min(Canvas->ClipX / 1050.f, Canvas->ClipY / 720.f);
    const float W = Canvas->ClipX / S, H = Canvas->ClipY / S;
    const FLinearColor Ink(.009f,.014f,.018f,.90f), White(.96f,.94f,.87f), Muted(.54f,.59f,.61f);
    auto Box = [&](float X, float Y, float Width, float Height, FLinearColor Color)
    {
        DrawRect(Color, X*S, Y*S, Width*S, Height*S);
    };
    auto Text = [&](FString Value, float X, float Y, float Size, FLinearColor Color, bool Center = false)
    {
        FCanvasTextItem Line(FVector2D(X*S,Y*S), FText::FromString(Value),
            FSlateFontInfo(GEngine->GetMediumFont(), FMath::RoundToInt(Size*S), TEXT("Bold")), Color);
        Line.bCentreX = Center;
        Canvas->DrawItem(Line);
    };
    if (Stats.HitCooldown > .85f)
    {
        const FLinearColor Red(.9f,.03f,.015f, (Stats.HitCooldown-.85f)*1.6f);
        Box(0,0,W,8,Red);
        Box(0,H-8,W,8,Red);
        Box(0,0,8,H,Red);
        Box(W-8,0,8,H,Red);
    }
    const float Top = H-169;
    Box(20,Top,262,149,Ink);
    Box(20,Top,4,32,Player.GetPlayerColor());
    Text(Stats.Name, 34,Top+6,13,White);
    auto Meter = [&](int32 Row, const TCHAR* Label, float Value, FColor Color)
    {
        const float Y = Top + 38 + 26*Row;
        Text(Label,34,Y,10,Muted);
        Box(116,Y+5,112,7,FLinearColor(.09f,.10f,.11f));
        Box(116,Y+5,1.12f*Value,7,FLinearColor::FromSRGBColor(Color));
        Text(FString::FromInt(FMath::CeilToInt(Value)),239,Y-2,12,White);
    };
    Meter(0,TEXT("HEALTH"),Stats.Health,{249,96,83});
    Meter(1,Stats.bExhausted ? TEXT("RESTING") : TEXT("STAMINA"),Stats.Stamina,{100,219,169});
    Meter(2,TEXT("FOOD"),Stats.Food,ASupplyDisplay::Tint(ESupply::Food));
    Meter(3,TEXT("WATER"),Stats.Water,ASupplyDisplay::Tint(ESupply::Water));

    const float Start = FMath::Max(303.f, W/2-272);
    for (int32 Slot = 1; Slot <= 5; ++Slot)
    {
        const ESupply Item = ESupply(Slot);
        const int32 Count = Stats.Count(Item);
        const bool Held = Item == Stats.Held;
        const float X = Start + (Slot-1)*110;
        const auto Tint = FLinearColor::FromSRGBColor(ASupplyDisplay::Tint(Item));
        Box(X,H-84,105,64,Ink);
        Box(X,H-84,105,Held ? 4 : 1,Held ? Tint : Muted);
        Text(FString::FromInt(Slot),X+10,H-75,12,Count ? Tint : Muted);
        Text(Count ? FString::Printf(TEXT("x%d"),Count) : TEXT("-"),X+73,H-75,12,Count ? White : Muted);
        Text(ASupplyDisplay::Label(Item),X+52,H-49,11,Count ? White : Muted,true);
    }
    FString Action = TEXT("1 - 5   Equip or stow");
    if (Stats.Held != ESupply::None)
    {
        Action += TEXT("     /     ");
        switch (Stats.Held)
        {
        case ESupply::Water: Action += TEXT("F   Drink   +40 water"); break;
        case ESupply::Food: Action += TEXT("F   Eat   +35 food"); break;
        case ESupply::Bandage: Action += TEXT("F   Bandage   +25 health"); break;
        default: Action += TEXT("Holding  ") + FString(ASupplyDisplay::Label(Stats.Held)); break;
        }
    }
    Box(Start,H-115,545,28,Ink);
    Text(Action,Start+272,H-110,11,White,true);
    if (const auto* State = GetWorld()->GetGameState<APlaygroundGameState>())
    {
        const int32 Spot = State->NearbySupply(Player);
        if (Spot == INDEX_NONE) return;
        const auto Item = ASupplyDisplay::Spots()[Spot].Item;
        Box(W/2-125,H/2+48,250,38,Ink);
        Box(W/2-125,H/2+48,4,38,FLinearColor::FromSRGBColor(ASupplyDisplay::Tint(Item)));
        Text(FString::Printf(TEXT("E    Pick up   /   %s"), ASupplyDisplay::Label(Item)), W/2,H/2+57,12,White,true);
    }
}
#endif
