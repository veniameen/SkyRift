// Pre-skin shapes on the hero's MetaHuman mesh. The upper chest stays
// at full weight. The chin follows the current relaxed expression.
// The front seam shared with the body is at Z 148.54..148.76 cm. The
// original mesh, RigLogic curves and the animation morphs stay intact.
#include "Animation/MorphTarget.h"
#include "Components/ExternalMorphSet.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "RenderingThread.h"
#include "RHIShaderPlatform.h"

namespace RiftSternum
{
constexpr int32 SetId=0x5354524E;

// The surface doubles back on itself in Z over the manubrium. Sample it
// along the diagonal (Y+Z) instead. The coordinate T along the profile is
// unchanged by the displacement. Blend out before the chin, back and seam.
static float Offset(const FVector3f& P)
{
    using rift::sstep;
    const float A=FMath::Abs(P.X),T=P.Z-P.Y-146.f;
    const float W=sstep(149.f,150.f,P.Z)*sstep(157.f,156.1f,P.Z)*
        sstep(8.7f,4.9f,A)*sstep(.55f,1.56f,P.Y)*sstep(-6.65f,-2.8f,T)*sstep(7.5f,4.5f,T);
    if(W<=0.f)return 0.f;
    const float Side=sstep(0.f,6.f,A);
    // Broaden the transition toward the clavicles. Two shallow oblique
    // ridges run up the sides of the throat from the sternal notch.
    const float Arch=.40f+.38f*Side-.15f*Side*Side*sstep(1.8f,5.7f,T)-
        (.88f+1.56f*Side)*FMath::Sin((T-1.60f*Side)*(.421f-.115f*Side));
    const float Line=(A-(.87f+.251f*(T+4.f)))/(.78f+.044f*(T+3.f));
    const float Notch=FMath::Exp(-FMath::Square(A/1.30f));
    const float Tendon=(.806f*FMath::Exp(-Line*Line)-.17f*Notch)*
        sstep(-5.65f,-2.14f,T)*sstep(7.46f,3.8f,T);
    // Let the collarbone rise laterally away from the sternal notch, with
    // a shallow hollow on its upper margin instead of a horizontal shelf.
    const float Clavicle=(T+3.04f-.54f*A)*.94f;
    const float Ridge=sstep(.52f,2.4f,A)*(.34f*FMath::Exp(-Clavicle*Clavicle)-
        .214f*FMath::Exp(-FMath::Square((Clavicle-1.42f)*.71f)));
    return .455f*W*(Arch+Tendon+Ridge-(P.Z+P.Y-158.f));
}

static FVector3f Normal(const FVector3f& P,const FVector3f& N)
{
    // For P' = P + (0,1,1)*Offset(P), use the cofactor of the Jacobian.
    // Retains the mesh's smooth normals and also works on split UV vertices.
    constexpr float H=.045f;
    const auto Derivative=[&](FVector3f V){return (Offset(P+V)-Offset(P-V))/(2.f*H);};
    const FVector3f Grad(Derivative({H,0,0}),Derivative({0,H,0}),Derivative({0,0,H}));
    return (N*(1.f+Grad.Y+Grad.Z)-Grad*(N.Y+N.Z)).GetSafeNormal();
}

// Measured along the hero's centre profile in centimetres. The lower
// lip returns at Z 164.12, the fold is at 163.37 and the chin turns
// under at 160.55. Carry the turn up either side of the mandible.
static FVector3f Chin(const FVector3f& P)
{
    using rift::sstep;
    const float A=FMath::Abs(P.X),Side=sstep(1.7f,4.35f,A);
    const float W=sstep(157.8f,159.85f,P.Z)*sstep(5.15f-1.6f*Side,7.7f-2.f*Side,P.Y)
        *sstep(6.7f,4.7f,A);
    const float Lift=sstep(163.67f+1.4f*Side,160.55f+1.02f*Side,P.Z);
    // Preserve the roll below the lip. The front pad rises less than
    // the underside so the key stays on the tip instead of a flat plane.
    const float Round=.64f+.195f*sstep(161.91f,160.4f,P.Z)
        +.155f*sstep(.5f,2.7f,A)*sstep(4.6f,3.f,A);
    // Soften the sharp change of slope below the lip without moving
    // the lip seal or straightening the entire labiomental fold.
    const float Fold=.055f*FMath::Exp(-FMath::Square((P.Z-163.375f)/.38f))
        *sstep(1.6f,.32f,A)*sstep(10.24f,10.64f,P.Y)*sstep(164.06f,163.82f,P.Z);
    // Release both lip surfaces together. Fade through the philtrum
    // and around the corners, keeping teeth and inner mucosa separate.
    const float Seal=sstep(162.94f,164.02f,P.Z)*sstep(166.41f,165.04f,P.Z)
        *sstep(8.67f,10.12f,P.Y)*sstep(3.12f,.29f,A);
    // At rest the lateral alar rim rolls over the aperture. Keep
    // the bridge and the septum steady. Centre on the paired folds
    // at |X| .91, Y 11.6, Z 168.27 of the unposed face mesh.
    const float Alar=sstep(.26f,.72f,A)*sstep(1.81f,1.21f,A)
        *sstep(10.49f,11.67f,P.Y)*sstep(167.49f,168.25f,P.Z)
        *sstep(169.93f,168.48f,P.Z);
    const float Base=FMath::Exp(-FMath::Square(A/.94f))
        *sstep(11.13f,12.31f,P.Y)*sstep(167.26f,167.99f,P.Z)
        *sstep(170.24f,168.22f,P.Z);
    return FVector3f(-.095f*P.X*Lift-.033f*Alar*P.X,
        Fold-.016f*Lift-.091f*Base-.018f*Alar,
        Lift*(Round-.055f)-.319f*Seal-.097f*Alar+.022f*Base)*W;
}

static FVector3f ChinNormal(const FVector3f& P,const FVector3f& N)
{
    // Transform the original smooth normal by the cofactor of the full
    // deformation gradient. Evaluated once during mesh setup, per LOD.
    constexpr float H=.022f;
    const auto Column=[&](FVector3f V){return V+(Chin(P+V*H)-Chin(P-V*H))/(2.f*H);};
    const FVector3f X=Column({1,0,0}),Y=Column({0,1,0}),Z=Column({0,0,1});
    return ((Y^Z)*N.X+(Z^X)*N.Y+(X^Y)*N.Z).GetSafeNormal();
}

// Called only by the hero's animation proxy on the game thread. Keep
// every LOD in sync so a distance change cannot restore the last pose.
void SetRepose(USkeletalMeshComponent& Face,float Weight)
{
    if(!IsInGameThread())return;
    const int32 Count=Face.GetNumLODs();
    for(int32 LOD=0;LOD<Count;++LOD)
    {
        if(!Face.IsValidExternalMorphSetLODIndex(LOD)||!Face.HasExternalMorphSet(LOD,SetId))continue;
        auto& Data=Face.GetExternalMorphWeights(LOD);
        auto* Set=Data.MorphSets.Find(SetId);
        if(!Set||Set->Weights.Num()!=2)continue;
        const float ChestWeight=RiftManny::Active()?0.f:1.f;
        if(Set->Weights[0]==ChestWeight&&Set->Weights[1]==Weight)continue;
        Set->Weights[0]=ChestWeight;
        Set->Weights[1]=Weight;
        Data.UpdateNumActiveMorphTargets();
    }
}

// Renderer snapshots and the mesh component can outlive one another.
// Release the GPU resource only after the last shared reference is gone.
static void Retire(FExternalMorphSet* Set)
{
    ENQUEUE_RENDER_COMMAND(RiftReleaseSternum)([Set](FRHICommandListImmediate&)
    {
        Set->MorphBuffers.ReleaseResource();
        delete Set;
    });
}
}

static void ShapeSternum(USkeletalMeshComponent* Face)
{
    const auto* Data=Face&&Face->GetSkeletalMeshAsset()?
        Face->GetSkeletalMeshAsset()->GetResourceForRendering():nullptr;
    const auto* GPU=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MorphTarget.Mode"));
    if(!IsInGameThread()||!Data||Data->LODRenderData.IsEmpty()||!GPU||GPU->GetInt()==0||
       !FMorphTargetVertexInfoBuffers::IsPlatformShaderSupported(GMaxRHIShaderPlatform))
    {
        UE_LOG(LogTemp,Error,TEXT("Rift sternum: hero mesh or GPU morph support unavailable"));
        return;
    }

    using RiftSternum::SetId;
    int32 Applied=0;
    for(int32 LOD=0;LOD<Data->LODRenderData.Num();++LOD)
    {
        const auto& Model=Data->LODRenderData[LOD];
        const auto& Positions=Model.StaticVertexBuffers.PositionVertexBuffer;
        const auto& Surface=Model.StaticVertexBuffers.StaticMeshVertexBuffer;
        const uint32 Count=Positions.GetNumVertices();
        if(!Count||!Positions.GetAllowCPUAccess()||!Surface.GetAllowCPUAccess()||
           !Positions.GetVertexData()||!Surface.GetTangentData()||Count!=Surface.GetNumVertices()||
           Model.RenderSections.IsEmpty())
        {
            UE_LOG(LogTemp,Warning,TEXT("Rift sternum: LOD %d CPU position/normal buffers unavailable"),LOD);
            continue;
        }
        FMorphTargetLODModel Sculpt,Repose;
        Sculpt.NumBaseMeshVerts=Repose.NumBaseMeshVerts=int32(Count);
        const bool HasUV=Surface.GetNumTexCoords()>0&&Surface.GetTexCoordData();
        for(uint32 I=0;I<Count;++I)
        {
            const FVector3f P=Positions.VertexPosition(I);
            const bool Chest=P.Z>149.f&&P.Z<157.f&&P.Y>.55f&&FMath::Abs(P.X)<8.7f;
            // Teeth and the oral lining overlap this box in 3D, but
            // occupy separate UV islands above the outer jaw on UV0.
            const bool Jaw=HasUV&&P.Z>157.8f&&P.Z<166.42f&&P.Y>3.5f&&FMath::Abs(P.X)<6.7f
                &&Surface.GetVertexUV(I,0).Y>.525f;
            // Include the entire alar fold down to its common edge with
            // the upper lip. The nose lies above the jaw's UV cutoff.
            const bool Nose=HasUV&&P.Z>167.22f&&P.Z<170.3f&&P.Y>10.42f&&FMath::Abs(P.X)<2.64f;
            if(!Chest&&!Jaw&&!Nose)continue;
            const FVector4f T=Surface.VertexTangentZ(I);
            const FVector3f N=FVector3f(T.X,T.Y,T.Z).GetSafeNormal();
            const float Offset=Chest?RiftSternum::Offset(P):0.f;
            const FVector3f Move=Chest?FVector3f(0,Offset,Offset):RiftSternum::Chin(P);
            const FVector3f Turn=(Chest?RiftSternum::Normal(P,N):RiftSternum::ChinNormal(P,N))-N;
            if((Chest?FMath::Abs(Offset)<.001f:Move.SizeSquared()<.000001f)&&Turn.SizeSquared()<.00001f)continue;
            FMorphTargetDelta& Delta=(Chest?Sculpt:Repose).Vertices.AddDefaulted_GetRef();
            Delta.SourceIdx=I;
            Delta.PositionDelta=Move;
            Delta.TangentZDelta=Turn;
        }
        Sculpt.NumVertices=Sculpt.Vertices.Num();
        Repose.NumVertices=Repose.Vertices.Num();
        if(!Sculpt.NumVertices)continue;
        if(!Repose.NumVertices)
            UE_LOG(LogTemp,Warning,TEXT("Rift sternum: LOD %d has no compatible chin vertices or UVs"),LOD);

        TSharedPtr<FExternalMorphSet> Set(new FExternalMorphSet(),&RiftSternum::Retire);
        Set->Name=TEXT("RiftSternum");
        const FMorphTargetLODModel* Targets[]={&Sculpt,&Repose};
        auto& Buffer=Set->MorphBuffers;
        Buffer.InitMorphResourcesStreaming(GMaxRHIShaderPlatform,Model.RenderSections,
            MakeConstArrayView(Targets),int32(Count),12.f);
        if(!Buffer.IsMorphCPUDataValid()||Buffer.GetNumMorphs()!=2||!Buffer.GetNumBatches())
        {
            UE_LOG(LogTemp,Error,TEXT("Rift sternum: LOD %d failed to encode %d vertices"),LOD,Sculpt.NumVertices);
            continue;
        }
        Buffer.SetEmptyMorphCPUDataOnInitRHI(false);
        BeginInitResource(&Buffer);
        Face->AddExternalMorphSet(LOD,SetId,Set);
        Face->RefreshExternalMorphTargetWeights(false);
        if(!Face->HasExternalMorphSet(LOD,SetId))continue;
        auto& Weights=Face->GetExternalMorphWeights(LOD);
        auto* Weight=Weights.MorphSets.Find(SetId);
        if(!Weight||Weight->Weights.Num()!=2)
        {
            Face->RemoveExternalMorphSet(LOD,SetId);
            UE_LOG(LogTemp,Error,TEXT("Rift sternum: LOD %d external morph weight unavailable"),LOD);
            continue;
        }
        Weight->Weights[0]=RiftManny::Active()?0.f:1.f;
        Weight->Weights[1]=0.f;
        Weights.UpdateNumActiveMorphTargets();
        ++Applied;
        UE_LOG(LogTemp,Display,TEXT("Rift sternum: hero LOD %d, %d of %u vertices, %u batches, chin %d"),
            LOD,Sculpt.NumVertices,Count,Buffer.GetNumBatches(),Repose.NumVertices);
    }
    if(!Applied)UE_LOG(LogTemp,Error,TEXT("Rift sternum: no compatible upper chest vertices on hero"));
}
