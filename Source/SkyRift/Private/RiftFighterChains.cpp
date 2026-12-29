#include "RiftFighterChains.h"

#include "AnimNodes/AnimNode_CopyPoseFromMesh.h"
#include "Animation/AnimInstanceProxy.h"
#include "BonePose.h"
#include "ReferenceSkeleton.h"
#include "RiftFighterChainSolver.h"
#include "RiftSpace.h"
#if !UE_BUILD_SHIPPING
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

namespace
{
rift::V DuelMetres(const FVector& P)
{
    return {float(P.Y*.01),float(P.Z*.01),float(-P.X*.01)};
}

rift::chain::Fabric FabricFor(const FString& Name)
{
    using namespace rift::chain;
    if(Name.Contains(TEXT("hair")) || Name.Contains(TEXT("lock")) || Name.StartsWith(TEXT("dyn_tail_")))
        return Hair;
    if(Name.Contains(TEXT("sleeve"))) return Sleeve;
    // look.py orders the skirt around the waist. The two longer overlapping back
    // leaves and the cape need more travel than the split front.
    if(Name.Contains(TEXT("cape"))) return Cape;
    if(Name.StartsWith(TEXT("dyn_panel_01_")) ||
       Name.StartsWith(TEXT("dyn_panel_02_"))) return Train;
    if(Name.Contains(TEXT("robe")) || Name.Contains(TEXT("panel")) ||
       Name.Contains(TEXT("skirt")) || Name.Contains(TEXT("coat"))) return Panel;
    return Ribbon;
}

struct FRiftStrand
{
    FString Stem;
    TArray<FCompactPoseBoneIndex> Bones;
    bool bTail = false;
    bool bPanel = false;
    bool bBehind = false;
    FVector FlightWind = FVector::ZeroVector;
    FVector TipLocal = FVector::ZeroVector;
    rift::chain::Strand Simulation;
};

struct FRiftCapsuleBones
{
    FCompactPoseBoneIndex A,B;
    bool bSkull;
};

struct FRiftChainNode final : FAnimNode_CopyPoseFromMesh
{
    TArray<FRiftStrand> Strands;
    TArray<FRiftCapsuleBones> CapsuleBones;
    TArray<rift::chain::Capsule> Capsules;
    float Delta = 0.f;
    float TailRelease = 0.f;
    float Pressure = 0.f;
    FCompactPoseBoneIndex Spine{INDEX_NONE};
    FVector BackLocal = FVector::ZeroVector;
    bool bTailored=false, bGuardFit=false, bAscended=false;
    int32 AuditFrame=-1;
    bool bFaceBoundHair = false;
    bool bReset = true;
    bool bBound = false;
    uint16 Serial = 0;
    FTransform Previous = FTransform::Identity;
#if !UE_BUILD_SHIPPING
    FString ReviewMesh;
    float ReviewClock = 0.f;
#endif

    FRiftChainNode()
    {
        bUseAttachedParent = true;
        bUseMeshPose = true;
    }

    virtual bool NeedsDynamicReset() const override { return true; }
    virtual void ResetDynamics(ETeleportType) override { bReset = true; }
    virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override
    {
        FAnimNode_CopyPoseFromMesh::Initialize_AnyThread(Context);
        bBound = false;
    }

    void Bind(const FBoneContainer& Required)
    {
        Strands.Reset();
        CapsuleBones.Reset();
        Capsules.Reset();
        Serial = Required.GetSerialNumber();
        bReset = true;
        const FReferenceSkeleton& Ref = Required.GetReferenceSkeleton();
        // Follow parentage and dyn_<group>_<chain> stems. A seal hanging from a tail
        // starts its own chain, even if FBX orders it before the tail's next segment.
        TMap<int32,int32> StrandByBone;
        for(int32 I=0; I<Required.GetCompactPoseNumBones(); ++I)
        {
            const FCompactPoseBoneIndex Bone(I);
            const FString Name = Ref.GetBoneName(Required.MakeMeshPoseIndex(Bone).GetInt()).ToString();
            if(!Name.StartsWith(TEXT("dyn_"))) continue;
            int32 Separator;
            const FString Stem = Name.FindLastChar(TEXT('_'),Separator) ? Name.Left(Separator) : Name;
            const auto Parent = Required.GetParentBoneIndex(Bone);
            const int32* ParentId = StrandByBone.Find(Parent.GetInt());
            int32 Id;
            if(ParentId && Strands[*ParentId].Stem==Stem && Strands[*ParentId].Bones.Last()==Parent)
            {
                Id = *ParentId;
            }
            else
            {
                Id = Strands.AddDefaulted();
                Strands[Id].Stem = Stem;
                Strands[Id].Simulation.fabric = FabricFor(Name);
            }
            Strands[Id].Bones.Add(Bone);
            StrandByBone.Add(I,Id);
        }
        if(!bBound)
            UE_LOG(LogTemp,Display,TEXT("Rift outfit bound %d dyn_ bones in %d strands"),StrandByBone.Num(),Strands.Num());
        bBound = true;
        if(Strands.IsEmpty()) return;

        TArray<FTransform> BindPose;
        Ref.GetBoneAbsoluteTransforms(BindPose);
        // Same anatomical scale and torso / leg radii as Tools/cast/look.py::Cut.save.
        // Infer them from the imported bind pose so the garment needs no loose JSON at runtime.
        const int32 Neck = Ref.FindBoneIndex(TEXT("neck_01"));
        const float Build = Neck!=INDEX_NONE
            ? FMath::Clamp(float(BindPose[Neck].GetLocation().Z/144.25),.85f,1.30f) : 1.f;
        const int32 Back = Ref.FindBoneIndex(TEXT("spine_05"));
        Spine = Required.MakeCompactPoseIndex(FMeshPoseBoneIndex(Back));
        // Hero costume FBX: outer yoke reaches 22.3 cm behind the component
        // origin. Leave the thickness of the cards and ring outside it.
        if(Back!=INDEX_NONE)
            BackLocal = BindPose[Back].InverseTransformVectorNoScale(FVector(0.,-23.7*Build,0.));
        // FBX omits end markers. Measure the DCC's primary axis from the actual
        // joints so a curved tip still follows its own authored orientation.
        FVector AxisSum = FVector::ZeroVector;
        int32 Samples = 0;
        for(const FRiftStrand& Strand : Strands)
        {
            for(int32 I=1; I<Strand.Bones.Num(); ++I)
            {
                const FTransform& A = BindPose[Required.MakeMeshPoseIndex(Strand.Bones[I-1]).GetInt()];
                const FTransform& B = BindPose[Required.MakeMeshPoseIndex(Strand.Bones[I]).GetInt()];
                AxisSum += A.InverseTransformPosition(B.GetLocation()).GetSafeNormal();
                ++Samples;
            }
        }
        const bool bSharedAxis = Samples>0 && AxisSum.Size()>.97*Samples;
        for(FRiftStrand& Strand : Strands)
        {
            Strand.bTail = Strand.Stem.StartsWith(TEXT("dyn_tail_"));
            Strand.bPanel = Strand.Stem.StartsWith(TEXT("dyn_panel_")) ||
                            Strand.Stem.StartsWith(TEXT("dyn_cape_"));
            Strand.bBehind = Strand.bTail || Strand.Stem.StartsWith(TEXT("dyn_seal_"));
            // The front layers clear the knees to their own side. The longer
            // rear leaves, sash and tail catch the slipstream progressively.
            const FVector Start = BindPose[Required.MakeMeshPoseIndex(Strand.Bones[0]).GetInt()].GetLocation();
            const double Side = Start.X<0 ? -1. : 1.;
            if(Strand.bPanel)
                Strand.FlightWind = Start.Y>0 ? FVector(5.3*Side-.85,-6.5,1.) :
                    FVector(2.15*Side-.55,-6.75+.55*Side,.5);
            else if(Strand.bTail)
                Strand.FlightWind = FVector(3.8,-6.2,.3);
            else if(Strand.bBehind)
                Strand.FlightWind = FVector(3.2*Side,-4.2,1.5);
            else if(Strand.Stem.StartsWith(TEXT("dyn_sash_")))
                Strand.FlightWind = FVector(4.25*Side+.4,-7.-.6*Side,1.2);
            if(Strand.bTail && Strand.Bones.Num()>1)
            {
                // Keep the wrap inside the guan rigid even in card mode. A horizontal
                // first link means the high knot also passes over the rim before falling.
                const FVector Next = BindPose[Required.MakeMeshPoseIndex(Strand.Bones[1]).GetInt()].GetLocation();
                const int32 Pinned = Strand.Bones.Num()>2 && FMath::Abs(Next.Z-Start.Z)<.25*(Next-Start).Size() ? 2 : 1;
                Strand.Bones.RemoveAt(0,Pinned);
            }
            Strand.Simulation.points.resize(Strand.Bones.Num());
            const FTransform& Tip = BindPose[Required.MakeMeshPoseIndex(Strand.Bones.Last()).GetInt()];
            // The one-link jade pendant in armor.py hangs ~19 cm before body scaling.
            const double Drop = Strand.Stem.StartsWith(TEXT("dyn_tally_")) ? 19.*Build : 12.;
            const FVector Extension = Strand.Bones.Num()>1
                ? Tip.GetLocation()-BindPose[Required.MakeMeshPoseIndex(Strand.Bones.Last(1)).GetInt()].GetLocation()
                : FVector(0,0,-Drop);
            Strand.TipLocal = Tip.InverseTransformVector(Extension);
            if(bSharedAxis) Strand.TipLocal = AxisSum.GetSafeNormal()*Strand.TipLocal.Size();
        }

        auto Add = [&](FName Start,FName End,float Radius,bool bSkull=false)
        {
            const auto A = Required.MakeCompactPoseIndex(FMeshPoseBoneIndex(Ref.FindBoneIndex(Start)));
            const auto B = Required.MakeCompactPoseIndex(FMeshPoseBoneIndex(Ref.FindBoneIndex(End)));
            if(A==INDEX_NONE || B==INDEX_NONE) return;
            CapsuleBones.Add(FRiftCapsuleBones{A,B,bSkull});
            Capsules.AddDefaulted_GetRef().radius = bSkull ? Radius : Radius*Build;
        };
        Add(TEXT("pelvis"),TEXT("spine_03"),.12f);
        Add(TEXT("spine_03"),TEXT("spine_05"),.13f);
        Add(TEXT("upperarm_l"),TEXT("upperarm_r"),.071f);
        Add(TEXT("neck_01"),TEXT("head"),.06f);
        Add(TEXT("neck_02"),TEXT("head"),.098f,true);
        Add(TEXT("thigh_l"),TEXT("calf_l"),.09f);
        Add(TEXT("thigh_r"),TEXT("calf_r"),.09f);
        Add(TEXT("calf_l"),TEXT("foot_l"),.06f);
        Add(TEXT("calf_r"),TEXT("foot_r"),.06f);
        Add(TEXT("upperarm_l"),TEXT("lowerarm_l"),.056f);
        Add(TEXT("upperarm_r"),TEXT("lowerarm_r"),.056f);
        Add(TEXT("lowerarm_l"),TEXT("hand_l"),.043f);
        Add(TEXT("lowerarm_r"),TEXT("hand_r"),.043f);
    }

    virtual void Evaluate_AnyThread(FPoseContext& Output) override
    {
        FAnimNode_CopyPoseFromMesh::Evaluate_AnyThread(Output);
        const FBoneContainer& Required = Output.Pose.GetBoneContainer();
        if(!bBound || Serial!=Required.GetSerialNumber()) Bind(Required);
        if(Strands.IsEmpty()) return;

        const FTransform& World = Output.AnimInstanceProxy->GetComponentTransform();
        bReset |= FVector::DistSquared(World.GetLocation(), Previous.GetLocation()) > 180.*180. ||
                  World.GetRotation().AngularDistance(Previous.GetRotation()) > 1.8;
        FCSPose<FCompactPose> Source;
        Source.InitPose(Output.Pose);
        auto Joint = [&](FCompactPoseBoneIndex Bone)
        {
            return DuelMetres(World.TransformPosition(Source.GetComponentSpaceTransform(Bone).GetLocation()));
        };
        for(int32 I=0; I<Capsules.Num(); ++I)
        {
            const FRiftCapsuleBones& Bones = CapsuleBones[I];
            auto& C = Capsules[I];
            C.oldA = C.a;
            C.oldB = C.b;
            C.a = Joint(Bones.A);
            C.b = Joint(Bones.B);
            if(Bones.bSkull)
            {
                C.a = C.b + rift::unit(C.b-C.a)*.055f;
                C.b = C.a;
            }
        }
        // Resetting the solver alone is insufficient here: capsule projection and
        // gravity can still pull the rings away from the face-projected groom.
        // CopyPose leaves unmapped bones at local bind, including the complete tail.
        // On return to cards, discard stale velocities and ease out of that exact pose.
        TailRelease = bFaceBoundHair ? 0.f : FMath::Min(.15f,TailRelease+Delta);
        rift::chain::Stream Back;
        if(Spine!=INDEX_NONE)
        {
            const FVector Axis = Source.GetComponentSpaceTransform(Spine).TransformVectorNoScale(BackLocal);
            const rift::V Offset = DuelMetres(World.TransformVectorNoScale(Axis));
            Back.normal = rift::unit(Offset);
            Back.surface = Joint(Spine)+Offset;
        }
        for(FRiftStrand& Strand : Strands)
        {
            if(Strand.bTail && bFaceBoundHair)
            {
                Strand.Simulation.ready = false;
                continue;
            }
            const auto& Bones = Strand.Bones;
            auto& Points = Strand.Simulation.points;
            const FTransform& End = Source.GetComponentSpaceTransform(Bones.Last());
            for(int32 I=0; I<Bones.Num()-1; ++I) Points[I].target = Joint(Bones[I+1]);
            Points.back().target = DuelMetres(World.TransformPosition(End.TransformPosition(Strand.TipLocal)));
            rift::V Root = Joint(Bones[0]);
            const auto Parent = Required.GetParentBoneIndex(Bones[0]);
            const rift::V Outward = Strand.bPanel && Parent!=INDEX_NONE
                ? rift::unit(rift::flat(Root-Joint(Parent))) : rift::V{};
            rift::chain::Stream Stream = Strand.bBehind ? Back : rift::chain::Stream{};
            if(Pressure>0.f)
            {
                Stream.wind = DuelMetres(World.TransformVectorNoScale(Strand.FlightWind))*(100.f*Pressure);
                Stream.waist = Strand.bPanel ? FMath::Min(1.f,Pressure) : 0.f;
            }
            const bool Skirt=bGuardFit&&Strand.Stem.StartsWith(TEXT("dyn_panel_"));
            Stream.hem=Skirt;
            Stream.extended=Skirt || (bTailored && (Strand.bPanel || Strand.Stem.StartsWith(TEXT("dyn_sash_"))));
            // Seat the sewn top underneath the wider folded sash. Move all
            // reference targets equally so the seam does not stretch link 0.
            // Keep the split front leaves apart. The upper seam stays under
            // the girdle. The lower part streams aft as the guard takes off.
            const bool FrontLeaf=Skirt&&(Strand.Stem.StartsWith(TEXT("dyn_panel_00"))||
                Strand.Stem.StartsWith(TEXT("dyn_panel_03")));
            const auto Shift=bTailored && Strand.bPanel ? Outward*.018f : Skirt ? Outward*.014f : rift::V{};
            TArray<rift::V,TInlineAllocator<8>> FlatCut;
            if(FrontLeaf)
            {
                rift::V CutBase=Root,Next=Root,LastOffset{};
                const double Sign=Strand.Stem.StartsWith(TEXT("dyn_panel_00"))?1.:-1.;
                int32 Link=0;
                for(auto& Pt:Points)
                {
                    const double U=double(++Link)/Points.size();
                    const double Sweep=FMath::Sin(U*1.52);
                    const double Lift=bAscended?1.:0.;
                    const FVector Spread(Sign*(32.+10.*Lift)*Sweep,
                        10.9*FMath::Sin(U*3.4)-(17.+Lift*27.)*U*U,U*U*(7.+Lift*12.));
                    const auto SpreadCS=DuelMetres(World.TransformVectorNoScale(Spread));
                    const auto Cut=Pt.target-CutBase;
                    FlatCut.Add(Cut);
                    CutBase=Pt.target;
                    Next+=rift::unit(Cut+SpreadCS-LastOffset)*rift::len(Cut);
                    LastOffset=SpreadCS;
                    Pt.target=Next;
                }
            }
            Root+=Shift;
            for(auto& Pt:Points)Pt.target+=Shift;
            Strand.Simulation.solve(Root, {Capsules.GetData(),size_t(Capsules.Num())}, Delta, bReset, Outward, Stream);

#if !UE_BUILD_SHIPPING
            if(Stream.extended && AuditFrame>=0 && AuditFrame<368)
            {
                rift::V Start=Root;
                float Gap=1.f,Ground=1.f;
                int32 Count=0,Index=-1,Link=0,Worst=-1;
                for(const auto& P:Points)
                {
                    for(int32 Part=1;Part<=6;++Part)
                    {
                        const auto Sample=rift::mix(Start,P.p,Part/6.f);
                        Ground=FMath::Min(Ground,Sample.y);
                        for(int32 I=0;I<Capsules.Num();++I)
                        {
                            const auto& C=Capsules[I];
                            const auto AB=C.b-C.a;
                            const auto Nearest=C.a+AB*rift::sat(rift::dot(Sample-C.a,AB)/FMath::Max(1.e-9f,rift::dot(AB,AB)));
                            const float D=rift::len(Sample-Nearest)-C.radius;
                            if(D<Gap){Gap=D;Index=I;Worst=Link;}
                            ++Count;
                        }
                    }
                    Start=P.p;++Link;
                }
                UE_LOG(LogTemp,Display,TEXT("Rift drape f=%d part=%s samples=%d cm=%.3f bone=%d link=%d floor=%.3f"),
                    AuditFrame,*Strand.Stem,Count,Gap*100.f,Index,Worst,Ground*100.f);
            }
#endif
            FTransform ParentCS = Parent==INDEX_NONE ? FTransform::Identity : Source.GetComponentSpaceTransform(Parent);
            if((bTailored && Strand.bPanel)||Skirt)
            {
                const auto Offset=World.InverseTransformVector(RiftSpace::World(Shift));
                Output.Pose[Bones[0]].AddToTranslation(ParentCS.InverseTransformVector(Offset));
            }
            rift::V Rest=Root, Solved=Root;
            for(int32 I=0; I<Bones.Num(); ++I)
            {
                // The cloth is cut in bind space. Measuring the new swing from
                // the flared target would subtract the entire opening again.
                const FVector From = RiftSpace::World(FrontLeaf?FlatCut[I]:Points[I].target-Rest).GetSafeNormal();
                const FVector To = RiftSpace::World(Points[I].p-Solved).GetSafeNormal();
                FQuat Swing = From.IsZero() || To.IsZero() ? FQuat::Identity : FQuat::FindBetweenNormals(From,To);
                if(Strand.bTail && TailRelease<.15f)
                    Swing = FQuat::Slerp(FQuat::Identity,Swing,rift::sstep(0.f,.15f,TailRelease));
                const FQuat Rotation = World.GetRotation().Inverse()*Swing*World.GetRotation()
                                     *Source.GetComponentSpaceTransform(Bones[I]).GetRotation();
                // Preserve authored roll and local translations. Only the dyn_ rotations change.
                Output.Pose[Bones[I]].SetRotation((ParentCS.GetRotation().Inverse()*Rotation).GetNormalized());
                // End was queried first, caching this strand's unsolved transforms. Descendant
                // strands have yet to resolve theirs, so they inherit the solved attachment.
                ParentCS = Output.Pose[Bones[I]] * ParentCS;
                Source.SetComponentSpaceTransform(Bones[I],ParentCS);
                Rest = Points[I].target;
                Solved = Points[I].p;
            }
        }
#if !UE_BUILD_SHIPPING
        if(!ReviewMesh.IsEmpty())
        {
            // Read the emitted local pose, including when a groom skipped integration.
            // Report excursion in cm relative to each attachment. Include all tail
            // joint origins as well as the tip, since the bronze rings span both.
            FString Metrics;
            for(const FRiftStrand& Strand : Strands)
            {
                if(!Strand.bTail && !Strand.bPanel && !Strand.Stem.StartsWith(TEXT("dyn_sash_"))) continue;
                FTransform RestCS = FTransform::Identity;
                FTransform LiveCS = FTransform::Identity;
                double DeltaCm = 0.;
                for(const auto Bone : Strand.Bones)
                {
                    RestCS = Output.Pose.GetRefPose(Bone)*RestCS;
                    LiveCS = Output.Pose[Bone]*LiveCS;
                    if(Strand.bTail)
                        DeltaCm = FMath::Max(DeltaCm,FVector::Dist(RestCS.GetLocation(),LiveCS.GetLocation()));
                }
                DeltaCm = FMath::Max(DeltaCm,FVector::Dist(RestCS.TransformPosition(Strand.TipLocal),
                                                             LiveCS.TransformPosition(Strand.TipLocal)));
                Metrics.Appendf(TEXT(" %s=%.4f"),*Strand.Stem,DeltaCm);
            }
            UE_LOG(LogTemp,Display,TEXT("Rift chains %s clock=%.4f groom=%d%s"),
                   *ReviewMesh,ReviewClock,int32(bFaceBoundHair),*Metrics);
        }
#endif
        Previous = World;
        bReset = false;
        Delta = 0.f; // Multiple evaluations of one animation update must not advance twice.
    }
};
}

struct FRiftChainsProxy final : FAnimInstanceProxy
{
    explicit FRiftChainsProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    FRiftChainNode Chains;

    virtual FAnimNode_Base* GetCustomRootNode() override { return &Chains; }
    virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Nodes) override { Nodes.Add(&Chains); }
    virtual void PreUpdate(UAnimInstance* Instance,float Seconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Seconds);
        const auto* Motion = CastChecked<URiftFighterChains>(Instance);
        Chains.Delta = (Motion->ExplicitDelta<0 ? Seconds : Motion->ExplicitDelta)*Motion->MotionRate;
        Chains.bFaceBoundHair = Motion->bFaceBoundHair;
        Chains.Pressure = Motion->Pressure;
        Chains.bTailored=Motion->bTailored;
        Chains.bGuardFit=Motion->bGuardFit;
        Chains.bAscended=Motion->bAscended;
        Chains.AuditFrame=Motion->AuditFrame;
#if !UE_BUILD_SHIPPING
        static const bool bReview = FParse::Param(FCommandLine::Get(),TEXT("RiftMotion"));
        if(bReview)
        {
            Chains.ReviewClock = Motion->ReviewClock;
            if(Chains.ReviewMesh.IsEmpty())
                Chains.ReviewMesh = GetNameSafe(Motion->GetSkelMeshComponent()->GetSkeletalMeshAsset());
        }
#endif
    }
};

FAnimInstanceProxy* URiftFighterChains::CreateAnimInstanceProxy() { return new FRiftChainsProxy(this); }
void URiftFighterChains::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) { delete InProxy; }
