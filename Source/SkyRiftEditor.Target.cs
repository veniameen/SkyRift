using UnrealBuildTool;

public class SkyRiftEditorTarget : TargetRules
{
    public SkyRiftEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.AddRange(new[] { "SkyRift", "SkyRiftEditor" });
    }
}
