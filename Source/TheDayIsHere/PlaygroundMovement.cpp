#include "PlaygroundMovement.h"
#include "PlaygroundCharacter.h"

namespace
{
    // Keep Shift paired with its movement frame across packet loss and corrections.
    class FSprintMove final : public FSavedMove_Character
    {
    public:
        bool bSprint = false;

        virtual void SetMoveFor(ACharacter* Character, float Delta, FVector const& Accel,
            FNetworkPredictionData_Client_Character& Data) override
        {
            FSavedMove_Character::SetMoveFor(Character, Delta, Accel, Data);
            bSprint = CastChecked<UPlaygroundMovement>(Character->GetCharacterMovement())->bWantsSprint;
        }

        virtual uint8 GetCompressedFlags() const override
        {
            return FSavedMove_Character::GetCompressedFlags() | (bSprint ? FLAG_Custom_0 : 0);
        }

        virtual bool CanCombineWith(const FSavedMovePtr& Other, ACharacter* Character, float MaxDelta) const override
        {
            return bSprint == static_cast<const FSprintMove*>(Other.Get())->bSprint
                && FSavedMove_Character::CanCombineWith(Other, Character, MaxDelta);
        }

        virtual void PrepMoveFor(ACharacter* Character) override
        {
            FSavedMove_Character::PrepMoveFor(Character);
            CastChecked<UPlaygroundMovement>(Character->GetCharacterMovement())->bWantsSprint = bSprint;
        }
    };

    class FSprintPrediction final : public FNetworkPredictionData_Client_Character
    {
    public:
        using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;
        virtual FSavedMovePtr AllocateNewMove() override { return MakeShared<FSprintMove>(); }
    };
}

bool UPlaygroundMovement::IsSprintActive() const
{
    const auto* Survivor = Cast<APlaygroundCharacter>(CharacterOwner);
    return bWantsSprint && Survivor && Survivor->CanSprint()
        && (IsMovingOnGround() || IsFalling()) && !IsCrouching();
}

float UPlaygroundMovement::GetMaxSpeed() const
{
    return IsSprintActive() ? SprintSpeed : Super::GetMaxSpeed();
}

void UPlaygroundMovement::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    const bool bHeld = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
    if (auto* Survivor = Cast<APlaygroundCharacter>(CharacterOwner)) Survivor->ObserveSprintInput(bHeld);
}

FNetworkPredictionData_Client* UPlaygroundMovement::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
    {
        const_cast<UPlaygroundMovement*>(this)->ClientPredictionData = new FSprintPrediction(*this);
    }
    return ClientPredictionData;
}

bool UPlaygroundMovement::ClientUpdatePositionAfterServerUpdate()
{
    // Replaying older moves must not overwrite the live Shift key state.
    TGuardValue<bool> RestoreInput(bWantsSprint, bWantsSprint);
    return Super::ClientUpdatePositionAfterServerUpdate();
}
