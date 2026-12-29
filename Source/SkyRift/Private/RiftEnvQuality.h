#pragma once
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace RiftEnvQuality
{
// Game-only tuning. Console/command-line overrides take precedence for paired
// captures. Keep every profile difference explicit, including the Retina cap.
inline void Apply()
{
    FString Name;
    FParse::Value(FCommandLine::Get(),TEXT("RiftQuality="),Name);
    const bool Cine=Name.Equals(TEXT("Cinematic"),ESearchCase::IgnoreCase);
    const auto Set=[Cine](const TCHAR* Key,int32 Balanced,int32 Cinema)
    {
        // Nanite and VSM changes invalidate scene proxies even for no-op writes.
        const int32 Value=Cine?Cinema:Balanced;
        if(IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Key); Var && Var->GetInt()!=Value)
            Var->Set(Value,ECVF_SetByCode);
    };
    int32 Height=Cine?1440:810;
#if !UE_BUILD_SHIPPING
    int32 Override=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("RiftRenderHeight="),Override))
        Height=FMath::Clamp(Override,648,1440);
#endif
    // JadeCourt has few dynamic proxies. Avoid scheduling a batch of
    // worker tasks just to collect them on the Balanced path.
    if (!Cine)
    {
        Set(TEXT("r.Visibility.TaskSchedule"),0,1);
        Set(TEXT("r.Visibility.DynamicMeshElements.NumMainViewTasks"),0,4);
    }
    // Give the first portrait a valid morph delta before the previous-frame
    // vertex buffer is read on a cold Cinematic launch.
    if(Cine && !GIsEditor) Set(TEXT("r.MorphTarget.ForceUpdate"),0,1);
    Set(TEXT("r.ScreenPercentage.MaxResolution"),Height,Height);
    Set(TEXT("r.AntiAliasingMethod"),4,4);
    Set(TEXT("r.TSR.History.ScreenPercentage"),100,150);
    Set(TEXT("r.TSR.History.UpdateQuality"),2,3);
    // Keep fine gold tracery and hair wisps between subpixel samples.
    Set(TEXT("r.TSR.RejectionAntiAliasingQuality"),2,2);
    // A hard 60 Hz software wait fought the display clock on ProMotion.
    // Leave editor pacing and explicit command-line overrides intact.
    if (!GIsEditor)
    {
        Set(TEXT("r.VSync"),0,0);
        Set(TEXT("t.MaxFPS"),90,60);
    }
    Set(TEXT("r.TSR.Resurrection"),0,1);
    Set(TEXT("r.TSR.ReprojectionField"),0,1);
    Set(TEXT("r.BloomQuality"),3,5);
    // Both effects are gated by camera state. Zero on a still view. The
    // cooked v9 config forcibly disabled them even on a scripted impact.
    Set(TEXT("r.SceneColorFringeQuality"),1,1);
    Set(TEXT("r.MotionBlurQuality"),3,3);
    Set(TEXT("r.OneFrameThreadLag"),1,1);
    Set(TEXT("r.MeshDrawCommands.UseCachedCommands"),1,1);
    Set(TEXT("r.MeshDrawCommands.DynamicInstancing"),1,1);
    Set(TEXT("r.AmbientOcclusionLevels"),1,-1);
    Set(TEXT("r.DynamicGlobalIlluminationMethod"),0,0);
    // The staged court predates screen-space reflections. Override its ini
    // at startup as well as setting the default for new cooks.
    int32 ReflectionMode=2; // EReflectionMethod::ScreenSpace
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
       FParse::Param(FCommandLine::Get(),TEXT("RiftNoSSR"))) ReflectionMode=0;
#endif
    Set(TEXT("r.ReflectionMethod"),ReflectionMode,ReflectionMode);
    Set(TEXT("r.SSR.Quality"),3,4);
    Set(TEXT("r.SSR.HalfResSceneColor"),0,0);
    Set(TEXT("r.ReflectionEnvironment"),1,1);
    Set(TEXT("r.Nanite"),0,1);
    Set(TEXT("r.Shadow.Virtual.Enable"),0,1);
    // Keep fine contact shadows around faces without covering the innermost
    // clipmaps with every section of both non-Nanite skeletal meshes.
    if(Cine) Set(TEXT("r.Shadow.Virtual.Clipmap.FirstLevel"),6,12);
    Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),4,6);
    Set(TEXT("r.VolumetricFog"),0,1);
    Set(TEXT("r.VolumetricCloud"),0,0);
    Set(TEXT("r.DepthOfFieldQuality"),1,3);
    Set(TEXT("r.DOF.Gather.ResolutionDivisor"),2,1);
    Set(TEXT("r.DOF.Recombine.Quality"),1,2);
    // Full-resolution surface lighting. Separable sub-surface diffusion
    // avoids a stochastic Burley search on the pixels filling the eye insert.
    Set(TEXT("r.SSS.HalfRes"),0,0);
    Set(TEXT("r.SSS.SampleSet"),0,2);
    Set(TEXT("r.SSS.Quality"),0,1);
    Set(TEXT("r.SSS.Checkerboard.NeighborSSSValidation"),1,1);
    if(!Cine)
    {
        Set(TEXT("r.HairStrands.SkyAO"),0,1);
        Set(TEXT("r.HairStrands.SkyLighting"),0,1);
        Set(TEXT("r.HairStrands.Voxelization"),0,1);
    }
    Set(TEXT("r.HairStrands.SkyLighting.SampleCount"),4,12);
    Set(TEXT("r.HairStrands.SkyAO.SampleCount"),4,8);
    Set(TEXT("r.HairStrands.Visibility.MSAA.SamplePerPixel"),4,8);
#if PLATFORM_MAC
    // The Metal path rasterizes one visibility sample on this engine.
    // A wide minimum strand footprint hides the underlying guide when
    // fibres cross. Leave the balanced profile at its stock setting.
    if(Cine)
        if(auto* Radius=IConsoleManager::Get().FindConsoleVariable(TEXT("r.HairStrands.RasterizationScale")))
            Radius->Set(.235f,ECVF_SetByCode);
#endif
    Set(TEXT("r.Shadow.MaxCSMResolution"),1024,2048);
    Set(TEXT("r.Shadow.CSM.MaxCascades"),2,4);
    UE_LOG(LogTemp,Display,TEXT("RiftEnv profile %s"),Cine?TEXT("Cinematic"):TEXT("Balanced"));
}
}
