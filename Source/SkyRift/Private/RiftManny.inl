// Editor study only. The driver exports a symmetric cm displacement lattice from
// Manny and the two Hero meshes. No additional content is loaded during gameplay.
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace RiftManny
{
#if !UE_BUILD_SHIPPING
constexpr int32 NX=41, NY=49, NZ=69;
static const TArray<FVector3f>& Study()
{
    static const TArray<FVector3f> Field=[](){
        TArray<FVector3f> Grid;
        FString File;
        if(!RiftAtelier::Active()||!FParse::Param(FCommandLine::Get(),TEXT("RiftBackBare"))||
            !FParse::Value(FCommandLine::Get(),TEXT("RiftMannyBasis="),File))return Grid;
        constexpr int32 Bytes=NX*NY*NZ*3*sizeof(float);
        static_assert(sizeof(FVector3f)==3*sizeof(float));
        TArray<uint8> Raw;
        if(!File.EndsWith(TEXT(".mannygrid"))||IFileManager::Get().FileSize(*File)!=Bytes||
           !FFileHelper::LoadFileToArray(Raw,*File)||Raw.Num()!=Bytes)
        {
            UE_LOG(LogTemp,Error,TEXT("Rift Manny: missing or invalid field"));
            return Grid;
        }
        Grid.SetNumUninitialized(NX*NY*NZ);
        FMemory::Memcpy(Grid.GetData(),Raw.GetData(),Bytes);
        for(const auto& V:Grid)
        {
            if(V.ContainsNaN()||V.SizeSquared()>81.f)
            {
                UE_LOG(LogTemp,Error,TEXT("Rift Manny: invalid displacement"));
                Grid.Reset();
                break;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Rift Manny field=%d original bind, no costume compression"),Grid.Num());
        return Grid;
    }();
    return Field;
}

static bool Direct()
{
    static const bool Used=RiftAtelier::Active()&&FParse::Param(FCommandLine::Get(),TEXT("RiftBackBare"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RiftDirectManny"));
    return Used;
}
// Development build with the complete local binding can use NoEdge in a
// normal duel. The photo desk and previous packages retain their own paths.
static bool CombatBody()
{
    static const bool Selected=[](){
        if(RiftAtelier::Active()||FParse::Param(FCommandLine::Get(),TEXT("RiftLegacyBody")))return false;
        const FString Dir=FPaths::ProjectDir()/TEXT("Art/Portrait");
        return IFileManager::Get().FileExists(*(Dir/TEXT("StudySkin.bin"))) &&
               IFileManager::Get().FileExists(*(Dir/TEXT("StudyBody.srh"))) &&
               IFileManager::Get().FileExists(*(Dir/TEXT("StudyFit.bin")));
    }();
    return Selected;
}
static bool Active(){return CombatBody()||RiftAtelier::FigureStand()||Direct()||!Study().IsEmpty();}

static FVector3f Sample(const FVector3f& P)
{
    if(CombatBody()||Direct()||RiftAtelier::ImportedBody())
    {
        // Fit only the long lower MetaHuman neck flaps inside the donor collar.
        if(P.Z<145.f||P.Z>=159.f)return FVector3f::ZeroVector;
        const auto Ease=[](float W){W=FMath::Clamp(W,0.f,1.f);return W*W*(3.f-2.f*W);};
        const float Y=P.Y+1.25f;
        const float R=FMath::Sqrt(P.X*P.X+Y*Y);
        const float T=Ease((159.f-P.Z)/(2.45f-1.05f*Ease((R-6.5f)/2.f)))*Ease((P.Z-145.f)/3.f);
        const float K=FMath::Min(1.f,(5.45f-.50f*T)/FMath::Max(R,.01f));
        return FVector3f(P.X*(K-1.f),Y*(K-1.f),-2.f)*T;
    }
    if(RiftAtelier::FigureStand())return FVector3f::ZeroVector;
    const FVector3f Q(FMath::Abs(P.X),P.Y+24.f,P.Z-94.f);
    if(Q.X>=NX-1||Q.Y<0.f||Q.Y>=NY-1||Q.Z<0.f||Q.Z>=NZ-1)return FVector3f::ZeroVector;
    const int32 X=int32(Q.X),Y=int32(Q.Y),Z=int32(Q.Z);
    const auto* Values=Study().GetData()+X+NX*(Y+NY*Z);
    const auto AlongX=[&](int32 I){return FMath::Lerp(Values[I],Values[I+1],Q.X-float(X));};
    const auto AlongY=[&](int32 I){return FMath::Lerp(AlongX(I),AlongX(I+NX),Q.Y-float(Y));};
    auto V=FMath::Lerp(AlongY(0),AlongY(NX*NY),Q.Z-float(Z));
    if(P.X<0.f)V.X=-V.X;
    return V;
}
#else
static bool Active(){return false;}
static FVector3f Sample(const FVector3f&){return FVector3f::ZeroVector;}
#endif
}
