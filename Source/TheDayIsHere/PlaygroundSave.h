#pragma once

#include "CoreMinimal.h"
#include "PlaygroundSave.generated.h"

USTRUCT()
struct FSurvivorSave
{
    GENERATED_BODY()
    UPROPERTY() FVector Location = FVector::ZeroVector;
    UPROPERTY() FRotator View = FRotator::ZeroRotator;
    UPROPERTY() bool bDead = false;
};

USTRUCT()
struct FPlaygroundSave
{
    GENERATED_BODY()
    UPROPERTY() int32 Schema = 1;
    UPROPERTY() FString Map = TEXT("/Engine/Maps/Entry");
    UPROPERTY() FGuid Id = FGuid::NewGuid();
    UPROPERTY() FString Name = TEXT("Playground");
    UPROPERTY() FString OwnerId;
    UPROPERTY() FSurvivorSave Owner;
    UPROPERTY() TMap<FString, FSurvivorSave> Guests;
    UPROPERTY() TMap<int32, FVector> Zombies;

    bool Encode(FString& Json) const;
    bool Decode(const FString& Json, FGuid Expected, const FString& Profile);
    bool Write() const;
    bool Read(FGuid Expected, const FString& Profile);
    static TArray<FGuid> List();
};
