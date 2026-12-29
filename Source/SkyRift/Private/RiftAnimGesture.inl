// Included in RiftMotion. These constraints act on the sampled pose, before
// transitions. Directions here are in mesh space, distances in centimetres.
// The pose at either end of a blend is still driven by its own live inputs.

// Place a hand relative to its moving shoulder. Keep bend in the elbow and
// carry the authored wrist angle with the forearm, unlike a locked palm.
static void GuideArm(FCompactPose& Pose,bool bLeft,const FVector& Offset,double Weight)
{
    if (Weight<.001) return;
    const FBone Hand=Find(Pose,bLeft ? "hand_l" : "hand_r");
    if (!Hand.IsValid()) return;
    const FBone Elbow=Pose.GetParentBoneIndex(Hand);
    if (!Elbow.IsValid()) return;
    const FBone Shoulder=Pose.GetParentBoneIndex(Elbow);
    if (!Shoulder.IsValid()) return;
    const double Sign=bLeft ? 1. : -1.;
    const FVector Origin=Component(Pose,Shoulder).GetLocation();
    const FVector From=Component(Pose,Hand).GetLocation();
    const FVector Joint=Component(Pose,Elbow).GetLocation();
    const double Span=Pose[Elbow].GetTranslation().Size()+Pose[Hand].GetTranslation().Size();
    const FVector To=Origin+Offset.GetClampedToMaxSize(Span*.97);
    const double W=FMath::Clamp(Weight,0.,1.);
    const FVector Goal=FMath::Lerp(From,To,W);
    // Swing the pole back with a trailing hand and down with a reaching one.
    // The lateral term keeps the forearm outside the wide sleeve on the return.
    const FVector Axis=Goal-Origin;
    const FVector Pole=(Origin+Goal)*.5+FVector(Sign*21.,Axis.Z*.60-8.,-Axis.Y*.58-13.);
    const FQuat LocalWrist=Pose[Hand].GetRotation();
    Reach(Pose,Hand,Goal,(Pole-Joint)*W);
    Pose[Hand].SetRotation(LocalWrist);
}

static void Sail(FCompactPose& Pose,const Plan& In)
{
    const bool bDive=In.action==AirDash;
    if (In.leap && !bDive) return;
    if (In.action!=Hover && In.action!=Takeoff && !bDive) return;
    const double W=rift::sstep(.22f,.88f,In.launch)*(1.-.75*In.recoil);
    const double Thrust=FMath::Max(0.,double(In.surge));
    const double Check=FMath::Clamp(double(In.brake)-.64*In.surge+.74*In.landApproach,0.,1.);
    const double Drift=FMath::Abs(In.slide);
    const double Up=FMath::Max(0.,double(In.climb));
    const double Descent=rift::sstep(-.08f,-.79f,In.climb);
    if (bDive)
    {
        // A backstep keeps the guard between the fighters. A lateral dodge
        // crosses the body with one forearm, opening the other into the bank.
        const double Move=rift::sstep(.06f,.23f,In.phase)*rift::sstep(.86f,.57f,In.phase);
        const double Lean=Move*(-22.*In.slide+In.twist*.19);
        AddRotation(Pose,"pelvis",{0,Lean*.62,-Lean*.45});
        AddRotation(Pose,"spine_03",{0,Lean*.38,Lean*.68});
        AddRotation(Pose,"neck_01",{0,-Lean*.64,-Lean*.20});
        // Brake through the elbows before opening the palms. Blend sides
        // across a reversal instead of exchanging the arms at zero speed.
        const double Left=rift::sstep(-.03f,-.37f,.62f*In.slide+.38f*In.trailRight);
        const double Catch=rift::sstep(.52f,.74f,In.phase)*rift::sstep(1.f,.8f,In.phase);
        for (int32 S=0;S<2;++S)
        {
            const double Side=S ? -1. : 1.;
            const double Outer=S ? 1.-Left : Left;
            const FVector Out(Side*(18.+24.*Drift),-30.+49.*Check,-27.+16.*Drift);
            const FVector Shield(-Side*5.,40.,4.+8.*Check);
            const double Blend=Move*(1.-Thrust*(1.-Outer));
            const FVector Release(Side*(33.+7.*Outer),9.+18.*(1.-Outer),-31.+14.*Check);
            const double Total=Blend+Catch*(1.-Blend);
            const FVector Arc=FMath::Lerp(Shield,Out,Outer)
                +FVector(Side*20.,0.,-18.)*(4.*Outer*(1.-Outer));
            const FVector Goal=FMath::Lerp(Arc,Release,
                Catch*(1.-Blend)/FMath::Max(Total,.001));
            GuideArm(Pose,S==0,Goal,W*Total*.9);
            AddRotation(Pose,S?"hand_r":"hand_l",{W*12.*Catch,Side*W*6.*Catch,0});
        }
        return;
    }

    // Left lead / sword fingers behind for the hero, right claw / open
    // counterweight for the guardian. Never drop both hands symmetrically.
    const bool LeadLeft=!In.boss;
    const double Sign=LeadLeft ? 1. : -1.;
    const double Beat=In.time*(In.boss?9.25:9.82);
    const double Chase=rift::sstep(.18f,.79f,.65f*In.surge+.35f*In.trailForward)*(1.-In.landApproach);
    const double Sweep=FMath::Clamp(1.7*(In.trailForward-In.surge),0.,1.);
    const double Spread=FMath::Clamp(.76*Descent+.64*Check+.54*Sweep,0.,1.);
    const double Rise=rift::sstep(.12f,.9f,float(Up));
    const double Open=In.boss ? .91 : .18;
    for (int32 S=0;S<2;++S)
    {
        const bool Left=S==0;
        const bool Lead=Left==LeadLeft;
        const double Side=Lead ? Sign : -Sign;
        const double Heave=3.6*FMath::Sin(In.breath-(Lead?.5f:1.04f));
        // Quiet arrival, then sweep the hands behind the hip on ascent.
        // The guardian holds the claws apart, the hero keeps one palm up.
        const FVector Rest=Lead ?
            FVector(Side*(4.+29.*Open)+6.*In.slide,30.-17.*Open,-21.+10.*Open+Heave) :
            FVector(Side*(21.+17.*Open+8.*Drift)+6.*In.trailRight,-14.+25.*Open,-42.+23.*Open-Heave);
        const FVector Stream(Side*(19.+7.*Open+4.*Drift),Lead?-14.:-26.,Lead?-49.:-44.);
        const FVector Brake(Side*(29.+13.*Drift+7.*Open)+7.*In.trailRight,
            (Lead?26.:-8.)+10.*Sweep,-26.+9.*Sweep+Heave);
        const FVector Hold=FMath::Lerp(FMath::Lerp(Rest,Stream,Rise),Brake,Spread);
        // Shoulder, elbow and wrist reach their extremes in succession.
        // Drop the hand in a wide arc as it passes the breastplate.
        const double Arm=Lead ? 1. : -1.;
        const double Shoulder=Arm*FMath::Sin(Beat);
        const double Swing=Arm*FMath::Sin(Beat-.57);
        const double Wrist=Arm*FMath::Sin(Beat-1.08);
        const double Pass=1.-Swing*Swing;
        const FVector Stroke(Side*(15.-6.*Swing+11.*Pass+4.*Open),
            -3.+43.*Swing,-7.+12.*Swing-29.*Pass+3.5*Wrist);
        AddRotation(Pose,Left?"clavicle_l":"clavicle_r",
            {0,-Side*W*Chase*3.5*Shoulder,Side*W*Chase*6.*Shoulder});
        GuideArm(Pose,Left,FMath::Lerp(Hold,Stroke,Chase),W*(Lead?.91:.94));
        AddRotation(Pose,Left?"hand_l":"hand_r",
            {W*((Lead?8.:-6.)*(1.-Chase)+13.*Spread-6.*Rise+12.*Chase*Wrist),
             Side*W*(6.+5.*Spread),-Side*W*(7.+Chase*9.*Swing)});
    }
}

static void TouchDown(FCompactPose& Pose,const Plan& In)
{
    // The clip supplies the first heel plant and crouch. The chest and loose
    // sleeve sink after the pelvis, then the chin leads the rise out of it.
    const double Fall=rift::sstep(.04f,.28f,In.phase)*rift::sstep(.63f,.36f,In.phase);
    const double Rise=rift::sstep(.31f,.57f,In.phase)*rift::sstep(.96f,.66f,In.phase);
    const double Catch=rift::sstep(.035f,.18f,In.phase)*rift::sstep(.52f,.26f,In.phase);
    const FBone Hip=Find(Pose,"pelvis");
    if (Hip.IsValid())
        Pose[Hip].AddToTranslation(FVector(3.2,2.1,-3.8)*Catch*(1.-In.motion));
    AddRotation(Pose,"spine_01",{-4.*Fall,3.*Catch,5.*Catch});
    AddRotation(Pose,"spine_04",{-6.*Fall+3.*Rise,2.*Fall,-8.*Fall});
    AddRotation(Pose,"neck_01",{5.*Rise+4.*Catch,-3.*Fall,2.*Fall});
    GuideArm(Pose,false,{-20.,-18.+21.*Fall,-31.-9.*Fall},.74*Fall);
    GuideArm(Pose,true,{9.,39.-19.*Fall,-24.-13.*Fall},.65*Catch);
}

static void FollowBlow(FCompactPose& Pose,const Plan& In)
{
    if (In.recoil<.001f) return;
    // A hit travels up the trunk. Keep the existing impact clip, with a
    // small delayed head reversal as the shoulders regain their line.
    const auto Pulse=[&](float Begin,float Peak,float End)
    {
        return In.recoil*rift::sstep(Begin,Peak,In.hitPhase)*rift::sstep(End,Peak,In.hitPhase);
    };
    const double Body=Pulse(0,.15f,.47f), Neck=Pulse(.12f,.33f,.71f), Return=Pulse(.39f,.66f,.98f);
    const double Side=In.hit==HitLeft ? -1. : In.hit==HitRight ? 1. : 0.;
    const double Back=In.hit==HitFront ? 1. : In.hit==HitBack ? -1. : 0.;
    const double Check=(In.boss?-1.:1.)*Body;
    const double Heavy=In.boss?.72:1.;
    AddRotation(Pose,"pelvis",FVector(Back,-Side,Check)*(3.*Body*Heavy));
    AddRotation(Pose,"spine_03",{5.*Back*Body,5.*Side*Body,-7.*Side*Body-5.*Check});
    AddRotation(Pose,"neck_01",{-4.*Back*Body, -4.*Side*Body, 4.*Side*Body});
    AddRotation(Pose,"head",FVector(6.*Back,7.*Side,-4.*Side)*(Neck-.54*Return));
    // A hit unbalances the two arms differently. Let the fingers remain
    // in the original shooting/guard pose while the upper arm trails.
    AddRotation(Pose,"upperarm_r",{7.*(Neck-Return)*Heavy,3.*Side*Body,-7.*Check});
    AddRotation(Pose,"upperarm_l",{-5.*(Neck-Return)*Heavy,5.*Side*Body,9.*Check});
}

// 72:48.64. The support arm unfolds after the projecting hand, then
// turns back at the wrist while the ribs are still moving forwards.
// Evaluate on the held clip phase so the two hands stop with the contact key.
static void StrikeArc(FCompactPose& Pose,const Plan& In)
{
    const bool Left=In.action==Strike2;
    const bool Palm=In.action==Heavy || In.action==Clip::Cast;
    const bool Wide=In.action==Strike3 || In.action==Slash || In.action==Horizon;
    const double Sign=Left ? 1. : -1.;
    const double Free=1.-In.recoil;
    const float P=In.samplePhase;
    // The lotus seal is two-handed until the last quarter of its own clip.
    const bool Lotus=In.action==Clip::Cast;
    const double Wind=Lotus?0.:rift::sstep(.09f,.245f,P)*rift::sstep(.435f,.265f,P);
    const double Draw=Free*Wind;
    const double Cut=Free*In.drive;
    const double Open=Free*(Lotus?rift::sstep(.77f,.985f,P):
        rift::sstep(.339f,.55f,P)*rift::sstep(.987f,.705f,P));
    const double Tail=Free*rift::sstep(.542f,.736f,P)*rift::sstep(.966f,.762f,P);
    const double Flick=Lotus?Open:Free*rift::sstep(.316f,.447f,P)*rift::sstep(.684f,.514f,P);
    const double Wake=Free*(In.follow-In.wake);
    // The right shoulder lives at -X. Positive Z retracts it and
    // negative Z sends it towards the opponent. Let the sternum carry
    // through the stop, then lift the ribs before the hand comes back.
    const double Extend=Lotus?0.:Free*rift::sstep(.306f,.466f,P)*rift::sstep(.815f,.588f,P);
    const double Sweep=Lotus?0.:Free*rift::sstep(.486f,.646f,P)*rift::sstep(.895f,.692f,P);
    const double Turn=Lotus?-7.*Sign*Open:
        Sign*((Wide?8.:5.)*Extend-(Wide?12.:8.)*Draw+6.*Sweep-5.*Tail);
    const double Bow=(Wide?5.:3.)*Draw-(In.action==Thrust?3.:Wide?10.:6.)*Extend-6.*Sweep;
    AddRotation(Pose,"spine_02",{Bow*.61,-Sign*4.5*Draw,Turn*.38});
    AddRotation(Pose,"spine_04",{Bow*.39+3.*Wake+3.*Tail,Sign*(5.*Open-2.*Tail),Turn*.62});
    AddRotation(Pose,"neck_01",{-Bow*.72-3.*Wake-2.*Tail,-Sign*2.*Open,-Turn*.67});
    AddRotation(Pose,"head",{0,0,-Turn*.33});
    const double Roll=Sign*(Draw*5.-Cut*6.-Wake*7.);
    AddRotation(Pose,Left?"clavicle_l":"clavicle_r",
        {0,-Roll-Sign*9.*Extend,Roll*.8+Sign*(12.*Extend-7.*Draw)});
    if(!Lotus)
    {
        // Put the fist outside the pauldron during the draw. Move the
        // wrist in a forward arc, not a chord through the near shoulder.
        // The elbow stays bent at the stop (GuideArm caps the span).
        const bool Wave=In.action==Horizon;
        const bool Hook=In.action==Slash;
        const double Rise=Wave?42.:Hook?14.:Wide?32.:Left?-3.:-15.;
        GuideArm(Pose,Left,{Sign*(Wide?35.:19.),Wide?-8.:2.,Rise},.55*Draw);
        const double Aim=FMath::Clamp(.60*In.elevation,-17.,20.);
        const double Cross=Wide ? 7.+19.*Sweep : Left ? -3.-8.*Sweep : 3.;
        const double Level=Wave?4.:Hook?-6.:Wide?-10.:In.action==Thrust?-4.:3.;
        const double Drop=Wide&&!Wave ? 19. : 6.;
        GuideArm(Pose,Left,{-Sign*Cross,63.-13.*Sweep,Level+Aim-Drop*Sweep},
            (Wide?.72:.85)*Extend);
    }
    AddRotation(Pose,Left?"hand_l":"hand_r",
        {Flick*(Palm?7.:3.)-9.*Draw,Sign*(8.*Draw-10.*Tail),Roll+Sign*6.*Tail});
    const double Rear=Palm?44.:Wide?43.:Left?36.:31.;
    const double Back=Palm?-29.:Wide?-32.:Left?-27.:-31.;
    const double Lift=Palm?2.:Wide?-9.:Left?-12.:-18.;
    const FVector Trail(-Sign*(Rear-7.*Tail),Back-10.*Wake+20.*Tail,Lift+9.*Wake-19.*Tail);
    GuideArm(Pose,!Left,Trail,Open*(In.boss?.88:Palm?.92:.89));
    AddRotation(Pose,Left?"hand_r":"hand_l",
        {-12.*Wake-9.*Tail,Sign*11.*Open,Sign*(16.*Wake+9.*Tail)});
}

// Separate the guardian's vertical hammer from his airborne summon.
// Stagger the elbows and roll the hands outwards in sequence. Both arms
// return to the sampled hammer trajectory before the descending impact.
static void GuardianPair(FCompactPose& Pose,const Plan& In)
{
    const float P=In.samplePhase;
    const double Free=1.-In.recoil;
    const double Settle=Free*rift::sstep(.52f,.704f,P)*rift::sstep(.948f,.724f,P);
    if(In.action==Crush)
    {
        const double High=Free*rift::sstep(.116f,.246f,P)*rift::sstep(.434f,.331f,P);
        const double Drop=Free*rift::sstep(.36f,.457f,P)*rift::sstep(.747f,.519f,P);
        const double Twist=13.*High-7.*Drop-4.*Settle;
        const double Arch=8.*High-5.*Drop+4.*Settle;
        AddRotation(Pose,"spine_02",{Arch,-6.*High+4.*Drop,Twist});
        AddRotation(Pose,"neck_01",{-Arch*.75,4.*High-2.*Drop,-Twist});
        // Keep the hammer wide and the leading cuff clear of the face.
        // Drive through the floor in front of the knees, then separate
        // the elbows as the upper body recoils.
        GuideArm(Pose,true,{30.,28.,21.},.76*High);
        GuideArm(Pose,false,{-15.,7.,56.},.67*High);
        GuideArm(Pose,true,{8.+15.*Settle,41.,-36.-6.*Settle},.73*Drop);
        GuideArm(Pose,false,{-5.-7.*Settle,45.,-39.-7.*Settle},.79*Drop);
        AddRotation(Pose,"hand_l",{11.*High-8.*Settle,5.*High,-6.*Settle});
        AddRotation(Pose,"hand_r",{-7.*High+9.*Settle,0,9.*High});
        return;
    }
    // A fan of spears. Lead with the left claw. The right wrist follows
    // late, then both cut down on the same casting cue as the game.
    const double Left=Free*rift::sstep(.105f,.234f,P)*rift::sstep(.49f,.327f,P);
    const double Right=Free*rift::sstep(.164f,.309f,P)*rift::sstep(.541f,.371f,P);
    const double Spread=Left+Right;
    const double CastDown=Free*rift::sstep(.39f,.471f,P)*rift::sstep(.78f,.563f,P);
    const double Turn=15.*Left-6.*Right-12.*CastDown-3.*Settle;
    const double Bend=5.*Spread-11.*CastDown+4.*Settle;
    AddRotation(Pose,"spine_03",{Bend,-8.*Left+5.*CastDown,Turn});
    AddRotation(Pose,"neck_01",{-Bend*.76,5.*Left-3.*CastDown,-Turn});
    GuideArm(Pose,true,{42.,8.,38.},.86*Left);
    GuideArm(Pose,false,{-52.,7.,-17.},.86*Right);
    GuideArm(Pose,true,{49.,24.,-16.-16.*Settle},.81*CastDown);
    GuideArm(Pose,false,{-34.,42.,-20.-9.*Settle},.83*CastDown);
    AddRotation(Pose,"hand_l",{14.*Left-16.*Settle,-10.*Left,12.*Settle});
    AddRotation(Pose,"hand_r",{10.*Right-11.*Settle,12.*Right,-12.*Settle});
}

static void Gesture(FCompactPose& Pose,const Plan& In)
{
    if (In.air) Sail(Pose,In);
    else if (In.action==Land) TouchDown(Pose,In);
    else if (In.action>=DashFwd && In.action<=DashRight)
    {
        const double Unfurl=rift::sstep(.18f,.39f,In.phase)*rift::sstep(.84f,.57f,In.phase);
        const bool bLeft=In.action==DashLeft || In.action==DashFwd;
        const double Sign=bLeft ? 1. : -1.;
        GuideArm(Pose,!bLeft,{-Sign*28.,-33.,-19.},Unfurl*.76);
        GuideArm(Pose,bLeft,{Sign*6.,32.,-9.},Unfurl*.48);
    }
    else if (In.action==None || In.action==TurnLeft || In.action==TurnRight)
    {
        // The existing pelvis retains yaw inertia. Lead the pivot with the
        // eyes and let the outside arm carry its old line for another beat.
        const double Turn=FMath::Clamp(double(In.twist)/34.+.75*(In.slide-In.trailRight),-1.,1.);
        const double Check=In.brake;
        AddRotation(Pose,"spine_04",{2.8*Check,4.*Turn,-4.*Turn});
        AddRotation(Pose,"neck_01",{-2.*Check,-2.*Turn,-3.*Turn});
        AddRotation(Pose,"upperarm_r",{3.*Check+6.*Turn,-3.*Turn,0});
        AddRotation(Pose,"upperarm_l",{3.*Check-6.*Turn,-3.*Turn,0});
    }
    if ((In.action>=Strike1 && In.action<=Heavy) || In.action==Clip::Cast ||
        In.action==Slash || In.action==Thrust || In.action==Horizon)
        StrikeArc(Pose,In);
    else if(In.action==Crush || In.action==Spears)
        GuardianPair(Pose,In);
    FollowBlow(Pose,In);
}
