#include "PlaygroundSave.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFileManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#else
#include <cstdio>
#endif

bool FPlaygroundSave::Encode(FString& Json) const
{
    return FJsonObjectConverter::UStructToJsonObjectString(*this, Json);
}

bool FPlaygroundSave::Decode(const FString& Json, FGuid Expected, const FString& Profile)
{
    return DecodeResult(Json, Expected, Profile) == EWorldLoadResult::Loaded;
}

EWorldLoadResult FPlaygroundSave::DecodeResult(const FString& Json, FGuid Expected, const FString& Profile)
{
    TSharedPtr<FJsonObject> Object;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Object) || !Object)
        return EWorldLoadResult::Corrupt;
    double SchemaNumber = 0;
    if (!Object->TryGetNumberField(TEXT("schema"), SchemaNumber))
        return EWorldLoadResult::Corrupt;
    if (SchemaNumber != CurrentSchema) return EWorldLoadResult::Incompatible;

    FPlaygroundSave Data;
    if (!FJsonObjectConverter::JsonObjectToUStruct(Object.ToSharedRef(), &Data, 0, 0, true)
        || !Expected.IsValid() || Data.Id != Expected || Data.Name.TrimStartAndEnd().IsEmpty()
        || Data.OwnerId.IsEmpty() || Data.Zombies.Num() != 3) return EWorldLoadResult::Corrupt;
    if (Data.Map != TEXT("/Engine/Maps/Entry")) return EWorldLoadResult::Incompatible;
    if (Profile.IsEmpty() || Data.OwnerId != Profile) return EWorldLoadResult::WrongProfile;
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
    if (!ValidSurvivor(Data.Owner)) return EWorldLoadResult::Corrupt;
    for (int32 Idx = 0; Idx < 3; ++Idx)
    {
        const auto* Position = Data.Zombies.Find(Idx);
        if (!Position || Position->ContainsNaN() || FMath::Abs(Position->X) > 1550
            || FMath::Abs(Position->Y) > 1550 || Position->Z != 0) return EWorldLoadResult::Corrupt;
    }
    for (const auto& Guest : Data.Guests)
        if (Guest.Key.IsEmpty() || !ValidSurvivor(Guest.Value)) return EWorldLoadResult::Corrupt;
    *this = MoveTemp(Data);
    return EWorldLoadResult::Loaded;
}

static FString WorldRoot()
{
    return FPaths::ProjectSavedDir() / TEXT("Worlds");
}

static FString WorldDirectory()
{
    return WorldRoot() / FString::Printf(TEXT("v%d"), FPlaygroundSave::CurrentSchema);
}

static TArray<FString> LegacyWorldDirectories()
{
    TArray<FString> Versions;
    const FString Root = WorldRoot();
    IFileManager::Get().FindFiles(Versions, *(Root / TEXT("v*")), false, true);
    const FString Current = FPaths::GetCleanFilename(WorldDirectory());
    Versions.RemoveAll([&Current](const FString& Name)
    {
        return !Name.RightChop(1).IsNumeric() || Name.Equals(Current, ESearchCase::IgnoreCase);
    });
    for (FString& Version : Versions) Version = Root / Version;
    Versions.Add(Root); // Schema 1 stored its files directly under Worlds.
    return Versions;
}

FString FPlaygroundSave::FilePath(FGuid Id)
{
    return WorldDirectory() / (Id.ToString() + TEXT(".json"));
}

bool FPlaygroundSave::Write() const
{
    FString Json;
    FPlaygroundSave Validated;
    if (!Encode(Json) || !Validated.Decode(Json, Id, OwnerId)) return false;

    IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
    const FString Directory = WorldDirectory();
    if (!Files.CreateDirectoryTree(*Directory)) return false;
    const FString Path = FilePath(Id);
    const FString Temp = Path + TEXT(".") + FGuid::NewGuid().ToString() + TEXT(".tmp");
    const FTCHARToUTF8 Bytes(*Json);
    TUniquePtr<IFileHandle> File(Files.OpenWrite(*Temp));
    const bool bFlushed = File && File->Write(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length())
        && File->Flush(true);
    File.Reset();

    if (bFlushed)
    {
        const FString Source = Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
        const FString Destination = Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
        // Both paths share a directory. A failed rename leaves the destination in place.
#if PLATFORM_WINDOWS
        if (::MoveFileExW(*Source, *Destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
#else
        if (std::rename(TCHAR_TO_UTF8(*Source), TCHAR_TO_UTF8(*Destination)) == 0) return true;
#endif
    }
    Files.DeleteFile(*Temp);
    return false;
}

EWorldLoadResult FPlaygroundSave::Read(FGuid Expected, const FString& Profile)
{
    const FString Path = FilePath(Expected);
    const FString File = FPaths::GetCleanFilename(Path);
    FString Json;
    if (FFileHelper::LoadFileToString(Json, *Path, FFileHelper::EHashOptions::None, FILEREAD_Silent)) return DecodeResult(Json, Expected, Profile);

    IFileManager& Files = IFileManager::Get();
    if (Files.FileExists(*Path)) return EWorldLoadResult::Unreadable;
    for (const FString& Directory : LegacyWorldDirectories())
        if (Files.FileExists(*(Directory / File))) return EWorldLoadResult::Incompatible;
    return EWorldLoadResult::Missing;
}

TArray<FGuid> FPlaygroundSave::List()
{
    IFileManager& Files = IFileManager::Get();
    const FString Current = WorldDirectory();
    TArray<FString> Directories = LegacyWorldDirectories();
    Directories.Add(Current);
    TMap<FGuid, FDateTime> Timestamps;
    for (const FString& Directory : Directories)
    {
        TArray<FString> Names;
        Files.FindFiles(Names, *(Directory / TEXT("*.json")), true, false);
        for (const FString& Name : Names)
        {
            FGuid Id;
            if (!FGuid::ParseExact(FPaths::GetBaseFilename(Name), EGuidFormats::Digits, Id)) continue;
            const FDateTime Time = Files.GetTimeStamp(*(Directory / Name));
            FDateTime& Latest = Timestamps.FindOrAdd(Id, Time);
            Latest = Directory == Current ? Time : FMath::Max(Latest, Time);
        }
    }
    TArray<FGuid> Ids;
    Timestamps.GenerateKeyArray(Ids);
    Ids.Sort([&Timestamps](FGuid A, FGuid B) { return Timestamps[A] > Timestamps[B]; });
    return Ids;
}
