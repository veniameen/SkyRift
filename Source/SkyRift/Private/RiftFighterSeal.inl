// Included in RiftMotion. Resolve the seal after dead blending and grounding,
// so the two hands share a moving contact point even on the hover layer.
static void ApplySeal(FCompactPose& Pose, const Plan& In)
{
    const bool bCast=In.action==Clip::Cast;
    const bool bFinish=In.action==Finisher;
    if (!bCast && !bFinish && In.action!=Seal) return;

    // This constraint runs after dead blending. Respect the cast lead here
    // as well, or the pads will start moving before the shoulders.
    const float Age=bFinish ? In.phase*5.88f : 0.f;
    const float Time=bCast ? In.phase*1.52f : In.sealTime;
    const float Lift=rift::sstep(.08f,.66f,Time);
    const float Close=bCast ? rift::sstep(.31f,.48f,In.phase) : rift::sstep(.325f,rift::presentation::Contact,Age);
    // Break the contact before the clip's fast raise. The right hand leads
    // up and the left sweeps down. Let the wrists roll into the clip later,
    // so the reach and the blend don't both accelerate at the same instant.
    const float OpenAt=rift::presentation::Wide;
    const float Sweep=bCast ? 0.f : rift::sstep(OpenAt,OpenAt+.23f,Age);
    const float Release=bCast ? rift::sstep(.58f,.78f,In.phase) :
        rift::sstep(OpenAt+.065f,FMath::Min(.96f,OpenAt+.39f),Age);
    const float Weight=In.actionMix*rift::sstep(.10f,.31f,Time)*(1.f-Release);
    if (Weight<.0001f) return;

    const FBone Chest=Find(Pose,"spine_05");
    const FBone Hands[]={Find(Pose,"hand_l"),Find(Pose,"hand_r")};
    const FBone Pads[]={Find(Pose,"middle_03_l"),Find(Pose,"middle_03_r")};
    if (!Chest.IsValid() || !Hands[0].IsValid() || !Hands[1].IsValid()) return;

    // MCP, PIP, DIP flexion and lateral spread (degrees). Roll the outer
    // fingers under in sequence, oppose each thumb behind the index,
    // then press the middle pads under the open index arch.
    struct FDigit { double Base, Mid, End, Fan, Delay; };
    static constexpr FDigit Digits[]={
        {4,30,27,-10,.090}, {3,13,7,0,.000}, {24,29,14,4,.024},
        {44,66,34,9,.070}, {56,77,43,14,.045}
    };
    const auto& NamesBySide=DigitNames();
    const double Rad=UE_PI/180.;
    // Let the sword hand lead by a finger joint. The hands counter-roll as
    // the outer fingers lace inward, then settle into a single tilted arch.
    // Apply the cant to both pad offsets so it cannot prise the seal open.
    const double Unwind=1.-Close;
    const double Gather=10.6*(1.-Lift)+4.9*Unwind;
    const double Part=8.*(bCast ? rift::sstep(.0f,.65f,Release) : Sweep);
    // The palms close on a shallow diagonal. Keep moving through the
    // contact to avoid a held still image between the close and the launch.
    const double PressBeat=bCast ? rift::sstep(.48f,.58f,In.phase) :
        rift::sstep(rift::presentation::Contact,OpenAt,Age);
    const FQuat Cant(FVector::RightVector,(-13.+7.*Lift+10.*Close+3.*PressBeat)*Rad);
    const FVector Centre=Component(Pose,Chest).GetLocation()+
        FVector(2.8*Unwind-1.6*Close,29.+4.*Close-1.5*PressBeat,
                1.+11.*Lift+5.5*Close+1.6*PressBeat+3.*Release);
    for (int32 S=0; S<2; ++S)
    {
        const double Sign=S ? -1. : 1.;
        for (int32 D=0; D<5; ++D)
        {
            const FDigit& Digit=Digits[D];
            const double Press=D==2 ? -Unwind : 0.;
            const double Oppose=D==0 ? -12.*Unwind+Sign*6. : 0.;
            const double Fold=D>=3 ? -(D==3 ? 23. : 14.)*Unwind+Sign*3. : 0.;
            const double Curl[]={Digit.Base+11.*Press+Oppose+Fold,Digit.Mid+12.*Press+Fold,
                                 Digit.End+6.*Press+.6*Fold};
            for (int32 J=0; J<3; ++J)
            {
                const FBone Bone=Find(Pose,NamesBySide[15*S+3*D+J]);
                if (!Bone.IsValid()) continue;
                const float Delay=float(Digit.Delay+.018*J);
                const double W=In.actionMix*rift::sstep(.11f+Delay,.46f+Delay,Time)*(1.-Release);
                // The metacarpals already carry the fan and roll of the
                // palm. Only the thumb needs its saddle's full bind rotation.
                const FQuat Saddle=D==0 && J==0 ? Pose.GetRefPose(Bone).GetRotation() : FQuat::Identity;
                const FQuat Target=Saddle*FQuat(FVector::RightVector,J==0 ? Digit.Fan*Rad : 0.)
                    *FQuat(FVector::UpVector,-Curl[J]*Rad);
                Pose[Bone].SetRotation(FQuat::Slerp(Pose[Bone].GetRotation(),Target,W).GetNormalized());
            }
        }

        const FBone Hand=Hands[S], Forearm=Pose.GetParentBoneIndex(Hand);
        const FBone Arm=Pose.GetParentBoneIndex(Forearm);
        const FTransform Wrist=Component(Pose,Hand);
        // Both local X axes point to the hero's right. Joint translations
        // change sign on the right, and so do the dorsal / radial axes.
        const FQuat Orientation=Cant*FQuat(FVector::RightVector,-48.*Sweep*Rad)
            *FQuat(FVector::UpVector,Sign*(141.+10.*Lift-3.*PressBeat)*Rad)
            *FQuat(FVector::RightVector,-Sign*(39.+13.*Unwind+3.*PressBeat)*Rad)
            *FQuat(FVector::ForwardVector,((S ? 0. : 180.)+9.-(28.+Sign*6.)*Unwind)*Rad);
        // Closest vertex on the inner pad of Hero's distal phalanx, in
        // bone-local cm. The two middle pads drive both wrists and the FX.
        FVector Offset(-15.4*Sign,-.62,6.97);
        if (Pads[S].IsValid())
        {
            const FVector Pad=Component(Pose,Pads[S]).TransformPosition(FVector(2.261,.446,.449)*Sign);
            Offset=Orientation.RotateVector(Wrist.InverseTransformPosition(Pad));
        }
        const FVector Goal=Centre+Cant.RotateVector(FVector(Sign*Gather,-Sign*1.7*Unwind,-Sign*1.2*Unwind))+
            FVector(Sign*Part,0.,(S ? 22. : -20.)*Sweep)-Offset;
        const FVector Pole=(Component(Pose,Arm).GetLocation()+Goal)*.5+
            FVector(Sign*(28.+5.*Lift),-5.,-16.+9.*Close-Sign*(3.4+4.2*Unwind));
        Reach(Pose,Hand,FMath::Lerp(Wrist.GetLocation(),Goal,Weight),
            (Pole-Component(Pose,Forearm).GetLocation())*Weight);
        SetWrist(Pose,Hand,FQuat::Slerp(Wrist.GetRotation(),Orientation,Weight),Weight);

        // Bring the index pads together last. Solve sideways in the
        // moving plane of the seal, preserving the natural reach of each
        // finger, its bend and the middle pad contact already solved above.
        const FBone Base=Find(Pose,NamesBySide[15*S+3]);
        const FBone Tip=Find(Pose,NamesBySide[15*S+5]);
        if (Base.IsValid() && Tip.IsValid() && Close>.45f)
        {
            const FVector Pivot=Component(Pose,Base).GetLocation();
            const FVector Pad=Component(Pose,Tip).TransformPosition(FVector(2.444,-.199,.440)*Sign);
            const FVector Normal=Cant.GetAxisX();
            const FVector Armature=Pad-Pivot;
            const double Gap=FVector::DotProduct(Normal,Pad-Centre);
            const double Desired=Sign*(.47-.32*PressBeat);
            const FVector Adjusted=Armature+Normal*FMath::Clamp(Desired-Gap,-2.4,2.4);
            const FQuat Bend=FQuat::FindBetweenNormals(Armature.GetSafeNormal(),Adjusted.GetSafeNormal());
            const FQuat Parent=Component(Pose,Pose.GetParentBoneIndex(Base)).GetRotation();
            const double Blend=Weight*rift::sstep(.45f,1.f,Close)*(1.-Sweep);
            const FQuat Local=Parent.Inverse()*FQuat::Slerp(FQuat::Identity,Bend,Blend)*Parent;
            Pose[Base].SetRotation((Local*Pose[Base].GetRotation()).GetNormalized());
        }
    }
}
