#pragma once
#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ImageUtils.h"
#include "RiftCapturePipe.h"
#include "UnrealClient.h"
#include "../../../Tools/Playthrough.h"
#include <cstdio>
#if !UE_BUILD_SHIPPING
#include "AudioDeviceManager.h"
#include "HAL/IConsoleManager.h"
#include "AudioMixerDevice.h"
#include "AudioMixerPlatformNonRealtime.h"
#endif

// Development-only test pilot. Renders through the live player camera and
// samples the real game viewport after its Canvas is drawn.
struct FRiftReplay
{
#if !UE_BUILD_SHIPPING
    int32 Frame=-120;
    bool bMovie=false, bLoss=false, bListen=false, bMotion=false;
    double Anchor=0;
    FDelegateHandle Capture;
    rift::Playthrough Pilot;
    FString Out;
    FILE* Pipe=nullptr;
    FILE* Cues=nullptr;
    FILE* Media=nullptr;
    static constexpr int32 Rate=30;
    explicit FRiftReplay()
    {
        bMovie=FParse::Param(FCommandLine::Get(),TEXT("RiftMovie"));
        bMotion=FParse::Param(FCommandLine::Get(),TEXT("RiftMotion"));
        bLoss=FParse::Param(FCommandLine::Get(),TEXT("RiftLose"));
        bListen=FParse::Param(FCommandLine::Get(),TEXT("RiftListen"));
        if((bMovie||bListen)&&FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")))
        {
            // Only the recording tick may advance the non-realtime mixer.
            auto& CVars=IConsoleManager::Get();
            if(auto* AutoTick=CVars.FindConsoleVariable(TEXT("au.nrt.RenderEveryTick")))
                AutoTick->Set(0,ECVF_SetByConsole);
            if(auto* Unfocused=CVars.FindConsoleVariable(TEXT("au.DisableAppVolume")))
                Unfocused->Set(1,ECVF_SetByConsole);
        }
        Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RiftFrames"));
        Media=RiftCapture::OpenPipe(TEXT("RiftMediaPipe="));
        Cues=RiftCapture::OpenPipe(TEXT("RiftCuePipe="));
        if(!Media || !Cues) IFileManager::Get().MakeDirectory(*Out,true);
        if(!Cues) Cues=std::fopen(TCHAR_TO_UTF8(*(Out/TEXT("cues.csv"))),"wb");
        Capture=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FRiftReplay::Pixels);
        UE_LOG(LogTemp,Display,TEXT("RiftReplay output %s"),*Out);
    }
    void Close()
    {
        if(Capture.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(Capture);Capture.Reset();}
        if(Cues){std::fclose(Cues);Cues=nullptr;}
        if(Media){std::fclose(Media);Media=nullptr;}
#if PLATFORM_MAC
        if(Pipe){std::fclose(Pipe);Pipe=nullptr;}
#endif
    }
    ~FRiftReplay(){Close();}
    void Pixels(int32 Width,int32 Height,const TArray<FColor>& RGBA)
    {
        if(RGBA.Num()!=Width*Height||RGBA.IsEmpty()) return;
        const int32 At=Frame-1;
        if(Media)
        {
            RiftCapture::Send(Media,At+60,Width,Height,RGBA.GetData(),RGBA.Num()*sizeof(FColor));
            return;
        }
        if(Keyframe(At))
        {
            TArray64<uint8> Encoded;
            FImageUtils::PNGCompressImageArray(Width,Height,RGBA,Encoded);
            const FString File=Out/FString::Printf(TEXT("frame-%04d.png"),At+60);
            FFileHelper::SaveArrayToFile(Encoded,*File);
        }
#if PLATFORM_MAC
        if(bMovie)
        {
            if(!Pipe)
            {
                // Write only to our sandbox. The parent tool encodes the recording after shutdown.
                Pipe=std::fopen(TCHAR_TO_UTF8(*(Out/TEXT("Duel.bgra"))),"wb");
                FFileHelper::SaveStringToFile(FString::Printf(TEXT("%dx%d"),Width,Height),
                    *(Out/TEXT("Size.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
            if(Pipe) std::fwrite(RGBA.GetData(),sizeof(FColor),RGBA.Num(),Pipe);
        }
#endif
    }
    bool Keyframe(int32 At) const
    {
        // The hair audit owns the viewport readbacks, including any
        // requested stills. Do not write a second set of PNGs.
        if (bMotion && FParse::Param(FCommandLine::Get(),TEXT("RiftHairAudit"))) return false;
        if (bMotion)
        {
            // 30 Hz pilot indices, including the in-between frames omitted by the release reel.
            static constexpr int32 Samples[]={-60,-30,-1,0,1,42,48,54,60,66,114,124,134,136,137,138,139,
                140,141,144,145,146,147,148,153,158,161,167,173,179,184,199,202,204,207,215,259,268,283,
                294,296,298,300,303,305,307,309,312,315,318,326,332,339,395,398,399,400,401,409,416,423,
                426,427,428,429,434,442,451,458,470,479,494,505,530,552,608,625,647,663,677,715,720,724,
                727,730,731,732,733,734,735,736,737,739,743,746,747,752,758,764,768,771,780,810,918,976};
            for (int32 I:Samples) if (At==I) return true;
            return false;
        }
        static constexpr int32 Indices[]={-60,-30,3,36,82,106,135,156,182,214,249,281,312,354,387,395,400,409,416,434,479,506,552,602,663,720,733,739,743,747,752,758,764,771,780,790,813,830,840,850,860,870,880,895,902,910,925,940,976,1010};
        for(int32 I:Indices) if(At==I) return true;
        return false;
    }
    uint32 Input(const rift::Duel& D,float& DX,float& DY)
    {
        DX=DY=0;
        // Secondary movement take. No teleport, scripted camera, changes
        // to physics, poses or time dilation. Inputs use normal mappings.
        static const bool bStride=FParse::Param(FCommandLine::Get(),TEXT("RiftStride"));
        if(!bStride)return Pilot.action(D,Frame,Rate,bLoss,DX,DY);
        using namespace rift;
        const int32 F=Frame;
        if(F<0)return 0;
        if(F==0)return Go;
        if(F==2)return Hide;
        if(F<12)return 0;
        if(F<35)return Up;
        if(F<76)return Right|Sprint|((F>=46&&F<64)?Rise:0u);
        if(F<81)return 0;
        if(F<116)return Left|Sprint;
        if(F<131)return Up|Sprint;
        if(F==131)return Fly|Up;
        if(F<154)return Up|Rise;
        if(F<170)return Left;
        if(F==170)return Right|Step;
        if(F<188)return Right;
        if(F==188)return Fly|Lock;
        return 0;
    }
    // Review only. Run the exact same fixed-step pilot from the beginning,
    // leaving a preroll for animation, groom and TAA before the desired shot.
    void SeekMotion(rift::Duel& D)
    {
        int32 Start=Frame;
        if (!bMotion || bListen || bMovie || !FParse::Value(FCommandLine::Get(),TEXT("RiftMotionStart="),Start)) return;
        for (;Frame<FMath::Clamp(Start,-120,976);++Frame)
        {
            float DX,DY;
            const uint32 Keys=Input(D,DX,DY);
            D.look(DX,DY);
            D.step(1.f/Rate,Keys);
            D.prev=Keys;
        }
        UE_LOG(LogTemp,Display,TEXT("Rift motion rendering from pilot frame %d"),Frame);
    }
    void RenderMix(UWorld* World)
    {
        if(!bListen&&(!bMovie||!FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"))))return;
        auto* Device=FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(World);
        if(!Device)return;
        auto* Driver=Device->GetAudioMixerPlatform();
        if(!Driver)return;
        if(!Driver->IsNonRealtime()&&bListen)
        {
            if(Frame==-120) Anchor=FPlatformTime::Seconds();
            const auto Gap=Anchor+(Frame+120.)/Rate-FPlatformTime::Seconds();
            if(Gap>.001) FPlatformProcess::SleepNoStats(float(Gap));
        }
        if(Frame==-60) Device->StartRecording(nullptr,37.f);
        if(Driver->IsNonRealtime())
        {
            if(auto* AutoTick=IConsoleManager::Get().FindConsoleVariable(TEXT("au.nrt.RenderEveryTick")); AutoTick&&AutoTick->GetInt()==0)
                static_cast<Audio::FMixerPlatformNonRealtime*>(Driver)->RenderAudio(1./Rate);
        }
        if((Frame%90)==0)
            UE_LOG(LogTemp,Display,TEXT("Rift audio realtime=%d volume=%.3f app=%.3f mute=%d"),
                int(!Driver->IsNonRealtime()),Device->GetPrimaryVolume(),
                FApp::GetVolumeMultiplier(),int(Device->IsAudioDeviceMuted()));
        if(Frame==1020)
        {
            float Channels=0,Hz=0;
            const auto& Data=Device->StopRecording(nullptr,Channels,Hz);
            if(Media)
                RiftCapture::Send(Media,-1,int32(Channels),int32(Hz),Data.GetData(),Data.Num()*sizeof(float));
            else if(auto* Raw=std::fopen(TCHAR_TO_UTF8(*(Out/TEXT("UE-Mix.f32"))),"wb"))
            {
                std::fwrite(Data.GetData(),sizeof(float),Data.Num(),Raw);
                std::fclose(Raw);
                FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d %d %d"),int(Channels),int(Hz),Data.Num()),
                    *(Out/TEXT("UE-Mix.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
            UE_LOG(LogTemp,Display,TEXT("RiftReplay recorded %d samples %d channels at %d Hz"),Data.Num(),int(Channels),int(Hz));
        }
    }
    void FinishFrame(const rift::Duel& D)
    {
        if(Frame>=-60)
        {
            if(Cues) for(auto Cue:D.cues) std::fprintf(Cues,"%d,%d\n",Frame+60,int(Cue));
            if(!bListen&&(bMovie||Keyframe(Frame))) FScreenshotRequest::RequestScreenshot(false);
        }
        if(Frame%90==0)
            UE_LOG(LogTemp,Display,TEXT("RiftReplay f=%d t=%.2f hp=%d boss=%d state=%d moons=%d"),Frame,D.t,int(D.hp),int(D.seal),int(D.state),D.moons);
        if(++Frame>1020)
        {
            Close();
            FPlatformMisc::RequestExit(false,TEXT("RiftReplay complete"));
        }
    }
#endif
};
