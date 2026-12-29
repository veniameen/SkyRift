// Offscreen still study of sourced torsos. Same head and hair components,
// sockets, exposure and lens as the MetaHuman control. No cooked content edits.
#if !UE_BUILD_SHIPPING
namespace RiftFigureStand
{
// Bind-space fitting for the silent NoEdge turntable, before the original
// filigree generates its ribbons and their normals. No camera-space offsets.
static bool Clothed()
{
    return RiftManny::CombatBody() || (RiftAtelier::FigureStand() && FParse::Param(FCommandLine::Get(),TEXT("RiftWardrobe")));
}
struct FCostume
{
    static constexpr int32 W=257,H=321,Slots=16,Base=Slots*4;
    TArray<FVector3f> Points;
    FCostume()
    {
        if(!Clothed()||!(RiftManny::CombatBody()||RiftAtelier::ImportedBody()))return;
        const FString File=FPaths::ProjectDir()/TEXT("Art/Portrait/StudyFit.bin");
        static_assert(sizeof(FVector3f)==12);
        constexpr int32 Count=Base+4*W*H;
        TArray<uint8> Raw;
        if(IFileManager::Get().FileSize(*File)!=12*Count||
            !FFileHelper::LoadFileToArray(Raw,*File)||Raw.Num()!=12*Count)
        {
            UE_LOG(LogTemp,Error,TEXT("Rift wardrobe missing chart"));
            return;
        }
        Points.SetNumUninitialized(Count);
        FMemory::Memcpy(Points.GetData(),Raw.GetData(),Raw.Num());
        for(const auto& P:Points)
        {
            if(P.ContainsNaN()||P.SizeSquared()>90000.f)
            {
                UE_LOG(LogTemp,Error,TEXT("Rift wardrobe invalid chart"));
                Points.Reset();
                return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Rift wardrobe charts=%d width=%d height=%d"),4,W,H);
    }
    bool Valid()const {return !Points.IsEmpty();}
    FVector Surface(int32 Chart,FVector2D Q) const
    {
        const double U=FMath::Clamp((Q.X+24.)*((W-1)/48.),0.,W-1.00001);
        const double V=FMath::Clamp((Q.Y-98.)*((H-1)/70.),0.,H-1.00001);
        const int32 X=int32(U),Y=int32(V);
        const int32 I=Base+Chart*W*H+Y*W+X;
        const auto Line=[&](int32 J){
            return FMath::Lerp(FVector(Points[J]),FVector(Points[J+1]),U-X);
        };
        FVector Point=FMath::Lerp(Line(I),Line(I+W),V-Y);
        // The fixed study has no skinning on the collar decoration.
        // In combat the barycentric pins already receive the two bone offsets.
        if(Chart==1 && RiftAtelier::ShortNoEdgeNeck() && RiftAtelier::FigureStand() && !RiftAtelier::MotionDesk())
            Point.Z-=.36*FMath::SmoothStep(155.,160.44,Point.Z)+1.04*FMath::SmoothStep(160.44,166.24,Point.Z);
        return Point;
    }
    FVector Sleeve(int32 Side,FVector2D UV)const
    {
        return Surface(Side<0?2:3,{UV.X,108.+2.*UV.Y});
    }
    FVector Param(int32 Index)const {return FVector(Points[Index]);}
    template<class T>
    void Fit(T& Sheet,int32 Slot,bool Reflect=false)const
    {
        if(!Valid()||Slot<0||Slot>=Slots)return;
        FVector X=Param(Slot*4),Y=Param(Slot*4+1),Z=Param(Slot*4+2),Origin=Param(Slot*4+3);
        if(Reflect)
        {
            X.Y=-X.Y; X.Z=-X.Z; Y.X=-Y.X; Z.X=-Z.X; Origin.X=-Origin.X;
        }
        const FVector Nx=FVector::CrossProduct(Y,Z),Ny=FVector::CrossProduct(Z,X),Nz=FVector::CrossProduct(X,Y);
        for(auto& P:Sheet.Positions)
        {
            const FVector Fitted=Origin+X*P.X+Y*P.Y+Z*P.Z;
            // Keep the bottom of the sash sewn to the moving robe panels.
            P=Slot==3 ? FMath::Lerp(P,Fitted,double(rift::sstep(104.f,120.f,float(P.Z)))) : Fitted;
        }
        for(auto& N:Sheet.Normals)N=(Nx*N.X+Ny*N.Y+Nz*N.Z).GetSafeNormal();
    }
};
static const FCostume& Costume()
{
    static const FCostume Data;
    return Data;
}

struct Sample
{
    FVector3f Position,Normal,Tangent;
    FVector2f UV;
    uint8 R,G,B,Flip;
};
static_assert(sizeof(Sample)==48);

#include "RiftNoEdgeSkin.inl"

static bool Mount(USkeletalMeshComponent& Body,FCombatSkin& Rig)
{
    const FString File=FPaths::ProjectDir()/TEXT("Art/Portrait/StudyBody.srh");
    TArray<uint8> Raw;
    if(IFileManager::Get().FileSize(*File)>24000000||
        !FFileHelper::LoadFileToArray(Raw,*File)||Raw.Num()<16)return false;
    int32 Header[4];
    FMemory::Memcpy(Header,Raw.GetData(),sizeof(Header));
    const int32 Count=Header[1],Triangles=Header[2];
    if(Header[0]!=0x31424852||Count<1000||Count>310000||
       Triangles<1000||Triangles>400000||Header[3]!=48||
       Raw.Num()!=16+48*Count+12*Triangles)return false;

    const bool bNative=!FParse::Param(FCommandLine::Get(),TEXT("RiftFigureClay"));
    UMaterialInterface* Skin=bNative?Body.GetMaterial(0):
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Jade.M_Jade"));
    if(!Skin)return false;

    TArray<FVector> P,N;
    TArray<FVector2D> UV,Detail;
    TArray<FProcMeshTangent> T;
    TArray<FLinearColor> Dye;
    TArray<int32> Faces;
    TArray<uint8> Fabric;
    const uint8* Cur=Raw.GetData()+16;
    for(int32 I=0;I<Count;++I,Cur+=48)
    {
        Sample S;
        FMemory::Memcpy(&S,Cur,48);
        if(S.Position.ContainsNaN()||S.Normal.ContainsNaN()||S.Tangent.ContainsNaN()||S.UV.ContainsNaN()||
            FMath::Abs(S.Position.X)>150.f||FMath::Abs(S.Position.Y)>105.f||
            S.Position.Z<(Clothed()?-12.f:65.f)||S.Position.Z>159.01f||
            !FMath::IsNearlyEqual(S.Normal.SizeSquared(),1.f,.01f)||
            !FMath::IsNearlyEqual(S.Tangent.SizeSquared(),1.f,.01f))return false;
        P.Add(FVector(S.Position));
        N.Add(FVector(S.Normal));
        T.Emplace(FVector(S.Tangent),bool(S.Flip&1));
        Fabric.Add(S.Flip&2);
        UV.Add(bNative?FVector2D(S.UV):FVector2D(.015,.57));
        Detail.Add(bNative?FVector2D(S.UV):FVector2D(0.,1.));
        Dye.Emplace(S.R/255.f,S.G/255.f,S.B/255.f,1.f);
    }
    if(RiftAtelier::ShortNoEdgeNeck())
        UE_LOG(LogTemp,Display,TEXT("Rift NoEdge neck axial_cm=1.40 width=1.0"));
    Faces.SetNumUninitialized(3*Triangles);
    FMemory::Memcpy(Faces.GetData(),Cur,12*Triangles);
    for(const int32 I:Faces)if(I<0||I>=Count)return false;
    // Some sources model a sleeveless shirt as part of the torso.
    // The exported mask follows the source UVs along the armholes.
    TArray<int32> Cotton,Surface;
    for(int32 I=0;I<Faces.Num();I+=3)
    {
        const int32 Sum=Fabric[Faces[I]]+Fabric[Faces[I+1]]+Fabric[Faces[I+2]];
        // Trousers and boots are already skinned in SK_Hero. Omit only
        // covered triangles beneath the broad sash, retaining both hands.
        if(FCombatSkin::Active())
        {
            auto Covered=[&](int K){const FVector& A=P[Faces[K]];return A.Z<108. && FMath::Abs(A.X)<27.;};
            if(Covered(I)&&Covered(I+1)&&Covered(I+2))continue;
        }
        auto& Section=Sum>=4?Cotton:Surface;
        Section.Append(Faces.GetData()+I,3);
    }
    if(!Surface.Num())return false;
    auto* Figure=NewObject<UProceduralMeshComponent>(Body.GetOwner(),NAME_None,RF_Transient);
    Figure->SetupAttachment(&Body);
    Figure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Figure->SetGenerateOverlapEvents(false);
    Figure->SetCanEverAffectNavigation(false);
    Figure->SetCastShadow(true);
    Figure->CreateMeshSection_LinearColor(0,P,Surface,N,UV,Detail,{},{},Dye,T,false,false);
    Figure->SetMaterial(0,Skin);
    if(Cotton.Num())
    {
        auto* Jersey=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Jade.M_Jade"));
        if(!Jersey)return false;
        UV.Init(FVector2D(.015,.84),Count);
        Detail.Init(FVector2D(0.,1.),Count);
        Figure->CreateMeshSection_LinearColor(1,P,Cotton,N,UV,Detail,{},{},Dye,T,false,false);
        Figure->SetMaterial(1,Jersey);
        UE_LOG(LogTemp,Display,TEXT("Rift figure cloth triangles=%d"),Cotton.Num()/3);
    }
    if(FCombatSkin::Active()&&!Rig.Start(Body,Figure,P,N,T,Surface))return false;
    Figure->RegisterComponent();
    Body.SetHiddenInGame(true,false);
    UE_LOG(LogTemp,Display,TEXT("Rift figure imported vertices=%d triangles=%d skin=%d material=%s"),
        Count,Triangles,int32(bNative),*Skin->GetName());
    return true;
}
}
#endif
