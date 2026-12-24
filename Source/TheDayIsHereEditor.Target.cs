using UnrealBuildTool;

public class TheDayIsHereEditorTarget : TargetRules
{
    public TheDayIsHereEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("TheDayIsHere");
    }
}
