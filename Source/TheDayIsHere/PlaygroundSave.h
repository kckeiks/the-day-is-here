#pragma once

#include "CoreMinimal.h"
#include "PlaygroundSurvivor.h"
#include "PlaygroundSave.generated.h"

enum class EWorldLoadResult
{
    Loaded,
    Missing,
    Unreadable,
    Corrupt,
    Incompatible,
    WrongProfile,
    Unavailable
};

USTRUCT()
struct FSurvivorSave
{
    GENERATED_BODY()
    UPROPERTY() FVector Location = FVector::ZeroVector;
    UPROPERTY() FRotator View = FRotator::ZeroRotator;
    UPROPERTY() bool bDead = false;
    UPROPERTY() FSurvivorStatus Status;
    UPROPERTY() TArray<int32> ContactingEnemies;
};

USTRUCT()
struct FPlaygroundSave
{
    GENERATED_BODY()
    static constexpr int32 CurrentSchema = 2;
    UPROPERTY() int32 Schema = CurrentSchema;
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
    EWorldLoadResult Read(FGuid Expected, const FString& Profile);
    static TArray<FGuid> List();
    static FString FilePath(FGuid Id);

private:
    EWorldLoadResult DecodeResult(const FString& Json, FGuid Expected, const FString& Profile);
};
