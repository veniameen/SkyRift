#pragma once

#if !UE_BUILD_SHIPPING
#include "SkyStage.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Review-only contact sheets from the player viewport. Track the socket on
// the rendered pose, not a fixed rectangle or a particular pilot route.
// One frame per pair of tiles, hero first. No movie or raw frame files.
struct FRiftHairAudit
{
    static constexpr int32 Tile=80, Columns=8, Rows=12, Batch=Columns*Rows;
    static constexpr int32 Width=2*Tile*Columns, Height=Tile*Rows;
    struct FCrop { int32 X=0,Y=0,Side=0; };
    FCrop Heads[2];
    TArray<FColor> Board;
    FString Index=TEXT("pilot,role,x,y,side\n");

    void Locate(const rift::Stage& Stage,int32 Frame)
    {
        const auto& P=Stage.u;
        for (int32 Role=0;Role<2;++Role)
        {
            const auto& Rig=Role?Stage.boss:Stage.hero;
            const auto V=Rig.eyes+Rig.bones[2].mat.y*.061f-Rig.bones[2].mat.z*.057f-P.eye;
            const float Depth=rift::dot(V,P.forward);
            FCrop& C=Heads[Role];
            C={};
            if (Depth>.02f)
            {
                const float Scale=540.f*P.focal/Depth;
                C.Side=FMath::Clamp(FMath::RoundToInt(Scale*.37f),24,1080);
                C.X=FMath::RoundToInt(960.f+Scale*rift::dot(V,P.right))-C.Side/2;
                C.Y=FMath::RoundToInt(540.f-Scale*rift::dot(V,P.up))-C.Side/2;
                if (C.X>=1920 || C.Y>=1080 || C.X+C.Side<=0 || C.Y+C.Side<=0)
                    C.Side=0;
            }
            Index+=FString::Printf(TEXT("%d,%d,%d,%d,%d\n"),Frame,Role,C.X,C.Y,C.Side);
        }
    }

    void Record(int32 Frame,int32 End,int32 W,int32 H,const TArray<FColor>& Pixels)
    {
        if (W!=1920 || H!=1080 || Pixels.Num()!=W*H) return;
        const int32 At=(Frame+120)%Batch;
        if (!At) Board.Init(FColor(16,24,32),Width*Height);
        if (Board.IsEmpty()) return;
        for (int32 Role=0;Role<2;++Role)
        {
            const FCrop& C=Heads[Role];
            if (!C.Side) continue;
            const int32 Start=(At/Columns*Width+At%Columns*2+Role)*Tile;
            for (int32 Y=0;Y<Tile;++Y)
            {
                const int32 Sy=C.Y+(2*Y+1)*C.Side/(2*Tile);
                if (Sy<0 || Sy>=H) continue;
                for (int32 X=0;X<Tile;++X)
                {
                    const int32 Sx=C.X+(2*X+1)*C.Side/(2*Tile);
                    if (Sx>=0 && Sx<W) Board[Start+Y*Width+X]=Pixels[Sy*W+Sx];
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Rift hair readback %d"),Frame);
        if (At==Batch-1 || Frame==End)
        {
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("RiftFrames");
            TArray64<uint8> Encoded;
            FImageUtils::PNGCompressImageArray(Width,Height,Board,Encoded);
            FFileHelper::SaveArrayToFile(Encoded,*(Dir/FString::Printf(TEXT("heads-%04d.png"),Frame-At+120)));
            if (Frame==End)
                FFileHelper::SaveStringToFile(Index,*(Dir/TEXT("heads.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
    }
};
#endif
