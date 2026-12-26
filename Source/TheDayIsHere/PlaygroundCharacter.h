#pragma once

#include "CoreMinimal.h"
#include "PlaygroundSurvivor.h"
#include "GameFramework/Character.h"
#include "PlaygroundCharacter.generated.h"

class UAnimInstance;
class UCameraComponent;
class USkeletalMesh;

UCLASS(Config=Game)
class THEDAYISHERE_API APlaygroundCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    APlaygroundCharacter(const FObjectInitializer& ObjectInitializer);
    bool IsDead() const { return ActiveDeath != 0; }
    void TakeEnemyContactDamage();
    void Die();
    void RequestRespawn();
    void RestoreSurvivor(FVector Location, FRotator View, bool bDead, FSurvivorStatus SavedStatus = {});
    void ReturnToStart(const AActor& Start, bool bNewSurvivor = false);
    const FSurvivorStatus& GetSurvivorStatus() const { return SurvivorStatus; }
    bool CanSprint() const;
    void ObserveSprintInput(bool bHeld);

    UFUNCTION(Server, Reliable)
    void ServerRespawn(uint32 ObservedDeath);

    FLinearColor GetPlayerColor() const;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    UPROPERTY(ReplicatedUsing=ApplyLifeState)
    uint32 ActiveDeath = 0; // Zero while alive, otherwise the death shown to this player.

    uint32 DeathCount = 0;

    UPROPERTY(Replicated)
    FSurvivorStatus SurvivorStatus;

    UPROPERTY(Replicated)
    bool bSprintBlockedUntilRelease = false;

    UPROPERTY(ReplicatedUsing=ApplyKnifeVisibility)
    bool bKnifeEquipped = false;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> FirstPersonKnife;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> WorldKnife;

    UFUNCTION()
    void ApplyKnifeVisibility();
    void UpdateEquippedSupply();
    void SelectFirstSlot() { ServerSelectSlot(0); }
    void SelectSecondSlot() { ServerSelectSlot(1); }
    void SelectThirdSlot() { ServerSelectSlot(2); }
    void UseSupply() { ServerUseSupply(); }

    UFUNCTION(Server, Reliable)
    void ServerSelectSlot(int32 Slot);

    UFUNCTION(Server, Reliable)
    void ServerUseSupply();

    UFUNCTION()
    void ApplyLifeState();

    UFUNCTION(Client, Reliable)
    void ClientReturnToStart(FVector Location, FRotator View);

    void ResetEncounter();
    UPROPERTY(ReplicatedUsing=ApplyPlayerColor)
    uint8 ColorIndex = 0;

    UFUNCTION()
    void ApplyPlayerColor();

    UPROPERTY(Config)
    TSoftObjectPtr<USkeletalMesh> PlayerSkeletalMesh;

    UPROPERTY(Config)
    TSoftClassPtr<UAnimInstance> PlayerAnimationClass;

    UPROPERTY(Config)
    FRotator PlayerMeshRotation = FRotator(0.f, -90.f, 0.f);

    UPROPERTY(Config)
    FName PlayerKnifeSocket = TEXT("KnifeGrip");

    void InitializePlayerMesh();
    void UpdatePlayerBodyVisibility();
    void UpdatePlayerAnimation();

    UPROPERTY(Config)
    TSoftClassPtr<AActor> PlayerVisualClass;

    UPROPERTY()
    TObjectPtr<class UChildActorComponent> PlayerVisual;

    UPROPERTY()
    TObjectPtr<USkeletalMeshComponent> VisualBody;

    UPROPERTY()
    TArray<TObjectPtr<class UAnimSequence>> MovementLoops;

    int32 ActiveLoop = INDEX_NONE;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> LimbParts;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY()
    TObjectPtr<UCameraComponent> FollowCamera;

    void ToggleView();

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
