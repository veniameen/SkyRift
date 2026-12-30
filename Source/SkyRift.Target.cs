using UnrealBuildTool;

public class SkyRiftTarget : TargetRules
{
    public SkyRiftTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
#if UE_5_9_OR_LATER
        DefaultBuildSettings = BuildSettingsVersion.V8;
#else
        DefaultBuildSettings = BuildSettingsVersion.V7;
#endif
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("SkyRift");
    }
}
