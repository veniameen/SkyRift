#include "RiftAnim.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/Skeleton.h"
#include "Misc/PackageName.h"
#include "Math/RotationMatrix.h"
#include "TwoBoneIK.h"
#if !UE_BUILD_SHIPPING
#include "RiftAtelier.h"
#endif

namespace RiftMotion
{
using namespace rift::anim;
using FBone = FCompactPoseBoneIndex;

// Compact pose indices are LOD-specific. Never index a compact pose with a mesh index.
static FBone Find(const FCompactPose& Pose, FName Name)
{
    const FBoneContainer& Bones = Pose.GetBoneContainer();
    const int32 Index = Bones.GetReferenceSkeleton().FindBoneIndex(Name);
    return Index == INDEX_NONE ? FBone(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
}

static FTransform Component(const FCompactPose& Pose, FBone Index, bool bReference=false)
{
    FTransform T = FTransform::Identity;
    for (; Index.IsValid(); Index = Pose.GetParentBoneIndex(Index))
        T *= bReference ? Pose.GetRefPose(Index) : Pose[Index];
    return T;
}

// Axis is in the assembled MetaHuman's space (+Y forward, -X right, +Z up).
static void AddRotation(FCompactPose& Pose, FName Name, const FVector& Degrees)
{
    const FBone Index = Find(Pose, Name);
    if (!Index.IsValid() || Degrees.IsNearlyZero()) return;
    const FQuat Parent = Component(Pose, Pose.GetParentBoneIndex(Index)).GetRotation();
    const FQuat Delta = FQuat::MakeFromRotationVector(Parent.UnrotateVector(Degrees) * (UE_PI / 180.0));
    Pose[Index].SetRotation((Delta * Pose[Index].GetRotation()).GetNormalized());
}

// Apply a two-bone solution without introducing stretch or inheriting a new ankle/wrist rotation.
static void Reach(FCompactPose& Pose, FBone End, const FVector& Goal, const FVector& Pole)
{
    const FBone Mid = Pose.GetParentBoneIndex(End);
    if (!Mid.IsValid()) return;
    const FBone Start = Pose.GetParentBoneIndex(Mid);
    if (!Start.IsValid()) return;
    const FTransform Parent = Component(Pose, Pose.GetParentBoneIndex(Start));
    FTransform A = Pose[Start] * Parent, B = Pose[Mid] * A, C = Pose[End] * B;
    const FQuat Original = C.GetRotation();
    AnimationCore::SolveTwoBoneIK(A, B, C, B.GetLocation() + Pole, Goal, false, 1., 1.);
    Pose[Start].SetRotation((Parent.GetRotation().Inverse()*A.GetRotation()).GetNormalized());
    Pose[Mid].SetRotation((A.GetRotation().Inverse()*B.GetRotation()).GetNormalized());
    Pose[End].SetRotation((B.GetRotation().Inverse()*Original).GetNormalized());
}

struct FGrip
{
    float Base[5], Knuckle[5], Fan;
};

static const TArray<FName>& DigitNames()
{
    static const auto NamesBySide = [] {
        TArray<FName> Result;
        for (const TCHAR* Side : {TEXT("l"),TEXT("r")})
            for (const TCHAR* Digit : {TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
                for (int32 J=1; J<=3; ++J)
                    Result.Emplace(*FString::Printf(TEXT("%s_0%d_%s"),Digit,J,Side));
        return Result;
    }();
    return NamesBySide;
}

static void ShapeHand(FCompactPose& Pose, const Plan& In, bool bLeft)
{
    static constexpr FGrip Relax{{12,15,20,25,30},{14,24,30,35,40},3};
    static constexpr FGrip Sword{{44,-3,-3,75,82},{42,3,4,91,93},1};
    static constexpr FGrip Palm{{14,-5,-6,-2,0},{9,3,2,4,6},8};
    static constexpr FGrip Cup{{26,31,42,45,46},{33,37,44,52,54},5};
    static constexpr FGrip Claw{{8,3,-4,-1,7},{21,58,66,70,62},11};
    static constexpr FGrip Grip{{36,74,78,79,80},{45,88,96,98,94},0};
    // At 72:48 the leading fingers stay hooked until the wrists meet.
    // Keep the two-finger sign for casting and the distinct open heavy palm.
    static constexpr FGrip Catch{{19,13,16,21,28},{24,37,44,48,53},8};
    static constexpr FGrip Stream{{20,5,11,24,35},{17,17,21,30,39},4};
    const FGrip& Rest = In.boss ? Claw : Relax;
    const FGrip* Goal = &Rest;
    float Amount = 1.f;
    const Clip A = In.action;
    if (A==Ward || A==Parry) Goal = In.boss ? &Grip : bLeft ? &Stream : &Palm;
    if (!In.boss && (A==Hover || A==Takeoff || A==AirDash || A==Land))
        Goal = bLeft ? &Stream : A==AirDash ? &Grip : &Sword;
    if (A==Finisher) Goal = bLeft ? &Palm : &Sword;
    else if (A==Charge || A==Clip::Cast) Goal = &Cup;
    else if (A>=Strike1 && A<=Heavy)
    {
        if (bLeft==(A==Strike2)) Goal = A==Heavy ? &Palm : &Catch;
        else Goal = &Grip;
    }
    else if (A==Thrust || A==Slash) Goal = &Claw;
    else if (A==Crush) Goal = bLeft ? &Claw : &Grip;
    else if (A==Yield || A==Defeat) Goal = &Relax;
    else if (A==None && !In.boss)
    {
        Goal=&Stream;
        Amount=In.motion*(.3f+.7f*In.run);
    }
    if (A>=Strike1 && A<=Heavy) Amount = rift::sstep(.10f,.40f,In.phase);
    for (int32 D=0; D<5; ++D)
    {
        const float W = (A==Clip::Cast || A==Charge || A==Seal)
            ? rift::sstep(.04f*D,.29f+.04f*D,In.phase) : Amount;
        // The index breaks the cup first, the thumb opposes it and the
        // outside digits follow. Avoid swapping all five fingers in one frame.
        const float Lag=D==0 ? .032f : (D-1)*.025f;
        const float Lead=(bLeft?-1.f:1.f)*cosf(rift::tau*(In.gait-.032f-.32f*Lag));
        const float Reach=A==None?In.motion*In.run*rift::sstep(.26f,.88f,In.surge):0.f;
        const float Bloom=A==Clip::Cast ? rift::sstep(.655f+Lag,.878f+Lag,In.phase) :
            Reach*(In.boss?.23f:.91f)*rift::sstep(-.18f,.89f,Lead);
        const float Flex=(A==Parry && !bLeft) ? In.compression*(D<3?1.f:1.55f) :
            (A==Hover || A==AirDash) && !In.boss ? In.brake*.56f :
            (A>=Strike1 && A<=Heavy) && Goal!=&Grip ? In.coil*.66f :
            Reach*rift::sstep(.4f,-.79f,Lead)*(In.boss?1.12f:.68f);
        const float MCP = FMath::Lerp(FMath::Lerp(Rest.Base[D],Goal->Base[D],W),Palm.Base[D],Bloom)+Flex*6.f;
        const float PIP = FMath::Lerp(FMath::Lerp(Rest.Knuckle[D],Goal->Knuckle[D],W),Palm.Knuckle[D],Bloom)+Flex*11.f;
        const float Abduction = FMath::Lerp(FMath::Lerp(Rest.Fan,Goal->Fan,W),Palm.Fan,Bloom)*(D-2.5f);
        for (int32 J=0; J<3; ++J)
        {
            const FBone Bone = Find(Pose, DigitNames()[(bLeft?0:15)+3*D+J]);
            if (!Bone.IsValid()) continue;
            // Both hands have mirrored translations and the same local flexion sign.
            // Retain the thumb's saddle joint and the actual mesh's phalanx rolls.
            const FQuat Ref = Pose.GetRefPose(Bone).GetRotation();
            const float Curl = (J==0 ? MCP : J==1 ? PIP : PIP*.66f);
            const float Fan = J==0 ? (D==0 ? -.48f*MCP : Abduction) : 0;
            const FQuat Base = D==0 && J==0 ? Ref : FQuat(Ref.X,Ref.Y,0.,Ref.W).GetNormalized();
            Pose[Bone].SetRotation((Base * FQuat(FVector::RightVector,FMath::DegreesToRadians(Fan))
                * FQuat(FVector::UpVector,FMath::DegreesToRadians(-Curl))).GetNormalized());
        }
    }
}

// Turn through the forearm, leaving only the last fraction of pronation
// at the wrist. Its long axis is local X on both sides of the MH skeleton.
static void SetWrist(FCompactPose& Pose,FBone Hand,const FQuat& Orientation,double Weight)
{
    const FBone Elbow=Pose.GetParentBoneIndex(Hand);
    const FQuat Local=Component(Pose,Elbow).GetRotation().Inverse()*Orientation;
    const double Twist=(Local*Pose.GetRefPose(Hand).GetRotation().Inverse()).GetTwistAngle(FVector::ForwardVector);
    const FQuat Roll(FVector::ForwardVector,Twist*.85*Weight);
    Pose[Elbow].SetRotation((Pose[Elbow].GetRotation()*Roll).GetNormalized());
    Pose[Hand].SetRotation((Roll.Inverse()*Local).GetNormalized());
}

#include "RiftFighterSeal.inl"
#if !UE_BUILD_SHIPPING
#include "RiftBracerFit.inl"
#endif

// Rotate a link onto a component-space direction, preserving the clip's axial twist.
static void DirectLink(FCompactPose& Pose, FBone End, const FVector& Direction, double Weight)
{
    const FBone Joint=Pose.GetParentBoneIndex(End);
    const FQuat Frame=Component(Pose,Joint).GetRotation();
    const FVector From=Pose[End].GetLocation().GetSafeNormal();
    const FVector To=Frame.UnrotateVector(Direction).GetSafeNormal();
    const FQuat Delta=FQuat::FindBetweenNormals(From,To);
    Pose[Joint].SetRotation((Pose[Joint].GetRotation()*FQuat::Slerp(FQuat::Identity,Delta,Weight)).GetNormalized());
}

#include "RiftAnimGesture.inl"
#include "RiftAnimBody.inl"

// The leg opposite the leading knee pushes last. Keep the centre above
// that ankle on compression and let the offset decay through toe-off.
static void LoadJumpFoot(FCompactPose& Pose,const Plan& In)
{
    if (!In.leap || In.action!=Takeoff || In.gather<=0.f) return;
    const FBone Hip=Find(Pose,"pelvis");
    if (!Hip.IsValid()) return;
    const double Plant=(In.leadLeft?-1.:1.)*In.gather;
    Pose[Hip].AddToTranslation(FVector(2.4*Plant,0,0));
    AddRotation(Pose,"pelvis",{0,-2.8*Plant,0});
    AddRotation(Pose,"spine_03",{0,2.4*Plant,0});
}

static void FlightPose(FCompactPose& Pose,const Plan& In)
{
    LoadJumpFoot(Pose,In);
    if (!In.air || (In.leap && In.action!=AirDash) ||
        In.action==Defeat || In.action==Victory || In.action==Yield || In.action==Wounded) return;
    const FBone Hip=Find(Pose,"pelvis"), Neck=Find(Pose,"neck_01");
    if (!Hip.IsValid() || !Neck.IsValid()) return;
    const float Lift=In.boss && In.action==Recover ? rift::sstep(.61f,1.f,In.phase) : rift::sstep(.22f,.9f,In.launch);
    // Let the authored dash dive and the final overhead cut break the flight line.
    const float Dive=In.action==AirDash ? rift::sstep(.06f,.22f,In.phase)*rift::sstep(.92f,.65f,In.phase) :
        In.action==Finisher ? rift::sstep(.13f,.19f,In.phase)*rift::sstep(.52f,.36f,In.phase) : 0.f;
    const double W=Lift*(1.-Dive);
    // Load the hip under the striking side, then let it roll through the cut.
    // A held charge coils into the rear leg, a hover lets the lead knee fall.
    const double Coil=In.coil;
    const double Cut=In.drive;
    const double Side=In.action==Strike2 ? -1. : 1.;
    const bool bFree=In.action==Hover || In.action==Takeoff;
    const double Flow=bFree ? 1. : .32;
    const double Float=Flow*(1.-In.landApproach);
    const double Sweep=In.slide-In.trailRight;
    // At 72:43–45 the forearms trade places about every eight film frames.
    // Use the simulation clock so this does not restart at a hover loop seam.
    // The ribs wind against the hips; the knees trail the shoulder by 100 ms.
    const double Free=bFree ? (1.-In.landApproach)*(1.-In.recoil) : 0.;
    const double Beat=In.time*(In.boss?9.25:9.82);
    const double Chase=Free*rift::sstep(.18f,.79f,.65f*In.surge+.35f*In.trailForward);
    const double ReachBeat=Chase*FMath::Sin(Beat);
    const double KneeBeat=Chase*FMath::Sin(Beat-.96);
    const double Push=Free*FMath::Clamp(2.*(In.surge-In.trailForward),-1.,1.);
    const double Rise=Free*rift::sstep(.12f,.9f,In.climb)*(1.-.72*Chase);
    const double Fall=Free*rift::sstep(-.07f,-.82f,In.climb);
    const double Open=In.boss && (In.action==Spears || In.action==Horizon) ?
        rift::sstep(.04f,.25f,In.phase)*rift::sstep(.46f,.34f,In.phase) : 0.;
    // At rest let the legs lengthen beneath the body. Travel builds from
    // the velocity and its delayed trace so a reversal never snaps to idle.
    const double Drift=FMath::Max(FMath::Abs(double(In.surge)),FMath::Abs(double(In.slide)));
    const double Wake=FMath::Max(FMath::Abs(double(In.trailForward)),FMath::Abs(double(In.trailRight)));
    const double Speed3D=FMath::Max(FMath::Max(Drift,Wake),FMath::Abs(double(In.climb)));
    const double Still=Free*rift::sstep(.68f,.03f,float(Speed3D));
    const double Suspend=FMath::Clamp(Still*.94+Rise*.73+Open*.64,0.,1.);
    const double Bank=W*(In.boss?.53:1.)*(Side*(11.*Cut-8.*Coil)
        +Float*(3.5*FMath::Sin(In.breath+.8f)-9.*In.slide+6.*Sweep)
        +4.2*KneeBeat+Free*FMath::Clamp(.21*In.twist,-6.,6.));
    const double Turn=W*(Side*(9.*Cut-5.*Coil)+Float*((In.boss ? 6. : -7.5)-7.*In.slide)
        -(In.boss?-1.:1.)*10.*ReachBeat);
    AddRotation(Pose,"pelvis",{0,Bank,Turn});
    AddRotation(Pose,"spine_02",{0,0,-1.45*Turn});
    AddRotation(Pose,"spine_04",{0,0,-.48*Turn});
    AddRotation(Pose,Side>0 ? "clavicle_r" : "clavicle_l",{0,Side*6.*Cut,-Side*7.*Cut});
    AddRotation(Pose,"neck_01",{0,-.52*Bank,.54*Turn});
    AddRotation(Pose,"head",{0,-.28*Bank,.39*Turn});
    const FVector Centre=Component(Pose,Hip).GetLocation();
    const FVector Spine=Component(Pose,Neck).GetLocation()-Centre;
    const double Bow=FMath::RadiansToDegrees(FMath::Atan2(Spine.Y,Spine.Z));
    const double Retreat=FMath::Max(0.,-double(In.surge));
    const double Advance=FMath::Max(0.,double(In.surge));
    const double Speed=FMath::Abs(In.slide)+Advance;
    // Let the heavier opponent hang upright between attacks. Keep the hero's
    // frontal armour visible as he leans through a cast or checks a turn.
    // Alternate suspended stillness and acceleration. Avoid the old 16.7–24.7
    // degree clamp which left exactly the same line on every airborne attack.
    const bool bSeal=In.action==Finisher;
    const double Arc=FMath::Sin(In.breath*.73f+.42f);
    const double Sway=FMath::Sin(In.breath-.65f);
    const double Discharge=Cut-In.wake;
    const double Desired=bSeal ? FMath::Clamp(19.+1.25*FMath::Sin(In.breath)+5.7*Cut-3.1*Coil,16.7,24.7) :
        FMath::Clamp((In.boss?6.:12.)+3.1*Sway+13.*Cut-8.*Coil+5.*Discharge
            -Still*((In.boss?6.:11.)+1.68*Sway)-9.*Open
            +Chase*((In.boss?14.:9.)-2.8*FMath::Cos(2.*Beat)) + 7.*Push-10.*Rise-6.*Fall
            +Float*(16.*Advance+21.*In.sail-9.*Retreat-7.*In.brake)-7.*In.landApproach
            -(In.boss?Free*(1.-Chase)*(10.+6.*In.brake):0.),
            -9.,In.boss ? 54. : 49.);
    if (!bSeal)
    {
        const double Heave=W*(1.-In.landApproach);
        const double Bob=1.-.63*Still-.38*Chase;
        // Lift the sternum first, then let the belt swing back under it.
        // Let the two long guardian casts open from the hip before release.
        const double Arch=W*(6.*Rise-3.*Fall-3.5*Push+4.*Open);
        Pose[Hip].AddToTranslation(FVector((In.boss?-1.:1.)*(3.*Arc*Bob+1.5*KneeBeat),
            4.5*Cut-3.*Coil+3.2*In.sail+3.6*Push-2.5*Open,
            4.2*Sway*Bob-3.5*Coil+2.3*In.follow+2.*Rise+2.8*Open)*Heave);
        AddRotation(Pose,"spine_04",{Arch,0,0});
        AddRotation(Pose,"neck_02",{-.55*Arch,0,0});
    }
    const double Adjust=(Bow-Desired)*W;
    AddRotation(Pose,"pelvis",{Adjust,0,0});
    AddRotation(Pose,"neck_01",{-Adjust*.47,0,0});
    AddRotation(Pose,"neck_02",{-Adjust*.30,0,0});
    AddRotation(Pose,"head",{-Adjust*.18,0,0});

    // Drive the actual femurs rather than lifting a pair of ankles with IK.
    // Keep the lead knee ahead even through twists of the attack layer.
    // The enemy leads with the right, matching his ground stance.
    const double Lead=bSeal ? 24.6 : FMath::Max(6.,(In.boss?21.:31.)+5.4*Arc+6.5*Coil-7.*Cut+4.3*In.brake
        -Suspend*((In.boss?10.:21.)+3.5*Arc)-Chase*(In.boss?7.:16.)+6.5*KneeBeat);
    const double Trail=FMath::Clamp(.80*In.trailForward+.42*FMath::Abs(In.trailRight)+.36*In.climb,-1.,1.);
    const double Tuck=5.5+8.*Coil-7.*Cut-14.*Trail+4.*In.brake+6.*In.landApproach+
        (bSeal ? 0. : -14.*In.sail+3.9*Sway+3.*In.follow-5.*Chase-4.*Push-4.*Rise+3.*Fall);
    for (int32 S=0;S<2;++S)
    {
        const FBone Knee=Find(Pose,S ? "calf_r":"calf_l"), Foot=Find(Pose,S ? "foot_r":"foot_l");
        if (!Knee.IsValid() || !Foot.IsValid()) continue;
        const FVector Thigh=Component(Pose,Pose.GetParentBoneIndex(Knee)).GetLocation();
        const double Length=Pose[Knee].GetLocation().Size();
        const bool bRear=bool(S)!=In.boss;
        const double Sign=S ? -1. : 1.;
        const double Y=FMath::Clamp(Centre.Y-Thigh.Y+Tuck+(bRear ? -.5:.5)*Lead,-.65*Length,.78*Length);
        const double X=Sign*((bRear ? 6.+4.*Cut : 11.+4.*Coil)-3.5*Suspend-2.5*Chase)+9.*In.trailRight;
        DirectLink(Pose,Knee,{X,Y,-FMath::Sqrt(FMath::Max(1.,Length*Length-X*X-Y*Y))},W);
        const double Flex=bSeal ? 0. : (In.boss ? -3. : 7.)+7.*Arc;
        const double Curl=FMath::Clamp(.32+Coil*.66+In.brake*.44-Cut*.26+.18*In.climb+Flex*.018,0.,1.);
        const FVector Shin=bRear ? FVector(Sign*5.+10.*In.trailRight,-28.-8.*Trail-8.*Cut-Flex,-36.+7.*Cut+.68*Flex) :
            FVector(-Sign*(4.+4.*Curl)+7.*In.trailRight,-12.-19.*Curl-8.*Trail,-43.+11.*Curl);
        // Carry the foot past the knee on a reversal. Keep the shin angled
        // back relative to the femur, even where the trailing leg is long.
        const double Fold=FMath::Clamp((bRear?18.:24.)+(bRear?-1.:1.)*8.*KneeBeat-6.*Push,9.,33.);
        const double Pitch=FMath::Asin(Y/FMath::Max(Length,.001))-FMath::DegreesToRadians(Fold);
        const FVector Slip(Sign*2.+7.*In.trailRight,44.*FMath::Sin(Pitch),-44.*FMath::Cos(Pitch));
        const FVector Resting=FMath::Lerp(FMath::Lerp(Shin,Slip,Chase),
            FVector(Sign*2.,bRear?-8.:-10.,-45.),Suspend);
        DirectLink(Pose,Foot,FMath::Lerp(Resting,FVector(Sign*4.,bRear ? -15. : -4.,-44.),double(In.landApproach)),W);
        const double Extend=((bRear ? 53.+9.*Trail+6.*Cut-21.*Suspend : 26.+15.*Curl+5.*Speed)
            +(bRear?3.:16.)*Chase+6.*Rise-6.*Fall)*(1.-.84*In.landApproach);
        const FQuat Point(FVector::ForwardVector,FMath::DegreesToRadians(-Extend));
        const FQuat Flare(FVector::UpVector,FMath::DegreesToRadians(-Sign*(bRear?12.:8.)-8.*In.trailRight));
        const FQuat Local=Component(Pose,Knee).GetRotation().Inverse()*Flare*Point*Component(Pose,Foot,true).GetRotation();
        Pose[Foot].SetRotation(FQuat::Slerp(Pose[Foot].GetRotation(),Local,W).GetNormalized());
    }
}

// Push from the back leg into the front hip. The clip already turns the
// shoulder girdle, so wind the pelvis in opposition and return the gaze.
// The ankle targets are resolved after dead blending in Feet().
static void TransferWeight(FCompactPose& Pose,const Plan& In)
{
    const FBone Hip=Find(Pose,"pelvis"), Neck=Find(Pose,"neck_01");
    if (!Hip.IsValid() || !Neck.IsValid()) return;
    LoadJumpFoot(Pose,In);
    if (In.action==None && In.motion>.001f)
    {
        // The animation selector's support is the planted *combat* stance.
        // Use the physical step clock during travel, even outside a duel.
        // Front contact is at 0 / .5. The pelvis crosses onto the new foot
        // after the heel lands, followed by a smaller opposing rib roll.
        const double Pace=In.motion*(1.-In.support)*(1.-In.recoil);
        const double Walk=1.-In.run;
        const double Phase=2.*UE_PI*In.gait;
        const double Bear=FMath::Cos(Phase-.83);
        const double Load=FMath::Cos(2.*Phase-1.08);
        const double Roll=Pace*(1.55+1.12*Walk)*Bear;
        const double Counter=Pace*(1.48+1.19*Walk)*FMath::Cos(Phase-1.19);
        // Keep the side step free. The strafe clip already crosses the hips.
        const double Over=Pace*(.92+1.28*Walk)*Bear*(1.-.75*FMath::Abs(In.lateral));
        Pose[Hip].AddToTranslation(FVector(Over,0,-.93*Load*Pace*Walk));
        AddRotation(Pose,"pelvis",{0,-Roll,0});
        AddRotation(Pose,"spine_02",{0,Counter,0});
        AddRotation(Pose,"neck_01",{0,.77*(Roll-Counter),0});
    }
    if (In.action==Land && In.catchStep>0.f)
    {
        // The clip and KineticLink already compress the knees. Transfer
        // sideways over the leading shoe, then unwind as the second lands.
        const double Load=In.catchStep*(1.-In.recoil);
        const double Side=(In.leadLeft?1.:-1.)*Load;
        Pose[Hip].AddToTranslation(FVector(3.1*Side,1.9*Load,0));
        AddRotation(Pose,"pelvis",{0,-3.3*Side,5.*Side});
        AddRotation(Pose,"spine_03",{-3.*Load,2.1*Side,-7.*Side});
        AddRotation(Pose,"neck_01",{2.55*Load,1.2*Side,2.*Side});
    }
    if (In.support<.001f) return;
    const double W=In.support;
    const double Load=In.coil, Push=In.drive;
    const double Foot=In.boss ? -1. : 1.;
    const double Side=In.action==Strike2 ? -1. : 1.;
    // The parry clip already compresses five centimetres on recoil.
    const double Drop=FMath::Min(12.,5.+6.2*Load+6.6*Push)-5.2*In.compression;
    const double Travel=Push-Load;
    Pose[Hip].AddToTranslation(FVector(Foot*5.*Travel,6.*Travel,-Drop)*W);
    const double Twist=W*Side*(18.*Push-10.*Load+11.*In.intercept);
    const double Shoulder=W*Side*(6.*Load-8.*Push-12.*In.intercept);
    const double Bank=W*(Foot*(4.*Push-3.*Load)+8.*In.intercept);
    AddRotation(Pose,"pelvis",{0,0,Twist});
    AddRotation(Pose,"spine_01",{0,Bank*.45,(Shoulder-Twist)*.42});
    AddRotation(Pose,"spine_03",{0,Bank*.35,(Shoulder-Twist)*.34});
    AddRotation(Pose,"spine_04",{0,Bank*.20,(Shoulder-Twist)*.24});
    // Retargeted spine axes and character proportions differ. Measure lean
    // after the turn, then bias into the threat without levelling a deep cut.
    const FVector Spine=Component(Pose,Neck).GetLocation()-Component(Pose,Hip).GetLocation();
    const double Bow=FMath::RadiansToDegrees(FMath::Atan2(Spine.Y,Spine.Z));
    const double Angle=W*FMath::Clamp(Bow-4.-7.*Load-13.*Push-6.*In.intercept+10.*In.compression,-24.,0.)*
                       (1.-In.recoil);
    AddRotation(Pose,"pelvis",{Angle*.68,0,0});
    AddRotation(Pose,"spine_01",{Angle*.32,0,0});
    const FVector Look(-Angle*.79,-Bank*.68,-Shoulder);
    AddRotation(Pose,"neck_01",Look*.56);
    AddRotation(Pose,"head",Look*.44);
}

static void Evade(FCompactPose& Pose,const Plan& In)
{
    if (In.action<DashFwd || In.action>DashRight || !In.ground) return;
    const FBone Hip=Find(Pose,"pelvis");
    if (!Hip.IsValid()) return;
    const bool bAcross=In.action==DashLeft || In.action==DashRight;
    const bool bLeft=In.action==DashLeft || In.action==DashFwd;
    const double Sign=bLeft ? 1. : -1.;
    const double W=rift::sstep(.035f,.19f,In.phase)*rift::sstep(.83f,.64f,In.phase);
    const double Catch=rift::sstep(.13f,.46f,In.phase);
    const double Arc=rift::sstep(.065f,.32f,In.phase)*rift::sstep(.79f,.44f,In.phase);
    // A weight catch outlasts the fast travel. Centre the loading pulse at
    // the duel's .43 s landing cue, leaving time to straighten before .57 s.
    const double Gather=rift::sstep(.00f,.118f,In.phase)*rift::sstep(.26f,.118f,In.phase);
    const double Brace=rift::sstep(.54f,.755f,In.phase)*rift::sstep(.98f,.755f,In.phase);
    const double Settle=rift::sstep(.65f,.82f,In.phase)*rift::sstep(1.f,.82f,In.phase);
    const FVector Axis=bAcross ? FVector(Sign,0,0) : FVector(0,Sign,0);
    // Push off the outside leg, then catch the weight on the leading foot.
    // The shoulders check the hip rotation and keep the eye line on the fight.
    const FVector Original=Pose[Hip].GetLocation();
    const FVector Offset=Axis*(Catch*22.-10.)-FVector(Original.X,Original.Y,0);
    Pose[Hip].AddToTranslation(Offset*W+Axis*(3.5*Brace)
        +FVector(0,0,6.*Arc-3.*W-3.1*Gather-6.2*Brace));
    const double Twist=Sign*((bAcross ? 18. : 17.)*W-6.*Settle);
    const double Tilt=Sign*(bAcross ? 10.*W-5.8*Brace : 3.8*W);
    const double Fold=(In.action==DashBwd ? 8. : 17.)*W+4.*Gather+6.6*Settle;
    AddRotation(Pose,"pelvis",{0,0,-Twist*.33});
    AddRotation(Pose,"spine_01",{-Fold,Tilt,Twist*.83});
    AddRotation(Pose,"spine_04",{-W*4.,0,Twist*.5});
    AddRotation(Pose,"neck_01",{.72*Fold+2.7*W,-Tilt,-Twist*.62});
    for (int32 S=0;S<2;++S)
    {
        const FBone Foot=Find(Pose,S ? "foot_r":"foot_l");
        if (!Foot.IsValid()) continue;
        const bool bLead=(S==0)==bLeft;
        const double Plant=bLead ? Catch : 1.-Catch;
        const double Side=S ? -1. : 1.;
        const FVector From=Component(Pose,Foot).GetLocation();
        const double Drive=bAcross && bLead ? rift::sstep(.15f,.31f,In.phase)*rift::sstep(.58f,.37f,In.phase) : 0.;
        const FVector Across=bAcross ? FVector(0,(bLead ? 8.-13.*Drive:-18.),0) : FVector(Side*14.,0,0);
        const FVector Goal=Across+Axis*(bLead ? 16.+17.*(1.-Plant) : -14.-46.*(1.-Plant))+
            FVector(0,0,Component(Pose,Foot,true).GetLocation().Z+(1.-Plant)*12.+Arc*7.+14.*Drive);
        const FQuat Point(FVector::ForwardVector,FMath::DegreesToRadians(-24.*(1.-Plant)));
        const FQuat Toe=FQuat(FVector::UpVector,FMath::DegreesToRadians(-Side*(bAcross ? 23.:9.)))*Point;
        const FQuat Desired=FQuat::Slerp(Component(Pose,Foot).GetRotation(),Toe*Component(Pose,Foot,true).GetRotation(),W);
        Reach(Pose,Foot,FMath::Lerp(From,Goal,W),{Side*12.,21.,0});
        Pose[Foot].SetRotation((Component(Pose,Pose.GetParentBoneIndex(Foot)).GetRotation().Inverse()*Desired).GetNormalized());
    }
}

static void TurnGuard(FCompactPose& Pose,const Plan& In)
{
    if (In.intercept<=0) return;
    // The camera is over the right shoulder. Turn the bracer into the attack
    // and leave the sleeve low as a counterweight, away from the face.
    const double W=In.intercept;
    const double Turn=W*(-74.+12.*In.compression-7.*In.returnStroke);
    AddRotation(Pose,"spine_01",{0,0,Turn*.38});
    AddRotation(Pose,"spine_02",{0,0,Turn*.34});
    AddRotation(Pose,"spine_04",{0,0,Turn*.28});
    AddRotation(Pose,"neck_01",{0,0,-Turn*.55});
    AddRotation(Pose,"neck_02",{0,0,-Turn*.25});
    AddRotation(Pose,"head",{0,0,-Turn*.20});
}

static void GuardPose(FCompactPose& Pose,const Plan& In)
{
    if (In.intercept<=0) return;
    const FBone Chest=Find(Pose,"spine_05"), Hand=Find(Pose,"hand_r"), Off=Find(Pose,"hand_l");
    if (!Hand.IsValid() || !Off.IsValid() || !Chest.IsValid()) return;
    const double W=In.intercept;
    const FVector Base=Component(Pose,Chest).GetLocation();
    const FVector Goal=Base+(In.air ? FVector(-46.,44.,21.) : FVector(-34.,56.,13.))+
        FVector(8.,-23.,-10.)*In.compression+FVector(-5.,7.,5.)*In.returnStroke;
    const FTransform Wrist=Component(Pose,Hand);
    Reach(Pose,Hand,FMath::Lerp(Wrist.GetLocation(),Goal,W),{-25,-6,-32});
    const FQuat Palm=FRotationMatrix::MakeFromXY(FVector(.21,-.37,-1),FVector(0,1,0)).ToQuat();
    SetWrist(Pose,Hand,FQuat::Slerp(Wrist.GetRotation(),Palm,W),W);
    Reach(Pose,Off,FMath::Lerp(Component(Pose,Off).GetLocation(),Base+FVector(31,-4,-27),W),{18,-22,-12});
}

// One explicit evaluator per sample. No tick record, root motion, notify clock or folded BP properties.
// Sequences are immutable and strongly held by the anim instance for the lifetime of the graph.
struct FLayers final : public FAnimNode_Base
{
    Plan In;
    UAnimSequence* Assets[Count]{};
    bool Sample(FPoseContext& Out, Clip Id, float Phase) const
    {
        UAnimSequence* Seq = Assets[Id];
        if (!Seq) return false;
        FAnimationPoseData Data(Out);
        Seq->GetAnimationPose(Data, FAnimExtractContext(double(rift::sat(Phase)*Seq->GetPlayLength()),false));
        const FBone Hip = Find(Out.Pose,"pelvis");
        if (Hip.IsValid())
        {
            // The common skeleton and the actual characters have different inseams.
            const USkeleton* Skeleton = Seq->GetSkeleton();
            const int32 Source = Skeleton->GetReferenceSkeleton().FindBoneIndex("pelvis");
            if (Source!=INDEX_NONE && Skeleton->GetBoneTranslationRetargetingMode(Source)==EBoneTranslationRetargetingMode::Animation)
            {
                const FVector Ref = Skeleton->GetRefLocalPoses()[Source].GetLocation();
                const FVector Bind = Out.Pose.GetRefPose(Hip).GetLocation();
                Out.Pose[Hip].SetTranslation(Bind+(Out.Pose[Hip].GetLocation()-Ref)*(Bind.Z/FMath::Max(1.,Ref.Z)));
            }
        }
        return true;
    }

    static void Mix(FCompactPose& Pose, const FCompactPose& Other, float Weight, float KeepLegs=0.f)
    {
        const FBone Spine = Find(Pose,"spine_01");
        const auto& Bones = Pose.GetBoneContainer();
        for (FBone I : Pose.ForEachBoneIndex())
        {
            const bool bUpper = KeepLegs<=0 || I==Spine || (Spine.IsValid() && Bones.BoneIsChildOf(I,Spine));
            Pose[I].BlendWith(Other[I], Weight*(bUpper ? 1.f : 1.f-KeepLegs));
        }
        if (KeepLegs>0 && Spine.IsValid())
        {
            // Carry the action's chest aim through a sideways stride. Distribute the
            // difference over the waist to share the twist across several joints.
            const FBone Parent=Pose.GetParentBoneIndex(Spine);
            const FQuat Delta=Component(Other,Parent).GetRotation()*Component(Pose,Parent).GetRotation().Inverse();
            const FVector Offset=Delta.ToRotationVector()*(180./UE_PI)*Weight;
            AddRotation(Pose,"spine_01",Offset*.45);
            AddRotation(Pose,"spine_02",Offset*.33);
            AddRotation(Pose,"spine_03",Offset*.22);
        }
    }

    void MixClip(FPoseContext& Out, Clip Id, float Phase, float Weight, float KeepLegs=0.f) const
    {
        if (Weight<=.0001f || !Assets[Id]) return;
        FPoseContext Tmp(Out);
        if (Sample(Tmp,Id,Phase)) Mix(Out.Pose,Tmp.Pose,Weight,KeepLegs);
    }

    void Stride(FPoseContext& Out, bool bRun, float Weight) const
    {
        if (Weight<.0001f) return;
        FPoseContext Tmp(Out);
        const Clip Along = bRun ? (In.forward<0 ? RunBwd : RunFwd) : (In.forward<0 ? WalkBwd : WalkFwd);
        const Clip Across = bRun ? (In.lateral<0 ? RunLeft : RunRight) : (In.lateral<0 ? WalkLeft : WalkRight);
        const float Sideways=In.lateral*In.lateral;
        // A pure strafe only needs one decompression.
        if (Sideways>.9999f)
        {
            MixClip(Out,Across,In.gait,Weight);
        }
        else if (Sample(Tmp,Along,In.gait))
        {
            MixClip(Tmp,Across,In.gait,Sideways);
            Mix(Out.Pose,Tmp.Pose,Weight);
        }
    }

    virtual void Evaluate_AnyThread(FPoseContext& Out) override
    {
        auto& Pose=Out.Pose;
        Out.ResetToRefPose();
        if (!In.air) Sample(Out,Stance,FMath::Fmod(In.time/3.2f,1.f));
        if (In.air)
        {
            if (In.launch<1 && In.action!=Takeoff) MixClip(Out,Takeoff,In.launch,1.f);
            else if (In.action!=Hover) MixClip(Out,Hover,FMath::Fmod(In.time/2.4f,1.f),1.f);
        }
        else
        {
            const float Jog = In.motion*In.run;
            Stride(Out,false,In.motion*(1.f-In.run)/FMath::Max(.0001f,1.f-Jog));
            Stride(Out,true,Jog);
        }
        const float SinceSeal=In.action==Finisher ? In.phase*5.88f-rift::presentation::Contact : -10.f;
        if (In.action==Finisher && In.phase<.174f)
        {
            // Gather after the eyes settle. Borrow time from the raised
            // hold so the 1.23 s slash still lands on its cue.
            const float Start=FMath::Max(.48f,rift::presentation::Contact+.10f);
            const float Raise=rift::sat((In.phase*5.88f-Start)/(.174f*5.88f-Start));
            MixClip(Out,Seal,In.sealTime/.66f,1.f,In.layer);
            MixClip(Out,Finisher,rift::lerp(.087f,.174f,Raise),rift::sstep(0,.15f,Raise),In.layer);
        }
        else if (In.action==Parry)
            MixClip(Out,Parry,.17f+.83f*In.phase,1.f,In.layer);
        else
        {
            // Ballistic launch has 55 ms of compression versus the longer
            // flight cast. Align its down key to the physical toe-off.
            const float Phase=In.leap && In.action==Takeoff ?
                .23f*rift::sat(In.jumpAge/.055f)+.77f*rift::sat((In.jumpAge-.055f)/.245f) : In.samplePhase;
            MixClip(Out,In.action,Phase,1.f,In.layer);
            if (In.intercept>0) MixClip(Out,Parry,.17f,In.intercept,In.layer);
        }
        if (In.recoil>0 && Assets[In.hit])
        {
            FPoseContext Base(Out), Hurt(Out);
            Sample(Base,In.hit,0);
            Sample(Hurt,In.hit,In.hitPhase);
            for (FBone I : Pose.ForEachBoneIndex())
            {
                const FQuat Delta = Hurt.Pose[I].GetRotation()*Base.Pose[I].GetRotation().Inverse();
                Pose[I].SetRotation((FQuat::Slerp(FQuat::Identity,Delta,In.recoil)*Pose[I].GetRotation()).GetNormalized());
                Pose[I].AddToTranslation((Hurt.Pose[I].GetLocation()-Base.Pose[I].GetLocation())*In.recoil);
            }
        }
        const float Inhale=rift::sstep(-.075f,.038f,SinceSeal)*rift::sstep(.22f,.065f,SinceSeal);
        const float Exhale=rift::sstep(.18f,.31f,SinceSeal)*rift::sstep(.56f,.37f,SinceSeal);
        const float Breathe=FMath::Sin(In.breath)*(In.boss?1.2f:.93f)*(1.f+In.exertion)+3.6f*Inhale-2.1f*Exhale;
        const float Lift=FMath::Sin(In.breath-.85f)*(.84f+.37f*In.exertion)+3.3f*Inhale-1.6f*Exhale;
        const bool bQuiet = In.action==Yield || In.action==Wounded || In.action==Defeat;
        const float Look = bQuiet ? .14f : 1.f;
        const float Lag = In.twist * (In.air?.22f:1.f);
        const float Pitch = FMath::Clamp(In.pitch,-28.f,32.f);
        const float Roll = FMath::Clamp(-In.bank,-29.f,29.f);
        const FBone Hip = Find(Pose,"pelvis");
        if (Hip.IsValid() && In.ground)
            Pose[Hip].AddToTranslation(FVector(0,-6.*In.compression+3.*In.returnStroke,-In.dip-5.*In.compression));
        AddRotation(Pose,"pelvis",{-Pitch*.42,Roll*.48,Lag});
        AddRotation(Pose,"spine_01",{-Pitch*.36,Roll*.34,-Lag*.58});
        AddRotation(Pose,"spine_03",{Breathe*.52-Pitch*.22,Roll*.18,-Lag*.42+In.chestYaw*Look});
        AddRotation(Pose,"spine_04",{Breathe*.48,0,0});
        AddRotation(Pose,"clavicle_l",{0,-Lift,0});
        AddRotation(Pose,"clavicle_r",{0,Lift,0});
        const FVector Aim((In.elevation*Look+Pitch*.66-Breathe*.73),-Roll*.63,(In.yaw-In.chestYaw)*Look);
        AddRotation(Pose,"neck_01",Aim*.43);
        AddRotation(Pose,"neck_02",Aim*.24);
        AddRotation(Pose,"head",Aim*.33);
        if (In.action==Seal || In.action==Finisher)
        {
            // The portrait lens follows the cranium. Keep the line to the
            // opponent off the optical axis, lifting the chin with the blink.
            const double Hold=rift::sstep(.22f,.60f,In.sealTime)*rift::sstep(.61f,.31f,SinceSeal);
            const double Rise=rift::sstep(-.018f,.155f,SinceSeal);
            const FVector Angle=FVector(-3.+10.*Rise,-2.5,9.-2.*Rise)*Hold;
            AddRotation(Pose,"neck_01",Angle*.46);
            AddRotation(Pose,"head",Angle*.54);
        }
        if (In.action==Recover)
        {
            double LookUp=12.*rift::sstep(.24f,.46f,In.phase)*rift::sstep(.76f,.52f,In.phase);
            const FBone Head=Find(Pose,"head");
            if (Head.IsValid() && In.contempt>0)
            {
                const FQuat Frame=Component(Pose,Head).GetRotation()*Component(Pose,Head,true).GetRotation().Inverse();
                const FVector Sight=Frame.GetAxisY();
                const double Elevation=FMath::RadiansToDegrees(FMath::Atan2(Sight.Z,Sight.Size2D()));
                LookUp=FMath::Lerp(LookUp,FMath::Clamp(8.-Elevation,0.,38.),In.contempt);
            }
            AddRotation(Pose,"neck_01",{LookUp*.45,0,0});
            AddRotation(Pose,"head",{LookUp*.55,-3.*In.contempt,5.*In.contempt});
        }
        TurnGuard(Pose,In);
        // Measure the final trunk line after the guard's shoulder turn.
        if (In.air)
        {
            FlightPose(Pose,In);
            // Flight decelerates just above the ground. Reach for the contact
            // key there, leaving the full knee compression to the grounded clip.
            if (In.action==Hover && In.settle>0) MixClip(Out,Land,0.f,.39f*In.settle);
        }
        else
        {
            TransferWeight(Pose,In);
            GroundStride(Pose,In);
            Evade(Pose,In);
        }
        LeapPose(Pose,In);
        // The lean also tilts the arm. Lift the projecting palm back toward
        // the target while leaving overhead cuts and the guarding arm free.
        if (In.drive>0 && (In.action==Heavy || In.action==Strike1 || In.action==Strike2 || In.action==Clip::Cast))
        {
            const double LiftArm=FMath::Clamp((In.air ? 17. : 10.)+.65*In.elevation,-8.,31.)*In.drive;
            AddRotation(Pose,In.action==Strike2 ? "upperarm_l" : "upperarm_r",{LiftArm,0,0});
        }
        Gesture(Pose,In);
        GuardPose(Pose,In);
        ShapeHand(Pose,In,true);
        ShapeHand(Pose,In,false);
    }
};

// The same axial shortening is used by the static model and the live hero.
// Offset only the upper two links, leaving the clavicle sockets untouched.
#if !UE_BUILD_SHIPPING
static void SeatNoEdge(FCompactPose& Pose)
{
    const auto Lower=[&](FName Name,double Cm)
    {
        const FBone Index=Find(Pose,Name);
        if(!Index.IsValid())return;
        const FQuat Bind=Component(Pose,Pose.GetParentBoneIndex(Index),true).GetRotation();
        Pose[Index].AddToTranslation(Bind.UnrotateVector(FVector(0.,0.,-Cm)));
    };
    Lower(TEXT("neck_02"),.36);
    Lower(TEXT("head"),1.04);
}
#endif

struct FPlant
{
    bool bLocked=false;
    float Step=1.f;
    FVector Anchor=FVector::ZeroVector;
    FVector Offset=FVector::ZeroVector;
};

// The UE 5.8 stock node reads GetNodeIndex() in Evaluate_AnyThread even on a
// native proxy (no compiled NodeData). Keep our own outgoing pose and decay
// velocity before crossfading. A second interruption starts from the blended pose.
struct FDeadBlend final : FAnimNode_Base
{
    FPoseLink Source;
    TArray<FTransform> Previous, Latest, Exit;
    TArray<FVector> Linear, Angular;
    float Age=0, Duration=0, LastStep=0;
    uint16 Serial=0;

    virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override
    {
        Source.Initialize(Context);
        Latest.Reset(); Previous.Reset(); Duration=0;
    }
    virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override
    {
        Source.CacheBones(Context);
    }
    virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override
    {
        Source.Update(Context);
    }

    void Apply(FPoseContext& Out,const Plan& Input)
    {
        Source.Evaluate(Out);
        auto& Pose=Out.Pose;
        const int32 Num=Pose.GetNumBones();
        const uint16 Current=Pose.GetBoneContainer().GetSerialNumber();
        const float Dt=Input.dt;
        if (Input.reset || Latest.Num()!=Num || Serial!=Current)
        {
            Serial=Current;
            Latest.SetNum(Num);
            for (FBone I : Pose.ForEachBoneIndex()) Latest[I.GetInt()]=Pose[I];
            Previous=Latest;
            Duration=LastStep=0;
            return;
        }
        if (Input.blend>0)
        {
            Duration=Input.blend;
            Age=0;
            Exit=Latest;
            Linear.SetNum(Num);
            Angular.SetNum(Num);
            const double Rate=LastStep>.0001f ? 1./LastStep : 0.;
            for (int32 I=0; I<Num; ++I)
            {
                Linear[I]=((Latest[I].GetLocation()-Previous[I].GetLocation())*Rate).GetClampedToMaxSize(160.);
                FQuat Q=Latest[I].GetRotation()*Previous[I].GetRotation().Inverse();
                Q.EnforceShortestArcWith(FQuat::Identity);
                Angular[I]=(Q.ToRotationVector()*Rate).GetClampedToMaxSize(14.);
            }
        }
        Age+=Dt;
        if (Duration>0 && (Age<Duration || Input.actionMix<1.f))
        {
            const double Base=rift::sstep(0,Duration,Age);
            const double Alpha=FMath::Min(double(Input.actionMix),Base);
            const FBone Spine=Find(Pose,"spine_01");
            // Integral of v(t)=v0*exp(-lambda*t). Limit carry to ~35 ms.
            const double Travel=(1.-FMath::Exp(-28.*Age))/28.;
            for (FBone I : Pose.ForEachBoneIndex())
            {
                const int32 K=I.GetInt();
                FTransform Projected=Exit[K];
                Projected.AddToTranslation(Linear[K]*Travel);
                Projected.SetRotation((FQuat::MakeFromRotationVector(Angular[K]*Travel)*Projected.GetRotation()).GetNormalized());
                const bool bStride=Input.layer>0 && Spine.IsValid() && I!=Spine &&
                    !Pose.GetBoneContainer().BoneIsChildOf(I,Spine);
                Pose[I].BlendWith(Projected,1.-(bStride?FMath::Lerp(Alpha,Base,double(Input.layer)):Alpha));
            }
        }
        // The airborne root already rises with the gameplay trajectory.
        // Filter only the additional local lift left in the takeoff clip,
        // starting after toe-off. Keep compression and the feet solver intact.
        if (Dt>0 && Input.air && Input.action==Takeoff && Input.phase<.70f)
        {
            const FBone Pelvis=Find(Pose,"pelvis");
            if(Pelvis.IsValid())
            {
                const double Up=Pose[Pelvis].GetLocation().Z-Latest[Pelvis.GetInt()].GetLocation().Z;
                const double Lag=FMath::Exp(-21.*Dt)*rift::sstep(.70f,.40f,Input.phase);
                Pose[Pelvis].AddToTranslation(FVector(0,0,-FMath::Max(0.,Up)*Lag));
            }
        }
        if (Dt>0)
        {
            Swap(Previous,Latest);
            for (FBone I : Pose.ForEachBoneIndex()) Latest[I.GetInt()]=Pose[I];
            LastStep=Dt;
        }
    }
};

struct FProxy final : public FAnimInstanceProxy
{
    FLayers Layers;
    FDeadBlend Transition;
    FPlant Plants[2];
#if !UE_BUILD_SHIPPING
    bool bBracerFit=false;
    bool bFigureStand=false;
    bool bShortNoEdge=false;
    FVector GuardTurn=FVector::ZeroVector;
#endif
    float BracedAt=-99.f;
    double ContactY=0., ContactPitch=0.;

    explicit FProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
    {
        Transition.Source.SetLinkNode(&Layers);
    }
    virtual FAnimNode_Base* GetCustomRootNode() override { return &Transition; }
    virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Out) override
    {
        Out.Add(&Layers);
        Out.Add(&Transition);
    }
    virtual void PreUpdate(UAnimInstance* Instance,float Seconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Seconds);
        const auto* Anim=CastChecked<URiftAnim>(Instance);
        Layers.In=Anim->Input;
#if !UE_BUILD_SHIPPING
        bShortNoEdge=!Layers.In.boss && RiftAtelier::ShortNoEdgeNeck();
        GuardTurn=FVector::ZeroVector;
        const bool bTurntable=Layers.In.boss && RiftAtelier::Active() && RiftAtelier::Desk().Now().GuardNeutral;
        if(bTurntable){
            const auto& View=RiftAtelier::Desk().Now();
            GuardTurn=FVector(View.TargetPitch,0.,View.TargetYaw);
        }
        bFigureStand=Layers.In.boss ? (RiftAtelier::Desk().bGuardStand||bTurntable) :
            RiftAtelier::FigureStand() && !RiftAtelier::MotionDesk();
        bBracerFit=!Layers.In.boss && RiftAtelier::Active() && RiftAtelier::Desk().Now().CheckBracers;
#endif
        for (int32 I=0; I<Anim->Sequences.Num(); ++I) Layers.Assets[I]=Anim->Sequences[I];
    }
    // Measure against the contact pose. The authored clip and stance
    // already recoil, so only correct the missing travel and pitch. The
    // interrupted pose blends out underneath this layer before foot IK.
    void Brace(FCompactPose& Pose)
    {
        const auto& In=Layers.In;
        if (In.reset) BracedAt=-99.f;
        if (In.braceClock<0 || (In.brace<=0 && BracedAt==In.parryStamp)) return;
        const FBone Hip=Find(Pose,"pelvis"), Neck=Find(Pose,"neck_01");
        if (!Hip.IsValid() || !Neck.IsValid()) return;
        const FVector Centre=Component(Pose,Hip).GetLocation();
        const FVector Spine=Component(Pose,Neck).GetLocation()-Centre;
        const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Spine.Y,Spine.Z));
        if (BracedAt!=In.parryStamp)
        {
            BracedAt=In.parryStamp;
            ContactY=Centre.Y;
            ContactPitch=Pitch;
        }
        const double Travel=(ContactY-15.-Centre.Y)*In.brace;
        const FTransform Parent=Component(Pose,Pose.GetParentBoneIndex(Hip));
        Pose[Hip].AddToTranslation(Parent.InverseTransformVectorNoScale(FVector(0,Travel,0)));
        const double Angle=(Pitch-ContactPitch+10.)*In.brace;
        AddRotation(Pose,"pelvis",{Angle,0,0});
        AddRotation(Pose,"neck_01",{-Angle*.52,0,0});
        AddRotation(Pose,"head",{-Angle*.32,0,0});
    }

    void Feet(FCompactPose& Pose)
    {
        const auto& In=Layers.In;
        const FBone Pelvis=Find(Pose,"pelvis");
        const FBone Feet[2]={Find(Pose,"foot_l"), Find(Pose,"foot_r")};
        if (!Pelvis.IsValid() || !Feet[0].IsValid() || !Feet[1].IsValid()) return;
        const bool bDash = In.action>=DashFwd && In.action<=DashRight;
        if (!In.ground)
        {
            Plants[0]={}; Plants[1]={}; return;
        }
        const FTransform& World=GetComponentTransform();
        FVector Goals[2], Ankles[2];
        double Clearances[2];
        for (int32 S=0; S<2; ++S)
        {
            const FBone Foot=Feet[S], Ball=Find(Pose,S ? "ball_r" : "ball_l");
            const FTransform Rest=Component(Pose,Foot,true);
            Ankles[S]=Component(Pose,Foot).GetLocation();
            if (In.support>.001f)
            {
                // A left lead for the hero, right for the enemy. Use a single
                // footprint across wind-up, contact and recovery instead of
                // chasing the ankles carried around by pelvis rotation.
                const double Sign=S ? -1. : 1.;
                const bool bRear=bool(S)!=In.boss;
                const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(-Sign*(bRear ? 34. : 11.)));
                const FQuat Push(FVector::ForwardVector,FMath::DegreesToRadians(bRear ? -18.*In.drive : 0.));
                const FQuat Desired=Turn*Push*Rest.GetRotation();
                const FQuat Parent=Component(Pose,Pose.GetParentBoneIndex(Foot)).GetRotation();
                Pose[Foot].SetRotation(FQuat::Slerp(Pose[Foot].GetRotation(),Parent.Inverse()*Desired,In.support).GetNormalized());
                const FVector Base(Sign*(In.boss ? 29. : 25.),bRear ? -29. : 23.,Rest.GetLocation().Z);
                Ankles[S]=FMath::Lerp(Ankles[S],Base,In.support);
            }
            // Two sole points let the heel lift at toe-off without pushing the toe through the court.
            double& Clearance=Clearances[S];
            Clearance=Ankles[S].Z-Rest.GetLocation().Z;
            if (Ball.IsValid())
            {
                const FVector ToToe=Component(Pose,Ball).GetLocation()-Component(Pose,Foot).GetLocation();
                Clearance=FMath::Min(Clearance,Ankles[S].Z+ToToe.Z-Component(Pose,Ball,true).GetLocation().Z);
            }
        }
        // Different inseam ratios can leave BOTH soles as much as 9 cm above the
        // floor at the bottom of Crush. Move the hips with the support foot first.
        // Preserve the flight phase of a running step and the intentional dash hop.
        const float Travel=In.action==None ? In.motion : In.layer;
        const float Hop=bDash ? rift::sstep(.04f,.16f,In.phase)*rift::sstep(.89f,.72f,In.phase) : 0.f;
        // Keep the outside toe on the court during the first ~74 ms of
        // propulsion. Release the anchor as the shin starts to lift.
        const bool bSliding=bDash && In.phase>.13f && In.phase<.84f;
        const double Flight=rift::sstep(.3f,1.f,Travel)*In.run;
        const double Grounding=FMath::Clamp(FMath::Min(Clearances[0],Clearances[1]),0.,14.)*
                               (1.-Hop)*(1.-Flight);
        Pose[Pelvis].AddToTranslation(FVector(0,0,-Grounding));
        double Drop=0.;
        for (int32 S=0; S<2; ++S)
        {
            const FBone Foot=Feet[S];
            const FVector Ankle=Ankles[S];
            // End the plant with the push-off, before a rear leg at full
            // reach can pull the pelvis down for a single frame. Let the
            // original ankle arc take over again on the forward swing.
            const float Beat=In.gait-(S?.5f:0.f);
            const float Cycle=Beat<0.f ? Beat+1.f : Beat;
            const double PushOff=In.action==None ? Flight*rift::sstep(.48f,.90f,In.surge)*
                rift::sstep(.116f,.232f,Cycle)*rift::sstep(.40f,.25f,Cycle) : 0.;
            const double Clearance=Clearances[S]-Grounding;
            auto& Plant=Plants[S];
            const FVector Raw=World.TransformPosition(Ankle);
            // Let the legs absorb the hit without lifting off their world
            // anchors during hit stop. Use the same reach cap as a stride.
            const double Limit=Travel>.25f || In.intercept>.5f ? 28. : 17.-6.*In.support;
            const double Drift=FVector::Dist2D(Plant.Anchor,Raw);
            if (bSliding)
            {
                Plant.bLocked=false;
                Plant.Step=1.f;
            }
            else if (Plant.bLocked && (Clearance>4.5 || PushOff>.24))
                Plant.bLocked=false;
            else if (Plant.bLocked && Drift>Limit && (Plants[1-S].Step>=1.f || Drift>35.))
            {
                // During a pivot or a change of guard the authored ankle can
                // cross the reach limit while still on the ground. Pick it up
                // from its world anchor instead of dragging it along the floor.
                Plant.Step=0.f;
                Plant.bLocked=false;
            }
            double Lift=0.;
            if (Plant.Step<1.f)
            {
                Plant.Step=FMath::Min(1.f,Plant.Step+In.dt/(Travel>.25f?.105f:.14f));
                Plant.Offset=(Plant.Anchor-Raw).GetClampedToMaxSize2D(38.)*(1.-rift::sstep(0,1,Plant.Step));
                Lift=6.5*FMath::Sin(UE_PI*Plant.Step);
            }
            else if (Plant.bLocked) Plant.Offset=Plant.Anchor-Raw;
            else Plant.Offset*=FMath::Exp(-28.f*In.dt);
            // Catch the first grounded sample, including the last substep of a
            // replant. Waiting until the next pose let a fast root pull it away.
            if (!bSliding && !Plant.bLocked && Plant.Step>=1.f && Clearance<1.6 && PushOff<=.24)
            {
                Plant.Offset=Plant.Offset.GetClampedToMaxSize2D(Limit*.7);
                Plant.Anchor=Raw+Plant.Offset;
                Plant.bLocked=true;
            }
            Goals[S]=Ankle+World.InverseTransformVectorNoScale(FVector(Plant.Offset.X,Plant.Offset.Y,0));
            Goals[S].Z-=FMath::Clamp(Clearance,-30.,Plant.bLocked ? 4.5 : 0.);
            Goals[S].Z+=FMath::Max(0.,FMath::Max(Lift,11.5*PushOff)-FMath::Max(0.,Clearance));
            const FBone Knee=Pose.GetParentBoneIndex(Foot);
            const FVector Thigh=Component(Pose,Pose.GetParentBoneIndex(Knee)).GetLocation();
            const double Length=Pose[Knee].GetTranslation().Size()+Pose[Foot].GetTranslation().Size()-.15;
            const double Height=FMath::Sqrt(FMath::Max(0.,Length*Length-FVector::DistSquared2D(Thigh,Goals[S])));
            Drop=FMath::Max(Drop,Thigh.Z-Goals[S].Z-Height);
        }
        Pose[Pelvis].AddToTranslation(FVector(0,0,-FMath::Min(Drop,10.)));
        for (int32 S=0; S<2; ++S)
            Reach(Pose,Feet[S],Goals[S],FVector((S ? -1. : 1.)*(6.+10.*In.support),22,0));
    }

    // Solve constraints after transition extrapolation, otherwise even a planted foot drifts.
    virtual bool Evaluate(FPoseContext& Out) override
    {
#if !UE_BUILD_SHIPPING
        if(bFigureStand)
        {
            // Fixed neutral body. Facial evaluation remains independent.
            Out.ResetToRefPose();
            if(Layers.In.boss)
            {
                AddRotation(Out.Pose,"neck_01",GuardTurn*.29);
                AddRotation(Out.Pose,"neck_02",GuardTurn*.38);
                AddRotation(Out.Pose,"head",GuardTurn*.33);
            }
            if(bShortNoEdge)SeatNoEdge(Out.Pose);
            return true;
        }
#endif
        if (Layers.In.reset) { Plants[0]={}; Plants[1]={}; }
        Transition.Apply(Out,Layers.In);
        KineticLink(Out.Pose,Layers.In);
        Brace(Out.Pose);
        Feet(Out.Pose);
        const auto& In=Layers.In;
        ApplySeal(Out.Pose,In);
        // The off hand in the guard can fold back into its cuff during
        // the palm turn. Bound local rotation after inertial blending, then
        // ease the limit out with the guard. Keep the striking palm free.
        const double StrideArm=In.action==None && In.ground ?
            In.motion*rift::sstep(.30f,.93f,In.run)*rift::sstep(.22f,.84f,In.surge) : 0.;
        if(!In.boss && (In.guardRelease<.15f || In.action==Clip::Cast || StrideArm>0.))
        {
            auto EaseJoint=[&](FName Name,double Degrees,double Weight)
            {
                const FBone Bone=Find(Out.Pose,Name);
                if(!Bone.IsValid())return;
                const FQuat Bind=Out.Pose.GetRefPose(Bone).GetRotation();
                const FQuat Current=Out.Pose[Bone].GetRotation();
                const double Angle=Bind.AngularDistance(Current);
                const double Limit=FMath::DegreesToRadians(Degrees);
                if(Angle>Limit)
                    Out.Pose[Bone].SetRotation(FQuat::Slerp(Current,Bind,Weight*(1.-Limit/Angle)).GetNormalized());
            };
            const double Release=rift::sstep(.15f,.05f,In.guardRelease);
            if(Release>0.)
            {
                EaseJoint(TEXT("hand_l"),34.,Release);
                EaseJoint(TEXT("lowerarm_l"),50.,Release);
            }
            if(In.action==Clip::Cast)EaseJoint(TEXT("lowerarm_r"),100.,1.);
            // Preserve a gap at the inner edge of the bracer at full stride.
            if(StrideArm>0.)
            {
                EaseJoint(TEXT("lowerarm_l"),98.,StrideArm);
                EaseJoint(TEXT("lowerarm_r"),98.,StrideArm);
            }
        }
#if !UE_BUILD_SHIPPING
        if(bBracerFit)FitBracers(Out.Pose);
#endif
        if(!In.boss)
        {
            // Shorten the two cervical links in local space after blending.
            // CopyPose, sockets, hair and face all inherit the same head pose.
            auto Seat=[&](FName Name,double Centimetres)
            {
                const FBone Joint=Find(Out.Pose,Name);
                if(!Joint.IsValid())return;
                const FVector Offset=Out.Pose[Joint].GetTranslation();
                const double Length=Offset.Size();
                if(Length>Centimetres)
                    Out.Pose[Joint].SetTranslation(Offset*(1.-Centimetres/Length));
            };
            Seat(TEXT("neck_01"),.60);
            Seat(TEXT("neck_02"),1.00);
#if !UE_BUILD_SHIPPING
            if(bShortNoEdge)SeatNoEdge(Out.Pose);
#endif
        }
        return true;
    }
};
}

FAnimInstanceProxy* URiftAnim::CreateAnimInstanceProxy() {return new RiftMotion::FProxy(this);}
void URiftAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) {delete InProxy;}

void URiftAnim::Sync(const rift::Duel& State, bool bOpponent, bool bReset)
{
    using namespace rift::anim;
    if (Sequences.IsEmpty())
    {
        Sequences.SetNumZeroed(Count);
        for (int32 I=1; I<Count; ++I)
        {
            if ((bOpponent && I>=Strike1 && I<=Defeat && I!=Ward && I!=Victory) || (!bOpponent && I>=Slash && I<=Yield)) continue;
            const TCHAR* Set=I>=WalkFwd ? TEXT("Common") : I>=Slash || ((I==Stance || I==Ward) && bOpponent) ? TEXT("Boss") : TEXT("Hero");
            const FString Name=FString::Printf(TEXT("A_%s_%s"),Set,UTF8_TO_TCHAR(Names[I]));
            const FString Package=TEXT("/Game/Rift/Anim/")+Name;
            if (FPackageName::DoesPackageExist(Package))
                Sequences[I]=LoadObject<UAnimSequence>(nullptr,*(Package+TEXT(".")+Name));
            if (!Sequences[I]) UE_LOG(LogTemp,Warning,TEXT("Rift motion missing %s"),*Name);
        }
        bReset=true;
    }
    Input.update(State,bOpponent,bReset);
}
