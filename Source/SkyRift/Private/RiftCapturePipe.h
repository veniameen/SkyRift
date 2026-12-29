#pragma once

#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <cstdio>
#if PLATFORM_MAC
#include <sys/stat.h>
#include <unistd.h>
#endif

// Optional parent-owned pipes for the sandboxed Mac app. The child never
// opens a path for these captures. Preserve the existing file-based workflow.
namespace RiftCapture
{
inline FILE* OpenPipe(const TCHAR* Option)
{
#if PLATFORM_MAC
    int32 FD=-1;
    if (FParse::Value(FCommandLine::Get(),Option,FD))
    {
        struct stat Info{};
        if (FD>2 && fstat(FD,&Info)==0 && S_ISFIFO(Info.st_mode))
        {
            if (FILE* Stream=fdopen(FD,"wb")) return Stream;
        }
        UE_LOG(LogTemp,Error,TEXT("Invalid SkyRift capture pipe %s"),Option);
    }
#endif
    return nullptr;
}

// Four little-endian int32 values, then the uncompressed payload. A negative
// index marks interleaved mixer floats, with channels and rate instead of W,H.
inline void Send(FILE* Stream,int32 Index,int32 W,int32 H,const void* Data,int32 Bytes)
{
    const int32 Header[]={Index,W,H,Bytes};
    if (std::fwrite(Header,sizeof(Header),1,Stream)!=1 ||
        std::fwrite(Data,1,Bytes,Stream)!=size_t(Bytes))
        UE_LOG(LogTemp,Error,TEXT("SkyRift media pipe failed at %d"),Index);
}
}
#endif
