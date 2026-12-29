// The skin seam behind the neck is shared between the face and body.
// The upper chest is split between two skeletal components. Both need
// the same bind correction on the intersecting rows of the two exports.
// Only torso influences participate. The neck and head hinges stay put.
static bool FitTrapezius(const FString& Key,FMatrix44f& Bone)
{
    const bool Chest=Key==TEXT("spine_04");
    const bool Blade=Key.StartsWith(TEXT("clavicle_scap_"));
    const bool Shoulder=Key.StartsWith(TEXT("clavicle_"));
    const bool Deltoid=Key.StartsWith(TEXT("upperarm_out_"))||
        Key.StartsWith(TEXT("upperarm_fwd_"))||Key.StartsWith(TEXT("upperarm_bck_"));
    if(!Chest&&!Shoulder&&!Deltoid)return false;
    FMatrix44f Drop=FMatrix44f::Identity;
    // Roll the upper sternum forward about its front edge (Y=6.72 cm).
    // Both halves of the skin need the same slope across the collar seam.
    const float Lower=Chest?.088f:Blade?.213f:Deltoid?.191f:.243f;
    Drop.M[2][2]=1.f-Lower;
    Drop.M[1][2]=Chest?-.028f:Blade?.151f:Deltoid?.083f:.135f;
    Drop.M[3][2]=(Deltoid?133.f:135.f)*Lower+(Chest?.817f:Blade?.41f:Deltoid?.46f:.69f);
    if(Chest)
    {
        Drop.M[2][1]=.055f;
        Drop.M[3][1]=-145.f*Drop.M[2][1];
    }
    Drop.M[0][0]=Chest?.988f:Blade?.96f:Deltoid?.952f:.928f;
    Bone=Drop*Bone;
    return true;
}

// The original full robe shipped with integrated trousers. The dark look
// exposes the upper body, but the actor's underlying legs need clearance
// inside those trousers. Do this only on the skin component, so the pose
// copied to the robe, its fabric chains and every socket is unchanged.
static void FitInsideRobe(USkeletalMeshComponent* Skin)
{
    const FReferenceSkeleton& R=Skin->GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto& Raw=R.GetRawRefBonePose();
    Skin->SetRefPoseOverride(Raw);
    const bool bNeutral=RiftManny::Active();
#if !UE_BUILD_SHIPPING
    if(bNeutral&&(!RiftFigureStand::Clothed()||RiftAtelier::ImportedBody()||RiftManny::CombatBody()))return;
#endif
    const auto& Ref=Skin->GetRefPoseOverride();
    if(!Ref.IsValid()||Ref->RefBasesInvMatrix.Num()!=Raw.Num())return;
    for(int32 I=0;I<Raw.Num();I++)
    {
        const FString Key=R.GetBoneName(I).ToString();
        if(!bNeutral&&FitTrapezius(Key,Ref->RefBasesInvMatrix[I]))continue;
        const bool Hip=Key==TEXT("pelvis")||Key.StartsWith(TEXT("spine_01"));
        const bool Leg=Key.Contains(TEXT("thigh"))||Key.Contains(TEXT("calf"))||
            Key.Contains(TEXT("foot"))||Key.Contains(TEXT("ball_"))||Key.Contains(TEXT("knee"));
        if(!Hip&&!Leg)continue;
        auto& Bone=Ref->RefBasesInvMatrix[I];
        const auto Root=Bone.Inverse().GetOrigin();
        const float K=Leg?.46f:Key==TEXT("pelvis")?.62f:.78f;
        FMatrix44f Trim=FMatrix44f::Identity;
        Trim.M[0][0]=K;
        Trim.M[1][1]=K;
        Trim.M[3][0]=Leg?(1.f-K)*FMath::Clamp(Root.X,-10.4f,10.4f):0.f;
        Trim.M[3][1]=Leg?(1.f-K)*FMath::Clamp(Root.Y,-4.8f,2.1f):-.72f;
        Bone=Trim*Bone;
    }
}

#include "Animation/MorphTarget.h"
#include "Components/ExternalMorphSet.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "RenderingThread.h"
#include "RHIShaderPlatform.h"


namespace RiftGuardFit
{
constexpr int32 SetId=0x47415244;

// Both forms share the same eye line and neutral skin. A field in mesh
// space carries all coincident vertices together, including the lip seal.
// No switch on shot, expression or camera. Coordinates in centimetres.
static FVector3f PortraitOffset(const FVector3f& P)
{
    using rift::sstep;
    const float D=187.57f-P.Z,A=FMath::Abs(P.X);
    const float FaceMask=sstep(-1.6f,4.96f,P.Y)*sstep(18.9f,12.7f,D);
    const float Oral=sstep(5.43f,7.23f,D)*sstep(10.73f,8.66f,D)*sstep(4.66f,1.96f,A);
    const float Low=sstep(1.48f,9.73f,D);
    const float Rim=sstep(.84f,5.21f,D)*sstep(1.96f,6.84f,A);
    const float Tip=sstep(.2f,3.52f,D)*sstep(6.7f,5.51f,D)*sstep(2.42f,1.09f,A);
    const float Arch=sstep(.95f,1.81f,-D)*sstep(3.63f,2.44f,-D)*sstep(4.41f,1.2f,A);
    const float Throat=sstep(9.8f,14.f,D)*sstep(22.f,16.3f,D)*sstep(-7.52f,-1.7f,P.Y);
    // Keep a soft cheek over the masseter, then turn the mandible up
    // towards the ear. Do not pinch the skin at individual jaw joints.
    const float Pad=sstep(2.17f,4.65f,A)*sstep(7.5f,5.02f,A)*
        sstep(2.3f,5.76f,D)*sstep(10.65f,7.56f,D)*sstep(5.1f,9.f,P.Y);
    const float Chin=sstep(8.7f,12.85f,D)*sstep(6.44f,9.36f,P.Y);
    const float Jaw=sstep(6.7f,10.8f,D)*sstep(1.43f,5.1f,A);
    // Ease the abrupt hollow between the cheekbone and the jaw. Stay
    // outside the orbital rim and the corners of the moving mouth.
    const float Buccal=sstep(2.86f,5.61f,A)*sstep(8.95f,6.83f,A)*
        sstep(2.24f,5.48f,D)*sstep(10.02f,6.97f,D)*sstep(1.48f,5.59f,P.Y);
    const float Crest=sstep(4.94f,6.76f,A)*sstep(9.14f,7.56f,A)*
        sstep(.57f,1.76f,D)*sstep(3.91f,2.14f,D);
    // Fill the rear masseter above the jaw corner, taper the actual chin.
    // These have different depth bands and must not squeeze the lip corners.
    const float Ramus=sstep(3.57f,5.69f,A)*sstep(8.52f,6.83f,A)*
        sstep(4.06f,7.23f,D)*sstep(12.15f,7.46f,D)*sstep(.22f,3.98f,P.Y);
    const float Mental=sstep(8.62f,11.98f,D)*sstep(5.33f,2.24f,A)*sstep(7.32f,10.12f,P.Y);
    const float Narrow=FaceMask*(.127f*Low+.052f*Rim+.121f*Chin+.043f*Crest-.041f*Buccal
        -.034f*Oral+.154f*Tip-.025f*Pad-.026f*Ramus+.072f*Mental)+.088f*Throat*(1.f-FaceMask);
    // Compress the bridge in depth and keep both alar wings a little
    // lower than the tip. Preserve the upper/lower lip roll in profile.
    const float Septum=sstep(1.23f,.27f,A)*sstep(3.89f,5.6f,D)*sstep(6.41f,5.71f,D);
    const float Alar=sstep(.35f,1.31f,A)*sstep(2.09f,1.62f,A)*sstep(3.2f,4.88f,D)*sstep(6.14f,5.39f,D);
    const float Corner=sstep(.98f,2.81f,A)*sstep(4.6f,3.f,A)*sstep(5.97f,7.33f,D)*sstep(10.3f,8.75f,D);
    const float MidFace=sstep(1.25f,4.33f,D)*sstep(11.62f,7.77f,D)*sstep(5.41f,1.9f,A);
    // Rotate the lower end of the nose up around its root. The centre of
    // the alar rim is behind the tip and rotates less. Preserve that recess
    // instead of compressing both surfaces onto the same plane.
    const float Dome=sstep(2.47f,4.08f,D)*sstep(6.39f,5.41f,D)
        *sstep(1.83f,.77f,A)*sstep(13.13f,14.61f,P.Y);
    const float Bridge=sstep(.31f,1.44f,D)*sstep(4.01f,2.1f,D)
        *sstep(1.52f,.45f,A)*sstep(11.45f,13.07f,P.Y);
    const float RootPlane=sstep(-.53f,.52f,D)*sstep(2.09f,.64f,D)
        *sstep(1.49f,.31f,A)*sstep(11.25f,12.41f,P.Y);
    const float Roll=sstep(7.12f,8.62f,D)*sstep(10.19f,8.83f,D)*sstep(2.81f,1.28f,A);
    // The cupid's bow rises either side of the central cleft and the
    // corners tuck back into the cheeks. Both sides preserve the lip seal.
    const float Cleft=sstep(6.39f,7.19f,D)*sstep(8.63f,7.72f,D)
        *sstep(.62f,.09f,A)*sstep(10.98f,12.13f,P.Y);
    const float Philtrum=sstep(4.87f,5.89f,D)*sstep(7.62f,6.2f,D)*
        sstep(1.54f,.38f,A)*sstep(11.74f,12.67f,P.Y);
    // Ease the mouth back as a single unit. Preserve the seal while
    // rounding out the shallow upper-lip groove at three quarters.
    const float Muzzle=sstep(5.52f,7.11f,D)*sstep(10.27f,8.49f,D)*
        sstep(3.21f,1.27f,A)*sstep(10.44f,12.31f,P.Y);
    const float Rise=.183f*D*sstep(1.12f,4.06f,D)+.154f*Corner+.011f*Arch-.334f*MidFace-.057f*Cleft
        -.098f*Tip+.119f*Septum-.101f*Alar+.261f*Dome+.236f*Jaw-.138f*Chin-.051f*(D-8.f)*Oral;
    const float Plane=.174f*Pad-.108f*Low-.36f*Chin-.214f*Mental+.031f*Oral+.114f*Roll+.004f*Corner-.164f*Muzzle
        -Tip*(.218f+.16f*FMath::Max(0.f,P.Y-12.47f))+.151f*Alar-.328f*Bridge
        -.277f*RootPlane+.214f*Buccal-.118f*Crest+.052f*Philtrum;
    // At three quarters a ridge in the inherited scan catches a hard strip
    // of light. Blend toward a rounded cheek section only on exterior skin.
    // The deformation's cofactor below rotates the normals with that surface.
    const float Lateral=A*(1.f-Narrow);
    const float Radius2=Lateral*Lateral;
    const float Height=D-Rise;
    const float Hollow=sstep(2.12f,4.56f,Height)*sstep(9.17f,6.44f,Height);
    const float Soft=sstep(2.18f,4.04f,Lateral)*sstep(7.09f,5.49f,Lateral)
        *sstep(4.09f,8.81f,P.Y)*Hollow;
    const float Section=11.744f-Radius2*(.037f+.00138f*Radius2)
        -.06f*(Height-4.75f)*(Height-4.75f)-(.092f+.007f*Radius2)*(Height-4.75f);
    // Ease the lower lip into the chin, keeping the vermilion and the
    // mouth seam clear of the adjustment even in a three-quarter view.
    const float SubLip=sstep(7.06f,7.88f,Height)*sstep(8.92f,7.93f,Height)
        *sstep(2.42f,1.08f,A)*sstep(10.49f,11.98f,P.Y);
    const float Advance=Plane+.64f*Soft*(Section-P.Y-Plane)+.089f*SubLip;
    return FVector3f(-Narrow*P.X,FaceMask*Advance-.21f*Throat*(1.f-FaceMask),FaceMask*Rise);
}
// The guardian's face ends on the clavicles, overlapping the body at
// heights 160.94–167.16. Use exactly the same deformation on either side.
static FVector3f Offset(const FVector3f& P)
{
    using rift::sstep;
    FVector3f Move=P.Z>=165.52f&&P.Z<=191.24f&&P.Y>=-7.56f?PortraitOffset(P):FVector3f::ZeroVector;
    const float X=FMath::Abs(P.X),Y=P.Y,Z=P.Z;
    if(Z<=130.f||Z>=178.f||X>=32.f)return Move;
    const auto Hill=[](float T,float Mean,float Width){
        return FMath::Exp(-FMath::Square((T-Mean)/Width));
    };
    const float Top=sstep(152.f,166.f,Z)*sstep(178.f,170.f,Z);
    const float Throat=sstep(160.f,168.f,Z)*sstep(178.f,173.f,Z)*sstep(11.f,6.f,X);
    const float Medial=Hill(X,7.8f,6.1f);
    const float Acromion=Hill(X,23.1f,6.95f);
    const float Collar=Hill(Z,162.f+.16f*X,1.08f)*sstep(3.f,10.f,Y)*sstep(19.f,13.f,X);
    const float Pec=Hill(X,8.8f,7.8f)*sstep(130.f,144.f,Z)*sstep(162.f,155.f,Z)*sstep(8.f,14.f,Y);
    const float Groove=Hill(X,0.f,1.25f)*Hill(Z,152.f,7.1f)*sstep(10.f,13.f,Y);
    const float Tendon=Hill(X,1.8f+.333f*(Z-164.f),1.22f)*Throat*sstep(-1.6f,3.8f,Y);
    // Raise the inner trapezius, roll off the acromion, draw in the neck
    // slightly below the angle of the jaw. Keep the pendant above the skin.
    Move.Z+=Top*(1.12f*Medial-.84f*Acromion)*sstep(32.f,27.f,X)+.12f*Collar;
    Move.X-=P.X*(.035f*Throat+.022f*Top*Acromion*sstep(32.f,26.f,X));
    Move.Y+=.19f*Collar+.17f*Tendon+.29f*Pec-.16f*Groove-.21f*Throat*sstep(1.3f,4.7f,Y);
    return Move;
}
static FVector3f Normal(const FVector3f& P,const FVector3f& N)
{
    // Transform the original smooth normal by the cofactor of the full
    // deformation gradient. Evaluated once during mesh setup, per LOD.
    constexpr float H=.022f;
    const auto Column=[&](FVector3f V){return V+(Offset(P+V*H)-Offset(P-V*H))/(2.f*H);};
    const FVector3f X=Column({1,0,0}),Y=Column({0,1,0}),Z=Column({0,0,1});
    const FVector3f Projected=((Y^Z)*N.X+(Z^X)*N.Y+(X^Y)*N.Z).GetSafeNormal();
    // Soften the specular crease left by the scan between the alar wing
    // and the mouth. The inner lip, nostril and silhouette stay untouched.
    using rift::sstep;
    const float D=187.57f-P.Z,A=FMath::Abs(P.X);
    const float Fold=FMath::Abs(A-(1.55f+.49f*(D-4.81f)));
    const float Feather=sstep(4.39f,5.55f,D)*sstep(9.51f,7.44f,D)
        *sstep(1.63f,2.38f,A)*sstep(1.42f,.24f,Fold)*sstep(9.78f,11.61f,P.Y)
        *sstep(.28f,.72f,Projected.Y);
    const float Cheek=sstep(2.41f,4.06f,A)*sstep(8.83f,6.91f,A)
        *sstep(1.34f,3.54f,D)*sstep(10.61f,8.18f,D)*sstep(2.69f,6.51f,P.Y)
        *sstep(-.05f,.30f,Projected.Y);
    if(Feather+Cheek<=0.f)return Projected;
    const FVector3f Patch=FVector3f(P.X*.128f,1.f,-.064f*(D-5.31f)).GetSafeNormal();
    const FVector3f Skin=Projected+(Patch-Projected)*(.54f*Feather);
    // Follow the slope of the rounded cheek, with a gentler turn beneath
    // the cheekbone. Blend out before the chin, lid or rear of the jaw.
    const float Width=P.X*.925f;
    const float Depth=D*.835f-4.75f;
    const float Curve=Width*(.087f+.00446f*Width*Width+.0087f*Depth);
    const float Slope=-.062f-.004f*Width*Width-.084f*Depth;
    const FVector3f Round=FVector3f(Curve,1.f,Slope).GetSafeNormal();
    return (Skin+(Round-Skin)*(.88f*Cheek)).GetSafeNormal();
}

// Renderer snapshots and the mesh component can outlive one another.
// Release the GPU resource only after the last shared reference is gone.
static void Retire(FExternalMorphSet* Set)
{
    ENQUEUE_RENDER_COMMAND(RiftReleaseGuardFit)([Set](FRHICommandListImmediate&)
    {
        Set->MorphBuffers.ReleaseResource();
        delete Set;
    });
}
}

static bool ShapeGuardFit(USkeletalMeshComponent* Face,bool BodyPass=false)
{
    const auto* Data=Face&&Face->GetSkeletalMeshAsset()?
        Face->GetSkeletalMeshAsset()->GetResourceForRendering():nullptr;
    const auto* GPU=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MorphTarget.Mode"));
    if(!IsInGameThread()||!Data||Data->LODRenderData.IsEmpty()||!GPU||GPU->GetInt()==0||
       !FMorphTargetVertexInfoBuffers::IsPlatformShaderSupported(GMaxRHIShaderPlatform))
    {
        UE_LOG(LogTemp,Error,TEXT("Rift guard: boss mesh or GPU morph support unavailable"));
        return false;
    }

    using RiftGuardFit::SetId;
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
            UE_LOG(LogTemp,Warning,TEXT("Rift guard: LOD %d CPU position/normal buffers unavailable"),LOD);
            continue;
        }
        FMorphTargetLODModel Sculpt;
        Sculpt.NumBaseMeshVerts=int32(Count);

        for(uint32 I=0;I<Count;++I)
        {
            const FVector3f P=Positions.VertexPosition(I);
            if(P.Z<130.f||P.Z>191.24f||FMath::Abs(P.X)>32.f)continue;
            const FVector3f Move=RiftGuardFit::Offset(P);
            const FVector4f T=Surface.VertexTangentZ(I);
            const FVector3f N=FVector3f(T.X,T.Y,T.Z).GetSafeNormal();
            const FVector3f Turn=RiftGuardFit::Normal(P,N)-N;
            if(Move.SizeSquared()<.000001f&&Turn.SizeSquared()<.00001f)continue;
            FMorphTargetDelta& Delta=Sculpt.Vertices.AddDefaulted_GetRef();
            Delta.SourceIdx=I;
            Delta.PositionDelta=Move;
            Delta.TangentZDelta=Turn;
        }
        Sculpt.NumVertices=Sculpt.Vertices.Num();
        if(!Sculpt.NumVertices)continue;
        TSharedPtr<FExternalMorphSet> Set(new FExternalMorphSet(),&RiftGuardFit::Retire);
        Set->Name=TEXT("RiftGuardFit");
        const FMorphTargetLODModel* Targets[]={&Sculpt};
        auto& Buffer=Set->MorphBuffers;
        Buffer.InitMorphResourcesStreaming(GMaxRHIShaderPlatform,Model.RenderSections,
            MakeConstArrayView(Targets),int32(Count),12.f);
        if(!Buffer.IsMorphCPUDataValid()||Buffer.GetNumMorphs()!=1||!Buffer.GetNumBatches())
        {
            UE_LOG(LogTemp,Error,TEXT("Rift guard: LOD %d failed to encode %d vertices"),LOD,Sculpt.NumVertices);
            continue;
        }
        Buffer.SetEmptyMorphCPUDataOnInitRHI(false);
        BeginInitResource(&Buffer);
        Face->AddExternalMorphSet(LOD,SetId,Set);
        Face->RefreshExternalMorphTargetWeights(false);
        if(!Face->HasExternalMorphSet(LOD,SetId))continue;
        auto& Weights=Face->GetExternalMorphWeights(LOD);
        auto* Weight=Weights.MorphSets.Find(SetId);
        if(!Weight||Weight->Weights.Num()!=1)
        {
            Face->RemoveExternalMorphSet(LOD,SetId);
            UE_LOG(LogTemp,Error,TEXT("Rift guard: LOD %d external morph weight unavailable"),LOD);
            continue;
        }
        Weight->Weights[0]=1.f;
        Weights.UpdateNumActiveMorphTargets();
        ++Applied;

        UE_LOG(LogTemp,Display,TEXT("Rift guard: %s LOD %d, %d of %u vertices, %u batches"),
            BodyPass?TEXT("torso"):TEXT("boss"),LOD,Sculpt.NumVertices,Count,Buffer.GetNumBatches());
    }
    if(!Applied)UE_LOG(LogTemp,Warning,TEXT("Rift guard: using fallback joint fit"));
    return Applied>0;
}

// Bind-space shaping of the two cast members, in cm. Retain the UE rig,
// animations, control rig neutral and actual eye centres. Use one private
// inverse skin bind per component. No DNA asset is edited or duplicated.
static void FitPortrait(USkeletalMeshComponent* Face,bool Rival)
{
    const FReferenceSkeleton& R=Face->GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 L=R.FindBoneIndex(TEXT("FACIAL_L_Eye")), Right=R.FindBoneIndex(TEXT("FACIAL_R_Eye"));
    if(L<0 || Right<0)return;
    const auto& Raw=R.GetRawRefBonePose();
    Face->SetRefPoseOverride(Raw);
    const auto& Ref=Face->GetRefPoseOverride();
    if(!Ref.IsValid()||Ref->RefBasesInvMatrix.Num()!=Raw.Num())return;
    TArray<FMatrix44f>& Matrices=Ref->RefBasesInvMatrix;
    const FVector3f Eyes=(Matrices[L].Inverse().GetOrigin()+Matrices[Right].Inverse().GetOrigin())*.5f;
    if(Eyes.Z<130.f || Eyes.Z>215.f)return;
    // Only the guard uses this mesh. Keep the original joint fitting
    // path as a fallback on builds without CPU-readable morph buffers.
    if(Rival&&FMath::Abs(Eyes.Z-187.57f)<.25f&&ShapeGuardFit(Face))
    {
        UE_LOG(LogTemp,Display,TEXT("Rift likeness Boss fitted=1 surface morph eye=%.3f"),Eyes.Z);
        return;
    }
    int32 Changed=0;
    for(int32 I=0;I<Matrices.Num();I++)
    {
        const FString Name=R.GetBoneName(I).ToString();
        if(!Rival && !RiftManny::Active() && FitTrapezius(Name,Matrices[I]))continue;
        const bool Skull=Name==TEXT("head");
        const bool Throat=Name.Contains(TEXT("Neck"))||Name.StartsWith(TEXT("neck_"));
        if(!Name.StartsWith(TEXT("FACIAL_")) && !(!Rival&&(Skull||Throat)))continue;
        if((Rival&&Throat)||Name.Contains(TEXT("Adams"))||Name.Contains(TEXT("Hair")))continue;
        const FVector3f Center=Matrices[I].Inverse().GetOrigin();
        const float Down=Eyes.Z-Center.Z;
        const float Side=FMath::Abs(Center.X);
        if(!Rival)
        {
            // Design in centimetres about the eye axis. The corner of the eye
            // travels with both lids. Never move a cornea away from its pivot.
            using rift::sstep;
            const float Front=sstep(-2.f,6.6f,Center.Y);
            const float Mask=Front*sstep(15.1f,11.3f,Down);
            const float Chin=sstep(2.f,10.f,Down);
            const float Outer=sstep(4.32f,6.47f,Side);
            const float JawEdge=sstep(2.61f,5.63f,Side)*sstep(1.38f,7.23f,Down);
            const float Bridge=sstep(.3f,4.14f,Down)*sstep(7.5f,4.95f,Down)*sstep(2.58f,.81f,Side);
            const float Mouth=sstep(5.52f,7.34f,Down)*sstep(10.f,8.52f,Down);
            const float Pads=sstep(.6f,2.6f,Down)*sstep(10.3f,4.6f,Down)
                *sstep(1.3f,4.8f,Side)*sstep(7.9f,4.5f,Side);
            const float Rim=sstep(1.36f,.56f,FMath::Abs(Down))*sstep(1.12f,2.f,Side)*sstep(5.66f,4.77f,Side);
            const float Temple=sstep(2.05f,4.25f,Down)*sstep(12.4f,9.25f,Down)*sstep(-4.3f,2.9f,Center.Y);
            const float Brow=sstep(.69f,1.42f,-Down)*sstep(3.28f,2.28f,-Down);
            float Width=1.f-Outer*(.024f+.049f*sstep(-.19f,3.8f,Down))*sstep(-1.6f,6.3f,Center.Y)
                -.065f*JawEdge*Temple-Mask*(.145f*Chin+.039f*Bridge-.098f*Mouth*sstep(3.42f,2.22f,Side));
            const float Shift=Mask*Rim*(Side-3.39f)*.176f;
            float Lateral=FMath::Sign(Center.X)*Shift;
            float Up=Mask*(Down*.057f*sstep(2.1f,5.1f,Down)-.938f*Bridge
                -.297f*Mouth*sstep(1.5f,2.42f,Side)*sstep(3.63f,3.01f,Side)
                +Mouth*(-.013f*sstep(.98f,.15f,Side)+.128f*FMath::Exp(-FMath::Square((Side-.78f)/.44f)))
                -Brow*(.56f-.25f*sstep(2.74f,5.35f,Side))
                +Rim*((Side-3.32f)*.111f-.071f-.212f*sstep(.06f,.54f,Down)));
            float Out=Mask*(.252f*Pads-.282f*Bridge-.113f*Chin);
            // Work in the actor's neutral rig. The inner lip anchors control
            // closure, so only move the exposed roll below those anchors.
            const float Roll=sstep(7.74f,8.52f,Down)*sstep(10.03f,9.12f,Down)*sstep(2.18f,.43f,Side);
            const float Border=sstep(5.96f,6.9f,Down)*sstep(7.54f,6.96f,Down);
            const float Peak=FMath::Exp(-FMath::Square((Side-1.08f)/.51f));
            const float Wing=sstep(3.f,4.27f,Down)*sstep(5.19f,4.68f,Down)*sstep(.36f,.91f,Side)*sstep(1.73f,1.14f,Side);
            const float Canine=Mouth*sstep(1.28f,2.1f,Side)*sstep(3.1f,2.46f,Side);
            Up+=Mask*(-.092f*Roll+.048f*Border*Peak-.089f*Canine+.103f*Wing);
            Out+=Mask*(.081f*Roll-.087f*Border*sstep(2.27f,1.29f,Side)
                       +.077f*Canine-.109f*Bridge+.044f*Wing);
            Width+=Mask*(.023f*Wing-.025f*Canine+.019f*Roll);
            // Give the malar plane a little more breadth above the jaw,
            // keeping the outer canthus, mouth and chin in place.
            const float Cheek=sstep(3.35f,5.46f,Side)*sstep(.46f,2.4f,Down)*
                sstep(7.43f,4.27f,Down)*sstep(-.88f,5.24f,Center.Y);
            Width+=.026f*Cheek;
            Out+=.071f*Cheek;
            // The nasal falloff compresses the upper lip immediately below
            // the philtrum. Ease the transition from LipUpper1 to LipUpper2,
            // leaving LipUpper3 and its opposing contact row at equal height.
            if(Name.Contains(TEXT("Lip")))
            {
                if(Name.Contains(TEXT("LipUpper")))
                {
                    const float Philtrum=sstep(5.85f,6.18f,Down)*sstep(6.96f,6.36f,Down);
                    const float UpperRoll=sstep(6.44f,6.97f,Down)*sstep(7.51f,7.15f,Down);
                    const float LipCentre=sstep(1.93f,.55f,Side);
                    Up+=.237f*Philtrum*LipCentre;
                    Up-=UpperRoll*(.033f+.065f*FMath::Exp(-FMath::Square((Side-.91f)/.47f)))
                        *sstep(2.07f,.95f,Side);
                    Out+=LipCentre*(.103f*Philtrum-.083f*UpperRoll)*sstep(10.47f,11.51f,Center.Y);
                }
                // Translate the seam together, then set the exposed lower
                // roll behind the upper lip. Feather the corners into the cheek.
                Out-=.093f*sstep(5.85f,6.86f,Down)*sstep(9.99f,8.65f,Down)*sstep(2.94f,1.52f,Side);
                Out-=.155f*sstep(6.8f,7.46f,Down)*sstep(9.2f,8.35f,Down)*sstep(2.89f,1.31f,Side);
                if(Name.Contains(TEXT("LipLower")))
                    Out-=.106f*sstep(7.72f,8.20f,Down)*sstep(9.18f,8.48f,Down)
                        *sstep(2.61f,1.03f,Side)*sstep(10.34f,11.23f,Center.Y);
                Width+=.047f*sstep(1.06f,2.4f,Side)*sstep(3.2f,2.8f,Side)
                    *sstep(6.25f,7.21f,Down)*sstep(9.f,8.21f,Down);
                Up+=.051f*sstep(1.54f,2.4f,Side)*sstep(3.1f,2.66f,Side)
                    *sstep(6.51f,7.29f,Down)*sstep(8.67f,7.9f,Down);
                // Move both sides of the contact line together. The corners
                // stay level and the existing lower-lip roll remains intact.
                Up-=.077f*sstep(6.75f,7.23f,Down)*sstep(8.61f,8.05f,Down)
                    *sstep(2.19f,1.31f,Side);
            }
            // Blend the buccal pad down from the existing cheek plane.
            // Avoid widening the lateral silhouette, eye socket or temple.
            const float Buccal=sstep(2.85f,4.55f,Side)*sstep(7.5f,5.15f,Side)
                *sstep(3.2f,5.65f,Down)*sstep(10.f,7.53f,Down)*sstep(2.8f,6.6f,Center.Y);
            Out+=.26f*Buccal;
            Width+=.026f*Buccal;
            // Spread lateral compression across the overlapping pads.
            // Pulling L4 in along with L3 folds the skin in front of the
            // masseter when the camera looks down across the cheek.
            if(Name.EndsWith(TEXT("_CheekL4"))) { Width+=.113f; Out+=.185f; }
            else if(Name.EndsWith(TEXT("_CheekL3"))) { Width-=.040f; Out+=.102f; }
            else if(Name.EndsWith(TEXT("_CheekL2"))) { Width+=.045f; Out+=.100f; }
            else if(Name.EndsWith(TEXT("_CheekL1"))) { Width-=.060f; Out+=.023f; }
            else if(Name.EndsWith(TEXT("_NasolabialB4"))) { Width-=.014f; Out-=.04f; }
            else if(Name.EndsWith(TEXT("_Masseter"))) Out+=.065f;
            // Taper only below the full part of the cheek. Use the same
            // gradient across the jaw and masseter to avoid a new hollow.
            Width-=.038f*sstep(4.29f,8.3f,Down)*sstep(12.51f,10.6f,Down)*
                sstep(1.91f,4.52f,Side)*sstep(-.86f,4.27f,Center.Y);
            Width-=.041f*sstep(5.65f,8.97f,Down)*sstep(12.33f,10.31f,Down)*
                sstep(1.97f,3.8f,Side)*sstep(-.44f,3.65f,Center.Y);
            // Keep the eye span and the lip seal. Restore breadth only at
            // the turn of the cheek, fading into the lower jaw.
            const float LowerSide=sstep(2.40f,4.70f,Side)*sstep(2.38f,4.96f,Down)*
                sstep(7.7f,5.29f,Down)*sstep(-3.2f,3.54f,Center.Y);
            Width+=.026f*LowerSide;
            // Set the chin back gradually from the labiomental fold without
            // translating the jaw pivot or changing the height of the chin.
            Out-=.394f*Mask*sstep(8.22f,10.03f,Down)*sstep(4.78f,1.75f,Side);
            // The broad Nose joint also weights the base of the septum.
            // Retract the tip on the small influences, leaving the root
            // and the area directly above the upper lip anchored.
            float Aperture=0.f;
            if(Name.Contains(TEXT("NoseTip")))
            {
                const float K=Name.EndsWith(TEXT("Tip1"))?.48f:1.f;
                Out-=.362f*K;
                Up+=.024f*K;
                Width-=.093f*K;
            }
            else if(Name==TEXT("FACIAL_C_Nose"))Out-=.062f;
            else if(Name.EndsWith(TEXT("NoseL1")))Out-=.098f;
            else if(Name.Contains(TEXT("Nostril")))
            {
                const bool Inner=Name.EndsWith(TEXT("Nostril6"))||Name.EndsWith(TEXT("Nostril9"));
                const float K=sstep(2.84f,3.8f,Down)*sstep(5.35f,4.52f,Down);
                Out-=K*(Inner?.186f:.124f);
                Width-=K*(Inner?.065f:.031f);
                const bool RimTop=Name.EndsWith(TEXT("Nostril7"))||Name.EndsWith(TEXT("Nostril10"));
                Up-=K*(RimTop?.213f:Inner?.117f:.072f);
                if(Name.EndsWith(TEXT("Nostril12"))||Name.EndsWith(TEXT("Nostril11")))
                    Up+=.055f;
                // Compress both sides of the opening around a shared pivot in
                // neutral head space. A local scale about each tiny joint would
                // keep the rounded arch, with a kink at each skin influence.
                if(Name.Contains(TEXT("NostrilThickness"))||Name.EndsWith(TEXT("Nostril"))||
                   Name.EndsWith(TEXT("Nostril9"))||Name.EndsWith(TEXT("Nostril10"))||
                   Name.EndsWith(TEXT("Nostril11"))||Name.EndsWith(TEXT("Nostril12")))
                    Aperture=1.f;
                else if(Name.EndsWith(TEXT("Nostril7"))||Name.EndsWith(TEXT("Nostril8")))
                    Aperture=.52f;
                else if(Name.EndsWith(TEXT("Nostril6"))||Name.EndsWith(TEXT("Nostril13")))
                    Aperture=.24f;
            }
            if(Skull||Throat){
                Width=Skull?.914f:1.f-.141f*sstep(18.9f,13.42f,Down);
                // A slight resting offset of the neck below the fixed head.
                Lateral=Throat?-.387f*sstep(19.f,15.f,Down):0.f;
                Up=Out=0;
                // Fill the low V of the throat. The anterior B-row blends
                // out just before the clavicles and never weights the jaw.
                if(Name.EndsWith(TEXT("_NeckB3"))||Name.EndsWith(TEXT("_NeckB2")))
                {
                    Out=.84f;
                    Up=.87f;
                }
                else if(Name.EndsWith(TEXT("_NeckB4"))||Name.EndsWith(TEXT("_NeckB5")))
                {
                    Out=.33f;
                    Up=.32f;
                }
            }
            if(Name.EndsWith(TEXT("_Eye")))continue;
            if(Name.Contains(TEXT("Ear")))
            {
                // Roll the projecting helix toward the hairline, pivot
                // at the root rather than shrinking the whole head.
                FMatrix44f Fold=FMatrix44f::Identity;
                const float Sign=FMath::Sign(Center.X);
                Fold.M[0][0]=.81f;
                Fold.M[3][0]=Sign*6.28f*.19f;
                Fold.M[0][1]=-.15f*Sign;
                Fold.M[3][1]=.15f*6.28f;
                Matrices[I]=Fold*Matrices[I];++Changed;
                continue;
            }
            // Taper the underside of the mandible into the throat. Keep the
            // front of the chin, the occlusion line and the hinge in place.
            if(Name.Contains(TEXT("UnderChin"))||Name.Contains(TEXT("Jawline")))
            {
                const float Return=sstep(10.03f,12.58f,Down)*sstep(5.36f,2.4f,Side);
                Up+=.41f*Return;
                Out-=.214f*Return;
                // A less square rear corner at the junction with the ear.
                Width-=.046f*sstep(2.4f,5.1f,Side)*sstep(5.3f,8.5f,Down);
            }
            FMatrix44f Fit=FMatrix44f::Identity;
            Fit.M[0][0]=Width;
            Fit.M[3][0]=Lateral;
            Fit.M[3][1]=Out;
            Fit.M[3][2]=Up;
            if(Throat)
            {
                // Widen toward the shoulders without flaring the hinge.
                const float Flare=.342f*FMath::Sign(Center.X)*sstep(1.7f,5.4f,Side)
                    *sstep(154.f,159.4f,Center.Z);
                Fit.M[2][0]-=Flare;
                Fit.M[3][0]+=Flare*(Eyes.Z-10.52f);
            }
            // Roll the surface into the return under the mouth. The
            // translation keeps each influence centred about its own pivot.
            float Bend=0.f;
            if(Name.EndsWith(TEXT("_Jawline3")))Bend=.12f;
            else if(Name.EndsWith(TEXT("_Jawline4")))Bend=.27f;
            else if(Name.EndsWith(TEXT("_UnderChin5")))Bend=.22f;
            else if(Name.EndsWith(TEXT("_ChinS2")))Bend=.11f;
            const float Slope=FMath::Sign(Center.X)*Bend;
            Fit.M[0][1]+=Slope;
            Fit.M[3][1]-=Slope*Center.X;
            if(Aperture>0.f)
            {
                const float Squeeze=.348f*Aperture,Slant=.182f*Aperture;
                Fit.M[2][2]-=Squeeze;
                Fit.M[0][2]=FMath::Sign(Center.X)*Slant;
                Fit.M[3][2]+=Squeeze*(Eyes.Z-4.526f)-Slant*1.10f;
            }
            Matrices[I]=Fit*Matrices[I];++Changed;
            continue;
        }
        // Keep ear roots and the neck seam in their authored positions.
        // Lip centres are 7.6 / 8.2 cm below the eye axis on these meshes.
        const float Area=rift::sstep(-.4f,5.6f,Center.Y)*rift::sstep(16.6f,12.7f,Down);
        const float Jaw=rift::sstep(1.7f,9.75f,Down);
        const float Nose=rift::sstep(2.4f,.42f,Side)*rift::sstep(.3f,3.8f,Down)*rift::sstep(6.7f,4.6f,Down);
        const float Corner=rift::sstep(1.2f,2.95f,Side)*rift::sstep(4.7f,3.f,Side)
            *rift::sstep(5.3f,7.1f,Down)*rift::sstep(10.f,8.52f,Down);
        const float Stretch=rift::sstep(1.21f,4.2f,Down)*rift::sstep(12.9f,8.4f,Down);
        const float Taper=rift::sstep(5.2f,10.7f,Down)*rift::sstep(2.f,4.6f,Side)
            *rift::sstep(-3.2f,3.8f,Center.Y)*rift::sstep(14.7f,11.44f,Down);
        const float Sx=1-Taper*.202f-Area*(Jaw*.186f+Nose*.072f
            +Stretch*rift::sstep(3.1f,1.9f,Side)*.069f);
        const float Sz=1-Area*rift::sstep(.72f,4.65f,Down)*.199f;
        const float Arch=rift::sstep(.95f,1.81f,-Down)*rift::sstep(3.63f,2.44f,-Down)
            *rift::sstep(4.41f,1.2f,Side);
        const float Raise=Area*(Corner*.412f-Arch*.08f+Nose*.394f);
        const float Soft=Area*(Nose*.345f+Jaw*.124f);
        if(Sx==1.f && Sz==1.f && Raise==0.f && Soft==0.f)continue;
        // A smooth field across neighbouring influences avoids stepped lip
        // motion. Keep the nose tip behind its old projection in profile.
        FMatrix44f Shape=FMatrix44f::Identity;
        Shape.M[0][0]=Sx;
        Shape.M[2][2]=Sz;
        Shape.M[3][2]=Eyes.Z*(1.f-Sz)+Raise;
        Shape.M[3][1]=-Soft;
        Matrices[I]=Shape*Matrices[I];++Changed;
    }
    UE_LOG(LogTemp,Display,TEXT("Rift likeness %s fitted=%d eye=%.3f"),Rival?TEXT("Boss"):TEXT("Hero"),Changed,Eyes.Z);
}
