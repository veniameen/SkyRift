#pragma once
#include "RiftReplay.h"

// A single optional development take from the game's own master submix.
// The test process owns the pipe. No camera, microphone or system mix.
struct FRiftLiveMix
{
#if PLATFORM_MAC && !UE_BUILD_SHIPPING
    FILE* Output=nullptr;
    bool Recording=false;
    double Deadline=0;
    FRiftLiveMix()
    {
        const FString Key=FPlatformMisc::GetEnvironmentVariable(TEXT("SKYRIFT_LIVE_MIX_FD"));
        if(!Key.IsNumeric())return;
        const int32 Descriptor=FCString::Atoi(*Key);
        struct stat Info{};
        if(Descriptor>2&&fstat(Descriptor,&Info)==0&&S_ISFIFO(Info.st_mode))
            Output=fdopen(Descriptor,"wb");
    }
    void Update(UWorld* World,const rift::Duel& D,bool Leaving=false)
    {
        if(!Output)return;
        if(!Recording && (Leaving||D.state!=rift::State::Fight))return;
        if(Recording&&!Leaving&&D.elapsed<.30f&&FPlatformTime::Seconds()<Deadline)return;
        auto* Mixer=FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(World);
        if(!Mixer)return;
        if(!Recording)
        {
            Mixer->StartRecording(nullptr,90.f);
            Recording=true;
            Deadline=FPlatformTime::Seconds()+90.;
            UE_LOG(LogTemp,Display,TEXT("Rift live audio started t=%.4f"),D.t);
            return;
        }
        float Channels=0,Hz=0;
        const auto& Data=Mixer->StopRecording(nullptr,Channels,Hz);
        const int32 Header[]={int32(Channels),int32(Hz),int32(Data.Num()*sizeof(float))};
        if(std::fwrite(Header,sizeof(Header),1,Output)!=1||
           std::fwrite(Data.GetData(),sizeof(float),Data.Num(),Output)!=size_t(Data.Num()))
            UE_LOG(LogTemp,Error,TEXT("Rift live audio pipe failed"));
        UE_LOG(LogTemp,Display,TEXT("Rift live audio ended frames=%d channels=%d rate=%d"),
            Data.Num()/FMath::Max(1,int32(Channels)),int32(Channels),int32(Hz));
        std::fclose(Output);
        Output=nullptr;
        Recording=false;
    }
    ~FRiftLiveMix(){if(Output)std::fclose(Output);}
#endif
};
