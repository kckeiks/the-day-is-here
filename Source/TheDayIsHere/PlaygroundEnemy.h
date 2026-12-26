#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlaygroundEnemy.generated.h"

class APlaygroundCharacter;

UCLASS()
class THEDAYISHERE_API APlaygroundEnemy : public AActor
{
    GENERATED_BODY()
public:
    APlaygroundEnemy();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void ResetEncounter();
    int32 GetEncounterId() const { return EncounterId; }
    void RestorePosition(FVector Position);
    void InitializeEncounter(int32 Index);
    bool HasContinuousContact(APlaygroundCharacter& Player) const;
    void RestoreContact(APlaygroundCharacter& Player);
    static constexpr double BodyRadius = 36;
    static constexpr double BodyHeight = 179;

private:
    friend class APlaygroundGameState;
    bool bDamageOnContact = true;
    TSet<TWeakObjectPtr<APlaygroundCharacter>> ContactingSurvivors;
    enum class EActivity { Chase, Investigate, Predict, Search, Roam };
    EActivity Activity = EActivity::Roam;
    FRandomStream Random;
    TWeakObjectPtr<APawn> WitnessedPawn;
    FVector Sighting = FVector::ZeroVector;
    FVector ObservedVelocity = FVector::ZeroVector;
    double SeenAt = 0;
    double SearchEnd = 0;
    int32 ChecksLeft = 0;
    TArray<FVector> Checked;
    FVector Destination = FVector::ZeroVector;
    TOptional<FVector> PreviousStop;
    bool HasDestination = false;
    float RoamSpeed = 0;
    double ResumeAt = 0;
    void StartRoaming();
    bool PickDestination(const class APlaygroundGameState& Arena);
    void FollowTrail(const class APlaygroundGameState& Arena, float DeltaSeconds);
    UPROPERTY()
    TObjectPtr<USceneComponent> Body;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Parts;

    UFUNCTION(NetMulticast, Reliable)
    void SnapToStart(FVector Location, FRotator Rotation);

    int32 EncounterId = INDEX_NONE;
    FTransform InitialTransform;
    FVector ApproachOffset = FVector::ZeroVector;
    float Stride = 0;
    FVector LastPosition = FVector::ZeroVector;
    bool OverlapsSurvivor(const APlaygroundCharacter& Player) const;
    void UpdateSurvivorContacts();
    void Chase(float DeltaSeconds);
};
