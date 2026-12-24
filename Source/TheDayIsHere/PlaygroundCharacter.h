#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PlaygroundCharacter.generated.h"

class UCameraComponent;

UCLASS()
class THEDAYISHERE_API APlaygroundCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    APlaygroundCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    // Height is measured from the player's feet, in centimeters.
    UPROPERTY(EditDefaultsOnly, Category="Movement|Mantle", meta=(ClampMin="50.0"))
    float MaxMantleHeight = 210.f;

    UPROPERTY(EditDefaultsOnly, Category="Movement|Mantle", meta=(ClampMin="10.0"))
    float MantleReach = 65.f;

    UPROPERTY(Replicated)
    bool bIsMantling = false;

    // The server owns the mantle path; clients never supply destination coordinates.
    FVector MantleStart = FVector::ZeroVector;
    FVector MantleLift = FVector::ZeroVector;
    FVector MantleEnd = FVector::ZeroVector;
    float MantleElapsed = 0.f;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StopSprint();
    void JumpOrMantle();
    bool FindMantleTarget(FVector& OutLift, FVector& OutEnd) const;
    bool TryStartMantle();
    bool MoveAlongMantle(const FVector& Target);
    void FinishMantle();
    void UpdateMantle(float DeltaSeconds);

    UFUNCTION(Server, Reliable)
    void ServerTryMantle();
};
