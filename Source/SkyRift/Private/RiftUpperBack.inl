#include "RiftAthleticShape.h"

namespace RiftUpperBack
{
constexpr int32 SetId=0x4241434B;

static float TorsoWeight()
{
#if !UE_BUILD_SHIPPING
    static const float Control=[](){
        float K=1.f;
        if(RiftAtelier::Active())FParse::Value(FCommandLine::Get(),TEXT("RiftTorsoStrength="),K);
        return FMath::Clamp(K,0.f,1.25f);
    }();
    return Control;
#else
    return 1.f;
#endif
}

static FVector Tailor(const FVector& At)
{
    const auto Q=RiftAthleticShape::Sculpt(float(At.X),float(At.Y),float(At.Z));
    return At+FVector(Q.X,Q.Y,Q.Z)*double(TorsoWeight());
}

static FVector3f Move(const FVector3f& P,float Strength)
{
    if(RiftManny::Active())return RiftManny::Sample(P)*Strength;
    const auto Q=RiftAthleticShape::Offset(P.X,P.Y,P.Z,Strength);
    return {Q.X,Q.Y,Q.Z};
}

// Transport authored normals with the cofactor of the deformation gradient.
// Sample in the same rest space on both sides of UV cuts.
static FVector3f Normal(const FVector3f& P,const FVector3f& N,float Amount,float Strength)
{
    constexpr float H=.04f;
    const auto D=[&](FVector3f V){
        return V+(Move(P+V*H,Strength)-Move(P-V*H,Strength))*(Amount/(2.f*H));
    };
    const auto X=D({1.f,0.f,0.f}),Y=D({0.f,1.f,0.f}),Z=D({0.f,0.f,1.f});
    return (FVector3f::CrossProduct(Y,Z)*N.X+FVector3f::CrossProduct(Z,X)*N.Y+
        FVector3f::CrossProduct(X,Y)*N.Z).GetSafeNormal();
}

static FVector3f Turn(const FVector3f& P,const FVector3f& N,float Amount)
{
    using RiftBackShape::Ramp;
    const auto Prev=Normal(P,N,Amount,0.f);
    const float Back=153.98f-.00165f*P.X*P.X;
    const float Join=Ramp(-9.f,-13.f,P.Y)*(1.f-Ramp(.45f,3.75f,FMath::Abs(P.Z-Back)));
    const auto Base=(Prev-N)*(1.f-Join);
    if(TorsoWeight()<=0.f)return Base;
    // The exported head and torso have independent tangent frames.
    // Preserve shared shading at the cut and ease into the bent frame.
    const float Seam=FMath::Lerp(148.67f,Back,Ramp(8.5f,.3f,P.Y));
    const auto Bent=Normal(P,N,Amount,TorsoWeight());
    return Base+(Bent-Prev)*Ramp(.5f,2.1f,FMath::Abs(P.Z-Seam));
}

struct Layer
{
    USkeletalMeshComponent* Skin;
    int32 LOD;
    int32 Moved;
    TSharedPtr<FExternalMorphSet> Set;
};

// Cooked body and face have different LOD counts. Build every CPU buffer
// before exposing any of them to the render thread.
static bool Prepare(USkeletalMeshComponent* Skin,float Amount,TArray<Layer>& Layers)
{
    const auto* Data=Skin->GetSkeletalMeshAsset()->GetResourceForRendering();
    if(!Data||Data->LODRenderData.IsEmpty())return false;
    for(int32 LOD=0;LOD<Data->LODRenderData.Num();++LOD)
    {
        const auto& Model=Data->LODRenderData[LOD];
        const auto& V=Model.StaticVertexBuffers.PositionVertexBuffer;
        const auto& Tangents=Model.StaticVertexBuffers.StaticMeshVertexBuffer;
        if(!V.GetAllowCPUAccess()||!Tangents.GetAllowCPUAccess()||!V.GetVertexData()||
           !Tangents.GetTangentData()||V.GetNumVertices()!=Tangents.GetNumVertices()||
           Model.RenderSections.IsEmpty())return false;
        FMorphTargetLODModel Sculpt;
        Sculpt.NumBaseMeshVerts=int32(V.GetNumVertices());
        for(uint32 I=0;I<V.GetNumVertices();++I)
        {
            const auto P=V.VertexPosition(I);
            if(P.Z<93.9f||P.Z>162.1f||FMath::Abs(P.X)>40.1f)continue;
            const auto Shift=Move(P,TorsoWeight())*Amount;
            const auto T=Tangents.VertexTangentZ(I);
            const auto Bend=Turn(P,FVector3f(T.X,T.Y,T.Z).GetSafeNormal(),Amount);
            if(Shift.SizeSquared()<.00000025f&&Bend.SizeSquared()<.000001f)continue;
            auto& Delta=Sculpt.Vertices.AddDefaulted_GetRef();
            Delta.SourceIdx=I;
            Delta.PositionDelta=Shift;
            Delta.TangentZDelta=Bend;
        }
        Sculpt.NumVertices=Sculpt.Vertices.Num();
        if(!Sculpt.NumVertices)return false;
        TSharedPtr<FExternalMorphSet> Set(new FExternalMorphSet(),&RiftSternum::Retire);
        Set->Name=TEXT("RiftUpperBack");
        const FMorphTargetLODModel* Targets[]={&Sculpt};
        auto& Buffer=Set->MorphBuffers;
        Buffer.InitMorphResourcesStreaming(GMaxRHIShaderPlatform,Model.RenderSections,
            MakeConstArrayView(Targets),Sculpt.NumBaseMeshVerts,12.f);
        if(!Buffer.IsMorphCPUDataValid()||Buffer.GetNumMorphs()!=1||!Buffer.GetNumBatches())return false;
        Buffer.SetEmptyMorphCPUDataOnInitRHI(false);
        Layers.Add(Layer{Skin,LOD,int32(Sculpt.NumVertices),Set});
    }
    return true;
}

static bool Apply(USkeletalMeshComponent* Face,USkeletalMeshComponent* Body,float Amount)
{
    const auto* GPU=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MorphTarget.Mode"));
    if(!IsInGameThread()||!GPU||GPU->GetInt()==0||
       !FMorphTargetVertexInfoBuffers::IsPlatformShaderSupported(GMaxRHIShaderPlatform))return false;
    TArray<Layer> Layers;
    if(!Prepare(Face,Amount,Layers)||!Prepare(Body,Amount,Layers))return false;
    for(const auto& L:Layers)
    {
        BeginInitResource(&L.Set->MorphBuffers);
        L.Skin->AddExternalMorphSet(L.LOD,SetId,L.Set);
    }
    for(auto* Skin:{Face,Body})Skin->RefreshExternalMorphTargetWeights(false);
    for(const auto& L:Layers)
    {
        auto& Weights=L.Skin->GetExternalMorphWeights(L.LOD);
        auto* Weight=Weights.MorphSets.Find(SetId);
        if(!Weight||Weight->Weights.Num()!=1)
        {
            for(const auto& Old:Layers)Old.Skin->RemoveExternalMorphSet(Old.LOD,SetId);
            for(auto* Skin:{Face,Body})Skin->RefreshExternalMorphTargetWeights(false);
            return false;
        }
        Weight->Weights[0]=1.f;
        Weights.UpdateNumActiveMorphTargets();
        UE_LOG(LogTemp,Display,TEXT("Rift back %s LOD=%d vertices=%d"),
            L.Skin==Face?TEXT("head"):TEXT("body"),L.LOD,L.Moved);
    }
    return true;
}

// Some cooked skins strip the body position buffer. Use common torso
// influences on both components in that case, never a one-sided morph.
static void BindRoll(USkeletalMeshComponent* Skin,float Amount)
{
    const auto& Ref=Skin->GetRefPoseOverride();
    if(!Ref.IsValid())return;
    const auto& Skeleton=Skin->GetSkeletalMeshAsset()->GetRefSkeleton();
    for(int32 I=0;I<Ref->RefBasesInvMatrix.Num();++I)
    {
        const FString Name=Skeleton.GetBoneName(I).ToString();
        const bool Mid=Name==TEXT("spine_04");
        if(!Mid&&!Name.StartsWith(TEXT("clavicle_scap_")))continue;
        FMatrix44f Roll=FMatrix44f::Identity;
        const float Shift=Amount*(Mid?.073f:.179f);
        const float Pivot=Mid?5.4f:3.1f;
        Roll.M[1][1]-=Shift;
        Roll.M[1][2]-=Shift*RiftBackShape::Pitch;
        Roll.M[3][1]=Shift*Pivot;
        Roll.M[3][2]=Shift*Pivot*RiftBackShape::Pitch;
        auto& Matrix=Ref->RefBasesInvMatrix[I];
        Matrix=Roll*Matrix;
    }
}

static void Fit(USkeletalMeshComponent* Face,USkeletalMeshComponent* Body)
{
    float Amount=1.f;
#if !UE_BUILD_SHIPPING
    if(RiftAtelier::Active())
    {
        FParse::Value(FCommandLine::Get(),TEXT("RiftBackStrength="),Amount);
        Amount=FMath::Clamp(Amount,0.f,1.35f);
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("Rift torso strength=%.3f"),TorsoWeight());
    const bool Paired=Amount>0.f&&Apply(Face,Body,Amount);
    if(Amount>0.f&&!Paired)
        for(auto* Skin:{Face,Body})BindRoll(Skin,Amount);
    UE_LOG(LogTemp,Display,TEXT("Rift back hero weight=%.3f paired=%d"),Amount,int32(Paired));
}
}
