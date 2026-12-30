using UnrealBuildTool;

public class SkyRiftEditorTarget : TargetRules
{
    public SkyRiftEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
#if UE_5_9_OR_LATER
        DefaultBuildSettings = BuildSettingsVersion.V8;
#else
        DefaultBuildSettings = BuildSettingsVersion.V7;
#endif
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.AddRange(new[] { "SkyRift", "SkyRiftEditor" });
    }
}
