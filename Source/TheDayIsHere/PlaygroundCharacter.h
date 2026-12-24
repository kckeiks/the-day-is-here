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

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StopSprint();
};
