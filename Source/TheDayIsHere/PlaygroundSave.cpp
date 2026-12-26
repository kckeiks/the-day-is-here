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
        || Data.Schema != 1 || Data.Map != TEXT("/Engine/Maps/Entry")
        || !Expected.IsValid() || Data.Id != Expected || Data.Name.TrimStartAndEnd().IsEmpty()
        || Profile.IsEmpty() || Data.OwnerId != Profile) return false;
    if (Data.Zombies.Num() != 3 || Data.Owner.View.ContainsNaN()) return false;
    for (int32 Idx = 0; Idx < 3; ++Idx)
    {
        const auto* Position = Data.Zombies.Find(Idx);
        if (!Position || Position->ContainsNaN() || FMath::Abs(Position->X) > 1550
            || FMath::Abs(Position->Y) > 1550 || Position->Z != 0) return false;
    }
    for (const auto& Guest : Data.Guests)
        if (Guest.Key.IsEmpty() || Guest.Value.View.ContainsNaN()) return false;
    *this = MoveTemp(Data);
    return true;
}

static FString WorldPath(FGuid Id)
{
    return FPaths::ProjectSavedDir() / TEXT("Worlds") / (Id.ToString() + TEXT(".json"));
}

bool FPlaygroundSave::Write() const
{
    FString Json;
    const FString Path = WorldPath(Id);
    const FString Temp = Path + TEXT(".tmp");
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
    IFileManager::Get().FindFiles(Files, *(FPaths::ProjectSavedDir() / TEXT("Worlds/*.json")), true, false);
    Files.Sort([](const FString& A, const FString& B) {
        const auto& Root = FPaths::ProjectSavedDir() / TEXT("Worlds");
        return IFileManager::Get().GetTimeStamp(*(Root / A)) > IFileManager::Get().GetTimeStamp(*(Root / B));
    });
    TArray<FGuid> Ids;
    FGuid Id;
    for (const auto& File : Files)
        if (FGuid::ParseExact(FPaths::GetBaseFilename(File), EGuidFormats::Digits, Id)) Ids.Add(Id);
    return Ids;
}
