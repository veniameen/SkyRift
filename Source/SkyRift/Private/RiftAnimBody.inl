// Additive direction to the existing, retargeted MetaHuman motions. All
// controls are relative to the sampled skeleton (+Y ahead, +X left, +Z up).
// No additional sequence clock, root motion or world-space character offset.

static void SetBodyLine(FCompactPose& Pose,double Desired,double Weight)
{
    const FBone Hips=Find(Pose,"pelvis"), Neck=Find(Pose,"neck_01");
    if (!Hips.IsValid() || !Neck.IsValid()) return;
    const FVector Spine=Component(Pose,Neck).GetLocation()-Component(Pose,Hips).GetLocation();
    const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Spine.Y,Spine.Z));
    const double Bow=FMath::Clamp(Angle-Desired,-34.,32.)*Weight;
    AddRotation(Pose,"pelvis",{Bow*.40,0,0});
    AddRotation(Pose,"spine_01",{Bow*.32,0,0});
    AddRotation(Pose,"spine_03",{Bow*.28,0,0});
    AddRotation(Pose,"neck_01",{-Bow*.44,0,0});
    AddRotation(Pose,"head",{-Bow*.40,0,0});
}

static void GroundStride(FCompactPose& Pose,const Plan& In)
{
    if (In.action!=None || !In.ground) return;
    const FBone Hip=Find(Pose,"pelvis");
    if (!Hip.IsValid()) return;
    const double Free=1.-.85*In.recoil;
    const double Beat=FMath::Sin(In.breath+.67f);
    const double Sway=FMath::Sin(In.breath*.53f+(In.boss?1.95f:0.f));
    const double Still=(1.-In.motion)*Free;
    // At rest change supporting leg gradually. The rear heel stays planted.
    // The guard reads as a challenge in silhouette, the player stands loose.
    if (Still>.005)
    {
        const double Combat=In.readiness;
        const double Weight=Still*(In.boss ? -1. : 1.);
        const double YieldToHeel=Sway*(1.9+1.4*Combat);
        const double Sink=Combat*(In.boss ? 6.4 : 4.7);
        Pose[Hip].AddToTranslation(FVector(Weight*(YieldToHeel+1.8*Combat),
            Still*(Beat+1.6*Combat),Still*(.91*Beat-Sink)));
        const double Turn=Weight*(3.1*Sway+Combat*(In.boss?11.:7.));
        AddRotation(Pose,"pelvis",{0,Weight*2.7*Sway,Turn});
        AddRotation(Pose,"spine_02",{-Still*(1.5*Beat+6.*Combat),-Weight*2.*Sway,-Turn*1.52});
        AddRotation(Pose,"neck_01",{Still*(1.5*Beat+4.*Combat),0,Turn*.52});
        const bool LeadLeft=!In.boss;
        const double Sign=LeadLeft ? 1. : -1.;
        GuideArm(Pose,LeadLeft,{-Sign*6.,39.+3.7*Beat,-8.+4.*Sway},
            Still*Combat*(In.boss?.78:.86));
        GuideArm(Pose,!LeadLeft,{-Sign*(17.+3.8*Sway),In.boss?-18.:-9.,-31.+3.4*Beat},
            Still*Combat*.71);
        AddRotation(Pose,LeadLeft?"hand_l":"hand_r",{6.*Beat*Still,2.*Weight*Sway,4.*Sway*Still});
    }

    if (In.motion<.001f) return;
    // Reference 72:43.52 / 72:44.80. The front hand rises to the collar
    // while the elbow on the other side clears the waist. Manny supplies
    // the legs. Let the shoulder girdle turn against each new support leg.
    const double W=In.motion*Free;
    const double Lunge=rift::sstep(.04f,.78f,In.surge);
    const double Rush=W*Lunge*In.run;
    // Load the supporting hip first. The shoulder girdle turns before
    // the wrist reaches the end of the arc, even on a short sprint.
    const double BeatAngle=2.*UE_PI*In.gait;
    const double Swing=FMath::Cos(BeatAngle+.16);
    const double Rebound=FMath::Sin(2.*BeatAngle-.87);
    const double RibLag=FMath::Cos(BeatAngle-.24);
    const double Push=FMath::Clamp((In.surge-In.trailForward)*2.1,-.8,1.);
    const double Check=FMath::Clamp((In.slide-In.trailRight)*2.7,-1.,1.);
    const double Speed=In.sprint;
    const double Twist=Rush*(In.boss?14.:9.+4.*Speed);
    const double WeightShift=W*(In.slide*2.2+Check*3.);
    const double Lift=Rush*((In.spring-.65)*2.65-1.6*Speed-(In.boss?3.8:0.));
    Pose[Hip].AddToTranslation(FVector(-WeightShift+1.55*Swing*Rush,3.*Push*W+1.4*Rebound*Rush,Lift));
    SetBodyLine(Pose,9.+Lunge*(In.run*(In.boss?25.:9.)+Speed*(In.boss?15.:20.))
        +Rush*((In.boss?4.8:3.2)*Rebound+.9*RibLag)
        +9.*Push-8.*In.brake,W*(.33+.67*In.run));
    // Right hand ahead when the left foot lands. Corresponding shoulder
    // travels forward via a negative rotation around mesh Z.
    const double Bank=2.7*Rush*FMath::Sin(BeatAngle-.22);
    // Reach from the rib cage without tipping the pelvis and its support foot.
    const double Reach=In.boss?0.:Rush*Speed;
    AddRotation(Pose,"spine_01",{-2.5*Reach,-WeightShift*.70-Bank*.55,-Twist*.48*Swing});
    AddRotation(Pose,"spine_04",{-3.5*Reach,-WeightShift*.62-Bank*.45,-Twist*.52*RibLag});
    const double Counter=Twist*(.48*Swing+.52*RibLag);
    AddRotation(Pose,"neck_01",{1.5*Rush*Rebound+2.6*Reach,WeightShift*.90+.52*Bank,Counter*.66});
    AddRotation(Pose,"head",{.6*Rush*Rebound+2.9*Reach,WeightShift*.21+.21*Bank,Counter*.34});
    if (Rush<.01) return;
    for (int32 S=0;S<2;++S)
    {
        const double Sign=S ? -1. : 1.;
        const double Phase=-Sign*FMath::Cos(BeatAngle-.18);
        const double Carry=-Sign*FMath::Sin(BeatAngle-.18);
        const double Drive=.5+.5*Phase;
        const double High=Drive*Drive;
        const double Catch=rift::sstep(.36f,.99f,float(Drive));
        // The elbow passes behind first. The wrist cuts close to the ribs
        // on its way forward, then lifts as the opposite boot plants.
        const double Lateral=11.-(In.boss?18.:13.)*High+3.6*Carry;
        const double Forward=-29.+(In.boss?57.:66.)*Drive+10.*Catch-4.*Carry;
        const double Up=-34.+(In.boss?42.:31.)*High+Speed*5.*High+7.*Carry;
        AddRotation(Pose,S?"clavicle_r":"clavicle_l",
            {0,-Sign*((In.boss?4.:1.9)*Drive+2.*Carry)*Rush,-(In.boss?6.:1.8)*Swing*Rush});
        GuideArm(Pose,S==0,{Sign*Lateral,Forward,Up},Rush*(.65+.27*Speed));
        AddRotation(Pose,S?"hand_r":"hand_l",
            {Rush*(7.*Catch-5.*Carry),Sign*Rush*6.*Carry,-Sign*Rush*5.*High});
    }
}

static void LeapPose(FCompactPose& Pose,const Plan& In)
{
    if (!In.leap || In.action==AirDash || In.action==Finisher || In.action==Defeat) return;
    const FBone Hip=Find(Pose,"pelvis");
    if (!Hip.IsValid()) return;
    const bool Free=In.action==Takeoff;
    const double Fold=In.tuck, ReachFloor=In.reachDown;
    const double Push=In.gather;
    const double Side=In.leadLeft?1.:-1.;
    const double Lift=rift::sstep(.055f,.145f,In.jumpAge);
    // Preload on the floor, then trail the pivot leg on the way up.
    // During a cast only the legs are redirected, preserving aim and guard.
    if (Free)
    {
        Pose[Hip].AddToTranslation(FVector(Side*2.*Fold,-2.*Push,-5.7*Push-4.1*Fold));
        SetBodyLine(Pose,9.+12.*Push+15.*Fold+9.*ReachFloor+.9*In.pitch,.80);
        const double Turn=Side*(12.*Fold-6.*ReachFloor);
        AddRotation(Pose,"pelvis",{0,-6.*In.slide,Turn});
        AddRotation(Pose,"spine_03",{0,4.*In.slide,-Turn*1.64});
        AddRotation(Pose,"neck_01",{0,2.*In.slide,Turn*.64});
        GuideArm(Pose,!In.leadLeft,{-Side*(9.+32.*ReachFloor),
            -21.*Push+42.*Lift-31.*ReachFloor,-35.+43.*Fold+13.*ReachFloor},.89);
        GuideArm(Pose,In.leadLeft,{Side*(15.+28.*ReachFloor),
            -16.-15.*Fold+21.*ReachFloor,-29.+13.*Fold+11.*ReachFloor},.91);
    }
    if (Lift<.001) return;
    for (int32 S=0;S<2;++S)
    {
        const FBone Knee=Find(Pose,S?"calf_r":"calf_l"), Foot=Find(Pose,S?"foot_r":"foot_l");
        if (!Foot.IsValid() || !Knee.IsValid()) continue;
        const double Sign=S ? -1. : 1.;
        const bool Leading=(S==0)==In.leadLeft;
        const FVector Upper=Leading?FVector(10.,15.+25.*Fold,-37.+28.*Fold):
            FVector(6.,-6.-11.*Fold,-40.+5.*Fold);
        const FVector Lower=Leading ? FVector(-4.,-16.-4.*Fold,-42.+4.*Fold):
            FVector(7.,-22.-23.*Fold,-38.+28.*Fold);
        const FVector Plant(9.,Leading ? 12. : -3.,-43.);
        const FVector Heel(2.,Leading ? -2. : -21.,-43.);
        const FVector Mirror(Sign,1.,1.);
        DirectLink(Pose,Knee,Mirror*FMath::Lerp(Upper,Plant,ReachFloor),Lift);
        DirectLink(Pose,Foot,Mirror*FMath::Lerp(Lower,Heel,ReachFloor),Lift);
        const double Roll=(Leading ? 25.+8.*Fold : 42.+19.*Fold)*(1.-.92*ReachFloor);
        const FQuat Tip(FVector::ForwardVector,FMath::DegreesToRadians(-Roll));
        const FQuat Flare(FVector::UpVector,FMath::DegreesToRadians(-Sign*10.));
        const FQuat End=Component(Pose,Knee).GetRotation().Inverse()*Flare*Tip*Component(Pose,Foot,true).GetRotation();
        Pose[Foot].SetRotation(FQuat::Slerp(Pose[Foot].GetRotation(),End,Lift).GetNormalized());
    }
}

// Applied after the clip transition. A quick shot previously waited for the
// 108 ms gaze lead, then skipped the entire loaded posture at 30 Hz.
static void KineticLink(FCompactPose& Pose,const Plan& In)
{
    const FBone Hip=Find(Pose,"pelvis");
    if (!Hip.IsValid()) return;
    if (In.catchStep>.001f)
    {
        // A running landing can be cancelled by an attack. Preserve its
        // lower-body compression even when Land is no longer sampled.
        const double Stop=In.catchStep*In.motion;
        Pose[Hip].AddToTranslation(FVector(0,2.4*Stop,-9.6*Stop));
        AddRotation(Pose,"pelvis",{-5.*Stop,0,0});
        AddRotation(Pose,"neck_01",{4.*Stop,0,0});
    }
    if (In.prepare<.001f || In.recoil>.47f) return;
    const double W=In.prepare*(1.-In.brace)*(1.-In.recoil);
    const bool Left=In.action==Strike2;
    const double Side=Left ? -1. : 1.;
    const bool Hammer=In.action==Crush;
    const bool Fan=In.action==Spears;
    const bool Cross=In.action==Strike3 || In.action==Slash || In.action==Horizon;
    const bool Jab=In.action==Strike1 || Left || In.action==Thrust;
    const bool Sweep=Jab || Cross;
    const double Turn=W*Side*(Fan?5.:Hammer?9.:Cross?30.:Jab?25.:17.);
    const double Dip=W*(In.air?2.:In.boss?5.:Sweep?5.4:3.5);
    Pose[Hip].AddToTranslation(FVector(-Side*(Sweep?3.4:1.65)*W,-(Sweep?4.6:2.7)*W,-Dip));
    AddRotation(Pose,"pelvis",{0,2.5*W*Side,-Turn*.33});
    AddRotation(Pose,"spine_01",{-3.*W,0,Turn*.61});
    AddRotation(Pose,"spine_04",{0,0,Turn*.72});
    AddRotation(Pose,"neck_01",{2.*W,-1.7*W*Side,-Turn*.6});
    AddRotation(Pose,"head",{0,0,-Turn*.4});
    // Load the elbow first, leaving the trailing wrist room to rotate.
    // The summon opens from two low claws, the hammer from the high guard.
    if(Sweep)
    {
        // The elbow pulls first. The wrist rises late, leaving space for
        // the cuff beside the jaw on the diagonal cut. Extend the other
        // arm as a counterweight, then let the live clip take it back.
        const double Lift=rift::sstep(.32f,.96f,In.prepare+In.actionMix);
        const double Raise=Cross ? 26.*Lift : Left ? 12.*Lift : 6.*Lift;
        AddRotation(Pose,Left?"clavicle_l":"clavicle_r",{0,Side*(Cross?7.:3.)*W,Side*7.*W});
        GuideArm(Pose,Left,{-Side*(Cross?29.:18.),6.-12.*Lift,(Cross?-4.:-16.)+Raise},.81*W);
        GuideArm(Pose,!Left,{-Side*6.,48.,-9.+6.*Lift},.81*W);
        AddRotation(Pose,Left?"hand_l":"hand_r",{-11.*W,Side*7.*W,Side*13.*W});
    }
    else if(Hammer || Fan)
    {
        GuideArm(Pose,false,{-13.,28.,Hammer?7.:-18.},.67*W);
        GuideArm(Pose,true,{9.,36.,Hammer?-6.:-12.},.63*W);
    }
    else
    {
        GuideArm(Pose,Left,{-Side*15.,8.,-17.},.68*W);
        GuideArm(Pose,!Left,{-Side*5.,40.,-7.},.64*W);
        AddRotation(Pose,Left?"hand_l":"hand_r",{-7.*W,Side*7.*W,Side*11.*W});
    }
}
