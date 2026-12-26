#include "PlaygroundCharacter.h"
#include "PlaygroundGameMode.h"
#include "PlaygroundHUD.h"
#include "SupplyDisplay.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

// This prototype requires the five-slot inventory declarations in the gameplay headers.
#if defined(WITH_FIVE_SLOT_INVENTORY) && WITH_FIVE_SLOT_INVENTORY
void APlaygroundGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APlaygroundGameState, Collected);
}

void APlaygroundGameState::SetCollected(int32 Mask)
{
    if (!HasAuthority()) return;
    Collected = Mask;
    RefreshSupplies();
    ForceNetUpdate();
}

void APlaygroundGameState::RefreshSupplies()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    const auto Spots = ASupplyDisplay::Spots();
    Supplies.SetNum(Spots.Num());
    for (int32 I = 0; I < Spots.Num(); ++I)
    {
        if (!Supplies[I])
        {
            Supplies[I] = GetWorld()->SpawnActor<ASupplyDisplay>(Spots[I].Feet, FRotator::ZeroRotator);
            if (!Supplies[I]) continue;
            Supplies[I]->Build(Spots[I].Item);
        }
        Supplies[I]->SetActorHiddenInGame((Collected & (1 << I)) != 0);
    }
}

int32 APlaygroundGameState::NearbySupply(const APlaygroundCharacter& Player) const
{
    int32 Best = INDEX_NONE;
    double Distance = 185;
    const auto Spots = ASupplyDisplay::Spots();
    const FVector Eye = Player.GetActorLocation() + FVector(0,0,64);
    for (int32 I = 0; I < Spots.Num(); ++I)
    {
        if (Collected & (1 << I)) continue;
        const FVector Target = Spots[I].Feet + FVector(0,0,10);
        const double Range = FVector::Dist2D(Eye, Target);
        if (Range >= Distance || FMath::Abs(Eye.Z - Target.Z) > 190) continue;
        if (GetWorld()->LineTraceTestByChannel(Eye, Target, ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(SupplyReach), false, &Player))) continue;
        Distance = Range;
        Best = I;
    }
    return Best;
}

void APlaygroundCharacter::RestoreState(const FSurvival& Saved)
{
    if (!HasAuthority()) return;
    Survival = Saved;
    SurvivalTime = 0;
    if (Survival.Name.IsEmpty()) Survival.Name = FString::Printf(TEXT("SURVIVOR %d"), ColorIndex + 1);
    if (IsDead()) Survival.Health = 0;
    ForceNetUpdate();
}

void APlaygroundCharacter::ZombieHit()
{
    if (!HasAuthority() || IsDead() || Survival.HitCooldown > 0) return;
    Survival.Hit();
    if (Survival.Health <= 0) Die();
    ForceNetUpdate();
}

void APlaygroundCharacter::ServerRename_Implementation(const FString& NewName)
{
    const FString Trimmed = NewName.TrimStartAndEnd();
    if (Trimmed.IsEmpty() || Trimmed.Len() > 16) return;
    for (TCHAR Letter : Trimmed)
        if (!FChar::IsAlnum(Letter) && Letter != ' ') return;
    Survival.Name = Trimmed;
    ForceNetUpdate();
}

void APlaygroundCharacter::SupplyInput(FKey Key)
{
    const auto* PC = Cast<APlayerController>(Controller);
    const auto* HUD = PC ? Cast<APlaygroundHUD>(PC->GetHUD()) : nullptr;
    if (IsDead() || (HUD && HUD->IsMenuOpen())) return;
    if (Key == EKeys::E)
    {
        auto* State = GetWorld()->GetGameState<APlaygroundGameState>();
        if (State) ServerPickUp(State->NearbySupply(*this));
    }
    else if (Key == EKeys::F) ServerUse();
    else
    {
        const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
        for (int32 I = 0; I < UE_ARRAY_COUNT(Keys); ++I)
            if (Key == Keys[I]) ServerEquip(ESupply(I + 1));
    }
}

void APlaygroundCharacter::ServerPickUp_Implementation(int32 Spot)
{
    auto* State = GetWorld()->GetGameState<APlaygroundGameState>();
    if (!State || IsDead() || !ASupplyDisplay::Spots().IsValidIndex(Spot) || State->NearbySupply(*this) != Spot) return;
    if (!Survival.Collect(ASupplyDisplay::Spots()[Spot].Item)) return;
    State->SetCollected(State->GetCollected() | (1 << Spot));
    ForceNetUpdate();
}

void APlaygroundCharacter::ServerEquip_Implementation(ESupply Item)
{
    if (!IsDead() && Survival.Equip(Survival.Held == Item ? ESupply::None : Item)) ForceNetUpdate();
}

void APlaygroundCharacter::ServerUse_Implementation()
{
    if (!IsDead() && Survival.Use()) ForceNetUpdate();
}

void APlaygroundCharacter::UpdateEquipment()
{
    const ESupply Item = IsDead() ? ESupply::None : Survival.Held;
    const bool First = IsLocallyControlled();
    if (Item == Displayed && First == bFirstPersonItem) return;
    if (InHand) InHand->Destroy();
    InHand = nullptr;
    Displayed = Item;
    bFirstPersonItem = First;
    if (Item == ESupply::None) return;
    InHand = GetWorld()->SpawnActor<ASupplyDisplay>();
    if (!InHand) return;
    InHand->Build(Item);
    InHand->AttachToComponent(First ? static_cast<USceneComponent*>(FirstPersonCamera.Get()) : GetRootComponent(),
        FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    const bool Long = Item == ESupply::Bat || Item == ESupply::Plank;
    InHand->SetActorRelativeLocation(First ? FVector(47,23,-24) : FVector(16,30,-18));
    InHand->SetActorRelativeRotation(FRotator(First ? -23 : -55, 0, -6));
    InHand->SetActorScale3D(FVector(First ? (Long ? .65 : .87) : 1.0));
}

void APlaygroundCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(InHand)) InHand->Destroy();
    Super::EndPlay(Reason);
}
#endif
