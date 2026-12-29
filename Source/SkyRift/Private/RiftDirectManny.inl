// A second, real topology for offscreen character review.  The original body
// remains the pose driver only. The face is still evaluated by RigLogic.
#include "ProceduralMeshComponent.h"

#if !UE_BUILD_SHIPPING
struct FRiftDirectManny
{
    struct Influence
    {
        float X,Y,Z;
        uint8 RGBA[4];
        float Metal,Rough;
        uint8 Bone[8];
        uint16 Weight[8];
    };
    static_assert(sizeof(Influence)==48);
    struct Joint
    {
        int32 Index;
        FTransform Inverse;
    };
    TArray<Joint> Joints;
    TArray<FTransform> Pose;
    TArray<Influence> Rest;
    TArray<FVector> P,N;
    TArray<int32> Indices;
    TWeakObjectPtr<UProceduralMeshComponent> Rendered;
    bool bTried=false;

    bool Read(USkeletalMeshComponent& Source)
    {
        const auto& R=Source.GetSkeletalMeshAsset()->GetRefSkeleton();
        TArray<uint8> Buffer;
        const FString File=FPaths::ProjectDir()/TEXT("Art/Portrait/HeroManny.srm");
        if(IFileManager::Get().FileSize(*File)>10000000||
            !FFileHelper::LoadFileToArray(Buffer,*File)||Buffer.Num()<16)return false;
        int32 Header[4];
        FMemory::Memcpy(Header,Buffer.GetData(),sizeof(Header));
        const int32 Count=Header[1],Triangles=Header[2],Bones=Header[3];
        if(Header[0]!=0x314D5253||Count<1000||Count>100000||Triangles<1000||
           Triangles>240000||Bones<1||Bones>255)return false;
        const int32 Size=16+48*Bones+int32(sizeof(Influence))*Count+12*Triangles;
        if(Size!=Buffer.Num())return false;
        const uint8* Cur=Buffer.GetData()+16;
        for(int32 I=0;I<Bones;++I,Cur+=48)
        {
            if(Cur[47]||!Cur[0])return false;
            const auto* Label=reinterpret_cast<const ANSICHAR*>(Cur);
            const FName Key(UTF8_TO_TCHAR(Label));
            const int32 Id=R.FindBoneIndex(Key);
            if(Id==INDEX_NONE)
            {
                UE_LOG(LogTemp,Error,TEXT("Rift direct unknown joint %s"),*Key.ToString());
                return false;
            }
            Joints.Add(Joint{Id,FAnimationRuntime::GetComponentSpaceTransformRefPose(R,Id).Inverse()});
        }
        Rest.SetNumUninitialized(Count);
        FMemory::Memcpy(Rest.GetData(),Cur,Count*sizeof(Influence));
        Cur+=Count*sizeof(Influence);
        Indices.SetNumUninitialized(3*Triangles);
        FMemory::Memcpy(Indices.GetData(),Cur,12*Triangles);
        for(const int32 I:Indices)if(I<0||I>=Count)return false;
        for(const Influence& Point:Rest)
        {
            if(!(FMath::Abs(Point.X)<130.f&&FMath::Abs(Point.Y)<100.f&&FMath::Abs(Point.Z)<220.f&&
                 Point.Metal>=0.f&&Point.Metal<=1.f&&Point.Rough>=.1f&&Point.Rough<=1.f))return false;
            int32 Total=0;
            for(int32 K=0;K<8;++K)
            {
                if(Point.Bone[K]>=Bones)return false;
                Total+=Point.Weight[K];
            }
            if(Total!=65535)return false;
        }
        P.SetNumUninitialized(Count);
        N.SetNumUninitialized(Count);
        Pose.SetNum(Bones);
        return true;
    }

    bool Deform(const USkeletalMeshComponent& Source)
    {
        const auto& Now=Source.GetComponentSpaceTransforms();
        for(int32 I=0;I<Joints.Num();++I)
        {
            const Joint& J=Joints[I];
            if(!Now.IsValidIndex(J.Index))return false;
            Pose[I]=J.Inverse*Now[J.Index];
        }
        for(int32 I=0;I<Rest.Num();++I)
        {
            const auto& Pt=Rest[I];
            const FVector At(Pt.X,Pt.Y,Pt.Z);
            FVector Sum=FVector::ZeroVector;
            for(int32 K=0;K<8;++K)
            {
                if(Pt.Weight[K])Sum+=Pose[Pt.Bone[K]].TransformPosition(At)*double(Pt.Weight[K]);
            }
            P[I]=Sum*(1./65535.);
            N[I]=FVector::ZeroVector;
        }
        // Original UE triangle order is clockwise. Keep the recessed panel
        // edges in the mesh, recompute shading on the actual articulated body.
        for(int32 I=0;I<Indices.Num();I+=3)
        {
            const int32 A=Indices[I],B=Indices[I+1],C=Indices[I+2];
            const auto T=FVector::CrossProduct(P[C]-P[A],P[B]-P[A]);
            N[A]+=T; N[B]+=T; N[C]+=T;
        }
        for(auto& Value:N)Value=Value.GetSafeNormal();
        return true;
    }

    void Tick(USkeletalMeshComponent* Source)
    {
        if(!Source)return;
        if(auto* Part=Rendered.Get())
        {
            if(Deform(*Source))
                Part->UpdateMeshSection_LinearColor(0,P,N,{},{},{},{},{},{},false);
            return;
        }
        if(bTried)return;
        bTried=true;
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Jade.M_Jade"));
        if(!Finish||!Read(*Source)||!Deform(*Source))
        {
            UE_LOG(LogTemp,Error,TEXT("Rift direct Manny body could not be bound"));
            return;
        }
        auto* Model=NewObject<UProceduralMeshComponent>(Source->GetOwner(),NAME_None,RF_Transient);
        Model->SetupAttachment(Source);
        Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Model->SetGenerateOverlapEvents(false);
        Model->SetCanEverAffectNavigation(false);
        Model->SetCastShadow(true);
        Model->SetBoundsScale(1.15f);
        TArray<FVector2D> Surface,Detail;
        TArray<FLinearColor> Dye;
        for(const auto& V:Rest)
        {
            Surface.Emplace(V.Metal,V.Rough);
            Detail.Emplace(0.,1.);
            Dye.Emplace(V.RGBA[0]/255.f,V.RGBA[1]/255.f,V.RGBA[2]/255.f,1.f);
        }
        Model->CreateMeshSection_LinearColor(0,P,Indices,N,Surface,Detail,{},{},Dye,{},false,false);
        Model->SetMaterial(0,Finish);
        Model->RegisterComponent();
        Source->SetHiddenInGame(true,false);
        Rendered=Model;
        UE_LOG(LogTemp,Display,TEXT("Rift direct Manny vertices=%d triangles=%d joints=%d driver_hidden=%d"),
            P.Num(),Indices.Num()/3,Joints.Num(),int32(Source->bHiddenInGame));
    }
};
#endif
