#include "PlaygroundSave.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"

bool FPlaygroundSave::Encode(FString& Json) const
{
    return FJsonObjectConverter::UStructToJsonObjectString(*this, Json);
}

bool FPlaygroundSave::Decode(const FString& Json, FGuid Expected, const FString& Profile)
{
    FPlaygroundSave Data;
    if (!FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Data, 0, 0, true)
        || Data.Schema != CurrentSchema || Data.Map != TEXT("/Engine/Maps/Entry")
        || !Expected.IsValid() || Data.Id != Expected || Data.Name.TrimStartAndEnd().IsEmpty()
        || Profile.IsEmpty() || Data.OwnerId != Profile) return false;
    if (Data.Zombies.Num() != 3) return false;
    const auto ValidSurvivor = [&Data](const FSurvivorSave& Survivor)
    {
        if (Survivor.View.ContainsNaN() || !Survivor.Status.IsValidForLifeState(Survivor.bDead)
            || Survivor.ContactingEnemies.Num() > Data.Zombies.Num()) return false;
        TSet<int32> Seen;
        for (int32 Id : Survivor.ContactingEnemies)
        {
            if (!Data.Zombies.Contains(Id) || Seen.Contains(Id)) return false;
            Seen.Add(Id);
        }
        return true;
    };
    if (!ValidSurvivor(Data.Owner)) return false;
    for (int32 Idx = 0; Idx < 3; ++Idx)
    {
        const auto* Position = Data.Zombies.Find(Idx);
        if (!Position || Position->ContainsNaN() || FMath::Abs(Position->X) > 1550
            || FMath::Abs(Position->Y) > 1550 || Position->Z != 0) return false;
    }
    for (const auto& Guest : Data.Guests)
        if (Guest.Key.IsEmpty() || !ValidSurvivor(Guest.Value)) return false;
    *this = MoveTemp(Data);
    return true;
}

static FString WorldDirectory()
{
    return FPaths::ProjectSavedDir() / TEXT("Worlds") / FString::Printf(TEXT("v%d"), FPlaygroundSave::CurrentSchema);
}

static FString WorldPath(FGuid Id)
{
    return WorldDirectory() / (Id.ToString() + TEXT(".json"));
}

bool FPlaygroundSave::Write() const
{
    FString Json;
    const FString Path = WorldPath(Id);
    const FString Temp = Path + TEXT(".tmp");
    IFileManager::Get().MakeDirectory(*WorldDirectory(), true);
    return !OwnerId.IsEmpty() && Encode(Json)
        && FFileHelper::SaveStringToFile(Json, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && IFileManager::Get().Move(*Path, *Temp);
}

bool FPlaygroundSave::Read(FGuid Expected, const FString& Profile)
{
    FString Json;
    return FFileHelper::LoadFileToString(Json, *WorldPath(Expected)) && Decode(Json, Expected, Profile);
}

TArray<FGuid> FPlaygroundSave::List()
{
    TArray<FString> Files;
    const FString Root = WorldDirectory();
    IFileManager::Get().FindFiles(Files, *(Root / TEXT("*.json")), true, false);
    Files.Sort([&Root](const FString& A, const FString& B) {
        return IFileManager::Get().GetTimeStamp(*(Root / A)) > IFileManager::Get().GetTimeStamp(*(Root / B));
    });
    TArray<FGuid> Ids;
    FGuid Id;
    for (const auto& File : Files)
        if (FGuid::ParseExact(FPaths::GetBaseFilename(File), EGuidFormats::Digits, Id)) Ids.Add(Id);
    return Ids;
}
