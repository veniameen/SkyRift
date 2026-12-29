#pragma once
#if !UE_BUILD_SHIPPING
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"
#include "RiftHairAudit.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Optional denser sampling of an existing development replay. No changes to
// the pilot, cue CSV, stock frame selection, audio, or release builds.
struct FRiftFxReview
{
    int32 Frame=-120,End=1020;
    bool bProfile=false,bHidden=false;
    TSet<int32> Frames;
    TUniquePtr<FRiftHairAudit> Hair;
    FDelegateHandle Capture;
    FRiftFxReview(const FString& Selection)
    {
        const TCHAR* Args=FCommandLine::Get();
        FParse::Value(Args,TEXT("RiftMotionStart="),Frame);
        FParse::Value(Args,TEXT("RiftFxEnd="),End);
        if (Frame==-120 && FParse::Param(Args,TEXT("RiftHairAudit")))
            Hair=MakeUnique<FRiftHairAudit>();
        Frame-=2; // BeginPlay synchronizes the actors once before the first tick.
        bProfile=FParse::Param(Args,TEXT("RiftFxGPU"));
        bHidden=FParse::Param(Args,TEXT("RiftFxHideLayers"));
        TArray<FString> Samples;
        Selection.ParseIntoArray(Samples,TEXT(","));
        for(const FString& S:Samples)Frames.Add(FCString::Atoi(*S));
    }
    void Pixels(int32 W,int32 H,const TArray<FColor>& PixelsIn)
    {
        if(PixelsIn.Num()!=W*H||PixelsIn.IsEmpty())return;
        if (Hair)
        {
            Hair->Record(Frame,End,W,H,PixelsIn);
            if (!Frames.Contains(Frame)) return;
        }
        TArray64<uint8> Encoded;
        FImageUtils::PNGCompressImageArray(W,H,PixelsIn,Encoded);
        FString Name=FString::Printf(TEXT("frame-%04d.png"),Frame+60);
        FFileHelper::SaveArrayToFile(Encoded,*(FPaths::ProjectSavedDir()/TEXT("RiftFrames")/Name));
    }
    void Clear()
    {
        if(Capture.IsValid()){UGameViewportClient::OnScreenshotCaptured().Remove(Capture);Capture.Reset();}
    }
    ~FRiftFxReview(){Clear();}
    void Sample(const rift::Stage& Stage)
    {
        Clear();
        ++Frame;
        if(bProfile)UE_LOG(LogTemp,Display,TEXT("RiftFxGPU f=%d ms=%.4f"),Frame,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        // Existing FRiftReplay owns all of its own screenshot requests.
        if (Hair && Frame>=-120)
        {
            Hair->Locate(Stage,Frame);
            Capture=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FRiftFxReview::Pixels);
            if (!FScreenshotRequest::IsScreenshotRequested()) FScreenshotRequest::RequestScreenshot(false);
        }
        else if(Frames.Contains(Frame)){
            if(!FScreenshotRequest::IsScreenshotRequested()){
                // The replay delegate already streams every requested readback to the parent.
                int32 MediaFD=-1;
                if(!FParse::Value(FCommandLine::Get(),TEXT("RiftMediaPipe="),MediaFD))
                    Capture=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FRiftFxReview::Pixels);
                FScreenshotRequest::RequestScreenshot(false);
            }
        }else if(FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::Reset();
        if(Frame==End&&End<1020)FPlatformMisc::RequestExit(false,TEXT("Rift FX sample finished"));
    }
};
#endif
