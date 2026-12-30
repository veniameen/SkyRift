// Additional fitting stance, only on an explicit offscreen measurement card.
// Compare the exposed elbow crease and the cuff clearance on the real rig.
// Nothing in this pose selection reads camera angles or changes the costume.
static void FitBracers(FCompactPose& Pose)
{
    const FBone Anchor=Find(Pose,"spine_05");
    if(!Anchor.IsValid())return;
    const FVector Centre=Component(Pose,Anchor).GetLocation();
    const auto& FingerBoneNames=DigitNames();
    constexpr double Radians=UE_DOUBLE_PI/180.;
    for(int S=0;S<2;S++)
    {
        const bool Upper=S==0;
        const FBone Hand=Find(Pose,Upper?"hand_l":"hand_r");
        if(!Hand.IsValid())continue;
        const FBone Forearm=Pose.GetParentBoneIndex(Hand);
        if(!Forearm.IsValid())continue;
        const FBone Arm=Pose.GetParentBoneIndex(Forearm);
        if(!Arm.IsValid())continue;
        // Draw the forearms closer to the torso and lift the elbow poles.
        // Solve at the native humerus and forearm lengths on both sides.
        const FVector Wrist=Centre+(Upper?FVector(6.98,27.75,15.74):FVector(-7.96,24.31,-10.78));
        const FVector Pole=Centre+(Upper?FVector(56.,13.,5.3):FVector(-63.,10.,-6.3));
        Reach(Pose,Hand,Wrist,Pole-Component(Pose,Forearm).GetLocation());
        // Lower the upper wrist below the chin. Extend the knuckles to
        // hold the fingertip arc, leaving the thumb clear of the little finger.
        // The opposite palm cups upward, with the thumb leading the fingers.
        const FVector X=Upper?FVector(-1.,-.01,.218):FVector(-1.,-.028,-.182);
        const FVector Y=Upper?FVector(0.,.139,.990):FVector(0.,-.484,.875);
        SetWrist(Pose,Hand,FRotationMatrix::MakeFromXY(X,Y).ToQuat(),1.);
        // MCP, PIP and DIP in degrees, from thumb through little finger.
        // Release the base joints on top so the tips hang instead of
        // tucking under the palm. Stagger the returning fingers below.
        static constexpr double Curl[2][5][3]={
            {{43,34,27},{-13,72,31},{-8,71,37},{-16,73,45},{-16,72,41}},
            {{12,17,14},{-14,51,21},{-12,49,25},{-3,53,28},{2,46,29}}};
        static constexpr double Fan[2][5]={{-9.,-5.,0.,1.,4.},{1.,-4.,0.,1.,3.}};
        for(int D=0;D<5;++D)for(int Joint=0;Joint<3;++Joint)
        {
            const FBone Finger=Find(Pose,FingerBoneNames[15*S+3*D+Joint]);
            if(!Finger.IsValid())continue;
            const FQuat Saddle=D==0&&Joint==0?Pose.GetRefPose(Finger).GetRotation():FQuat::Identity;
            Pose[Finger].SetRotation((Saddle*FQuat(FVector::RightVector,Joint==0?Fan[S][D]*Radians:0.)
                *FQuat(FVector::UpVector,-Curl[S][D][Joint]*Radians)).GetNormalized());
        }
    }
}
