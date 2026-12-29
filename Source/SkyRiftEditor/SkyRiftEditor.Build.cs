using UnrealBuildTool;

// Editor-only automation used by Tools/*.py. Nothing here ships with the game.
public class SkyRiftEditor : ModuleRules
{
    public SkyRiftEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        CppStandard = CppStandardVersion.Cpp20;
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "UnrealEd", "EditorSubsystem", "Slate", "SlateCore",
            "AssetRegistry", "AssetTools",
            "MetaHumanCharacter", "MetaHumanCharacterEditor", "MetaHumanCoreTechLib", "MetaHumanCoreTech",
            "MetaHumanSDKEditor", "ScriptableToolsFramework", "InteractiveToolsFramework",
            "RigLogicModule", "RigLogicLib", "HTTP", "ImageCore", "PythonScriptPlugin"
        });
    }
}
