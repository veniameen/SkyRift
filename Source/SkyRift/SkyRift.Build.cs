using UnrealBuildTool;

public class SkyRift : ModuleRules
{
    public SkyRift(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        CppStandard = CppStandardVersion.Cpp20;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "RHI", "RenderCore", "SlateCore", "Slate",
            "ProceduralMeshComponent", "Niagara", "AnimGraphRuntime", "HairStrandsCore", "Renderer", "AnimationCore", "Json", "AssetRegistry", "AudioMixer", "NonRealtimeAudioRenderer", "AudioMixerCore", "SignalProcessing", "ImageWrapper"
        });
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new[] {
                "UnrealEd", "MeshDescription", "StaticMeshDescription"
            });
        }
        RuntimeDependencies.Add("$(ProjectDir)/Art/NativeUI/*", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Art/Portrait/*.mips", StagedFileType.UFS);
        // Store the verified combat binding inside the Windows game containers.
        if (Target.Platform == UnrealTargetPlatform.Win64 && !Target.bBuildEditor)
        {
            foreach (string part in new[] { "StudyBody.srh", "StudyFit.bin", "StudySkin.bin" })
            {
                RuntimeDependencies.Add("$(ProjectDir)/Art/Portrait/" + part, StagedFileType.UFS);
            }
        }
        if (System.IO.File.Exists(System.IO.Path.Combine(ModuleDirectory, "../../Art/Anim/faces.json")))
        {
            RuntimeDependencies.Add("$(ProjectDir)/Art/Anim/faces.json", StagedFileType.UFS);
        }
    }
}
