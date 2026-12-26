using UnrealBuildTool;

public class TheDayIsHere : ModuleRules
{
    public TheDayIsHere(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        RuntimeDependencies.Add("$(ProjectDir)/Content/UI/MainMenu/PortlandTitle.png", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Content/UI/DeathScreen/DeathScreen.png", StagedFileType.NonUFS);
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "OnlineSubsystem", "OnlineBase", "SlateCore", "JsonUtilities", "Json" });
    }
}
