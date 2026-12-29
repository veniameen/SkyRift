#pragma once

#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "SkyStage.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "RiftCapturePipe.h"
#include "UnrealClient.h"
#include <cstdio>

namespace RiftEnvPerf
{
// One process per pilot. The only caller is ARiftWorld::Frame, immediately after
// the replay driver has requested its ordinary screenshots. Never time a readback.
struct FProbe
{
    int32 Start=-120, Count=-1, Limit=0, Held=0, Images=0;
    bool bPerf=false, bStill=false, bSweep=false;
    double Last=0;
    float Sim=0;
    int32 State=0, Shot=0;
    uint32 Emitters=0;
    FILE* Times=nullptr;
    FString Saved, Output, Costs;
    int32 CaseIndex=-1;
    FDelegateHandle EndHandle, ImageHandle;

    static constexpr const TCHAR* Keys[]={
        TEXT("r.AntiAliasingMethod"),TEXT("r.DynamicGlobalIlluminationMethod"),TEXT("r.ReflectionMethod"),
        TEXT("r.Nanite"),TEXT("r.Shadow.Virtual.Enable"),TEXT("r.VolumetricFog"),TEXT("r.VolumetricCloud")};
    struct FCase { const TCHAR* Name; int32 Values[UE_ARRAY_COUNT(Keys)]; };
    static constexpr FCase Cases[]={
        {TEXT("base"),     {4,0,0,1,0,0,0}},
        {TEXT("taa"),      {2,0,0,1,0,0,0}},
        {TEXT("naniteoff"),{4,0,0,0,0,0,0}},
        {TEXT("vsm"),      {4,0,0,1,1,0,0}},
        {TEXT("lumen"),    {4,1,0,1,0,0,0}},
        {TEXT("fog"),      {4,0,0,1,0,1,0}},
        {TEXT("cloud"),    {4,0,0,1,0,0,1}},
        {TEXT("repeat"),   {4,0,0,1,0,0,0}}};

    FProbe()
    {
        const TCHAR* Args=FCommandLine::Get();
        if (FParse::Param(Args,TEXT("RiftMotion")))
            FParse::Value(Args,TEXT("RiftMotionStart="),Start);
        Start=FMath::Clamp(Start,-120,976);
        Limit=1021-Start;
        FParse::Value(Args,TEXT("RiftEnvFrames="),Limit);
        Limit=FMath::Clamp(Limit,1,1021-Start);
        bPerf=FParse::Param(Args,TEXT("RiftEnvPerf"));
        bSweep=!bPerf && FParse::Param(Args,TEXT("RiftEnvSweep"));
        bStill=bSweep || (!bPerf && FParse::Param(Args,TEXT("RiftEnvStill")));
        Saved=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
        Output=Saved;
        if (bPerf)
        {
            Times=RiftCapture::OpenPipe(TEXT("RiftTimesPipe="));
            if (!Times) Times=std::fopen(TCHAR_TO_UTF8(*(Saved/TEXT("env.csv"))),"wb");
            if (Times) std::fprintf(Times,"pilot,sim_s,state,wall_ms,game_ms,render_ms,gpu_ms,shot,emitters\n");
            else UE_LOG(LogTemp,Error,TEXT("RiftEnv failed to open env.csv"));
        }
    }

    void Pixels(int32 W,int32 H,const TArray<FColor>& RGBA)
    {
        if (Images>=8 || RGBA.IsEmpty() || RGBA.Num()!=W*H) return;
        TArray64<uint8> Encoded;
        FImageUtils::PNGCompressImageArray(W,H,RGBA,Encoded);
        const FString Name=Output/FString::Printf(TEXT("RiftFrames/still-%02d.png"),Images);
        if (FFileHelper::SaveArrayToFile(Encoded,*Name)) ++Images;
    }

    void Finish()
    {
        FCoreDelegates::OnEndFrame.Remove(EndHandle);
        if (ImageHandle.IsValid()) UGameViewportClient::OnScreenshotCaptured().Remove(ImageHandle);
        if (Times) { std::fclose(Times); Times=nullptr; }
        UE_LOG(LogTemp,Display,TEXT("RiftEnv complete frames=%d stills=%d"),Count,
            bSweep ? FMath::Max(0,CaseIndex)*8+Images : Images);
        FPlatformMisc::RequestExit(false,TEXT("RiftEnv complete"));
    }

    static FString Snapshot()
    {
        FString Values;
        auto Read=[&Values](const TCHAR* Name)
        {
            auto* CVar=IConsoleManager::Get().FindConsoleVariable(Name);
            Values+=FString::Printf(TEXT(" %s=%s"),Name,CVar ? *CVar->GetString() : TEXT("missing"));
        };
        for (const TCHAR* Name : Keys) Read(Name);
        for (const TCHAR* Name : {TEXT("r.ScreenPercentage"),TEXT("r.ScreenPercentage.MaxResolution"),
            TEXT("r.TSR.History.ScreenPercentage"),TEXT("r.GenerateMeshDistanceFields"),
            TEXT("r.Nanite.ProjectEnabled"),TEXT("r.Lumen.DiffuseIndirect.Allow"),
            TEXT("r.SSR.Quality"),TEXT("r.SSR.HalfResSceneColor"),TEXT("r.ReflectionEnvironment"),
            TEXT("r.Visibility.TaskSchedule"),TEXT("r.Visibility.DynamicMeshElements.NumMainViewTasks"),
            TEXT("r.DepthOfFieldQuality"),TEXT("r.Tonemapper.Sharpen"),TEXT("r.VSync"),TEXT("t.MaxFPS"),
            TEXT("r.TSR.History.UpdateQuality"),TEXT("r.TSR.RejectionAntiAliasingQuality"),
            TEXT("r.SSS.HalfRes"),TEXT("r.HairStrands.Visibility.MSAA.SamplePerPixel"),TEXT("r.Shadow.MaxCSMResolution"),
            TEXT("r.BloomQuality"),TEXT("r.AmbientOcclusionLevels"),TEXT("r.Shadow.Virtual.Clipmap.FirstLevel")})
            Read(Name);
        return Values;
    }

    void SweepFrame()
    {
        // Change just the named feature from one fixed baseline. The final
        // baseline repeat exposes drift from history, streamed assets and FX.
        // Allow the first sky capture and any pending stream requests to settle.
        const int32 Warm=CaseIndex<=0 ? 120 : 25;
        constexpr int32 Samples=16;
        if (CaseIndex<0 || Images==8)
        {
            if (CaseIndex+1==int32(UE_ARRAY_COUNT(Cases))) { Finish(); return; }
            const FCase& Test=Cases[++CaseIndex];
            Output=FPaths::ConvertRelativePathToFull(Saved,FString(TEXT(".."))/Test.Name/TEXT("Saved"));
            IFileManager::Get().MakeDirectory(*(Output/TEXT("RiftFrames")),true);
            for (int32 I=0; I<int32(UE_ARRAY_COUNT(Keys)); ++I)
                if (auto* CVar=IConsoleManager::Get().FindConsoleVariable(Keys[I]))
                    if(CVar->GetInt()!=Test.Values[I]) CVar->Set(Test.Values[I],ECVF_SetByConsole);
            Costs=TEXT("sample,wall_ms,game_ms,render_ms,gpu_ms\n");
            Held=Images=0;
            return;
        }
        ++Held;
        if (Held<Warm) return;
        if (Held==Warm)
        {
            const FString Values=Snapshot();
            UE_LOG(LogTemp,Display,TEXT("RiftEnv sweep %s%s"),Cases[CaseIndex].Name,*Values);
            FFileHelper::SaveStringToFile(Values+TEXT("\n"),*(Output/TEXT("cvars.txt")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            Last=FPlatformTime::Seconds();
            return;
        }
        if (Held<=Warm+Samples)
        {
            const double Now=FPlatformTime::Seconds();
            Costs+=FString::Printf(TEXT("%d,%.5f,%.5f,%.5f,%.5f\n"),Held-Warm,(Now-Last)*1000.,
                FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
                FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
            Last=Now;
            if (Held<Warm+Samples) return;
            FFileHelper::SaveStringToFile(Costs,*(Output/TEXT("cost.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
        // Any missed callback breaks the consecutive-frame noise measurement.
        if (Images!=Held-Warm-Samples)
        {
            UE_LOG(LogTemp,Error,TEXT("RiftEnv sweep missed screenshot in %s"),Cases[CaseIndex].Name);
            Finish();
            return;
        }
        FScreenshotRequest::RequestScreenshot(false);
    }

    void EndFrame()
    {
        // Same raw counters as FStatUnitData, sampled at the engine frame boundary.
        // RT and GPU report latest completed work and may trail the labelled pilot tick.
        if (Times)
        {
            const double Now=FPlatformTime::Seconds();
            if (Last>0)
                std::fprintf(Times,"%d,%.5f,%d,%.5f,%.5f,%.5f,%.5f,%d,%u\n",Start+Count-1,Sim,State,
                    (Now-Last)*1000.,FPlatformTime::ToMilliseconds(GGameThreadTime),
                    FPlatformTime::ToMilliseconds(GRenderThreadTime),
                    FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),Shot,Emitters);
            Last=Now;
            if (Count%60==0) std::fflush(Times);
        }
        if (Count<Limit) return;
        if (bSweep && bStill) { SweepFrame(); return; }
        if (!bStill || Images==8 || Held>48) { Finish(); return; }
        if (++Held>=24) FScreenshotRequest::RequestScreenshot(false);
    }

    void Tick(const rift::Duel& D,const rift::Stage& Layout)
    {
        // SyncActors also runs once in BeginPlay before any pilot input.
        if (++Count==0) return;
        if (Count==1) EndHandle=FCoreDelegates::OnEndFrame.AddRaw(this,&FProbe::EndFrame);
        Sim=D.t;
        State=int32(D.state);
        // Correlate spikes with camera cuts and first use of Niagara systems.
        if (Times)
        {
            Shot=int32(Layout.cameraShot);
            Emitters=0;
            for (const auto& E : Layout.emitters) Emitters|=1u<<uint32(E.kind);
        }
        if (Count==FMath::Min(8,Limit))
            UE_LOG(LogTemp,Display,TEXT("RiftEnv CVars%s"),*Snapshot());
        if ((bPerf || bStill) && FScreenshotRequest::IsScreenshotRequested())
        {
            FScreenshotRequest::Reset();
            GAreScreenMessagesEnabled=GScreenMessagesRestoreState;
        }
        if (bStill && Count==Limit)
        {
            // Hold the pilot, pose inputs and camera. World shading, temporal
            // history, strands and any independent particles continue to tick.
            UWorld* World=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            APlayerController* PC=World ? World->GetFirstPlayerController() : nullptr;
            if (!PC) { bStill=false; return; }
            PC->SetActorTickEnabled(false);
            ImageHandle=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FProbe::Pixels);
            const auto& Eye=Layout.u.eye;
            UE_LOG(LogTemp,Display,TEXT("RiftEnv held pilot=%d time=%.4f camera=%.3f,%.3f,%.3f"),
                Start+Count-1,Sim,Eye.x,Eye.y,Eye.z);
        }
    }
};

inline void Sample(const rift::Duel& D,const rift::Stage& Layout)
{
    static const bool bActive=FParse::Param(FCommandLine::Get(),TEXT("RiftReplay"))
        && FParse::Param(FCommandLine::Get(),TEXT("RiftEnvProbe"));
    if (!bActive) return;
    static FProbe Probe;
    Probe.Tick(D,Layout);
}
}
#endif
