using UnrealBuildTool;

public class SkyRiftTarget : TargetRules
{
    public SkyRiftTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("SkyRift");
    }
}
