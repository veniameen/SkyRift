// Inside RiftFiligree::GuardArmor, after Forge. Boss only.
// The imported trouser legs end at z=93.79. Their upper edges sit 16.48 cm
// below the hip pivots. A closed seat and separate bias-cut legs bridge that
// gap, leaving the four independently animated long panels free to pass.
static void FitGuardLegs(USkeletalMeshComponent* Skin)
{
    const FReferenceSkeleton& Rig=Skin->GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto& Raw=Rig.GetRawRefBonePose();
    Skin->SetRefPoseOverride(Raw);
    const auto& Ref=Skin->GetRefPoseOverride();
    if(!Ref.IsValid()||Ref->RefBasesInvMatrix.Num()!=Raw.Num())return;
    for(int32 I=0;I<Raw.Num();++I)
    {
        const FString Key=Rig.GetBoneName(I).ToString();
        const bool Hip=Key==TEXT("pelvis");
        const bool Waist=Key.StartsWith(TEXT("spine_01"));
        const bool Leg=Key.Contains(TEXT("thigh"))||Key.Contains(TEXT("calf"))||
            Key.Contains(TEXT("knee"))||Key.Contains(TEXT("foot"))||Key.Contains(TEXT("ball_"));
        if(!Hip&&!Waist&&!Leg)continue;
        auto& Bone=Ref->RefBasesInvMatrix[I];
        const auto Root=Bone.Inverse().GetOrigin();
        const float K=Leg?.53f:Hip?.66f:.865f;
        const float Pivot=FMath::Clamp(Root.X,-13.1f,13.1f);
        FMatrix44f Trim=FMatrix44f::Identity;
        Trim.M[0][0]=K;
        Trim.M[1][1]=K;
        Trim.M[3][0]=Leg?(1.f-K)*Pivot:0.f;
        Trim.M[3][1]=Leg?(1.f-K)*FMath::Clamp(Root.Y,-2.1f,2.4f):-.26f;
        Bone=Trim*Bone;
    }
}

namespace Hem
{
static C Damask(bool Hot,double T,double A)
{
    const double Thread=FMath::Square(FMath::Sin(17.*A+7.*T+1.4*FMath::Cos(6.*A-3.*T)));
    const double Warp=.5+.5*FMath::Sin(65.*T+4.*FMath::Cos(13.*A));
    const C Yarn=Hot?C(.052f,.009f,.023f):C(.047f,.025f,.061f);
    const double Bud=FMath::Square(.5+.5*FMath::Cos(12.*A+25.*T+1.3*Thread));
    const C Silk=Hot?C(.123f,.009f,.019f):C(.089f,.039f,.046f);
    return Yarn*float(.62+.37*Thread*Thread+.12*Warp)+Silk*float(.45*Bud*Thread);
}

static void Seat(Forge& F)
{
    // Bridge the underside of the belt to the tops of both legs. The
    // underside turns up inside the crotch, never descends to knee level.
    auto Saddle=[](double A,double T)
    {
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Gather=(.31*FMath::Sin(14.*A+2.6*T)+.18*FMath::Cos(18.*T-5.*A))*T;
        // Keep the full seat width past the imported trouser opening
        // (z=93.79). At T=.80 even the highest point is below that rim.
        const double Turn=FMath::Clamp((T-.80)/.20,0.,1.);
        const double Radius=(1.-.998*Turn*Turn);
        return V((18.31+2.24*T+Gather)*X*Radius,
                 1.64+(15.28-.95*T+Gather)*Y*Radius,
                 124.3-40.9*T+3.*Turn*Turn-1.6*Y*(1.-Turn));
    };
    F.Surface(27,72,-1,[&](double T,double U){
        const double A=UE_DOUBLE_TWO_PI*U;
        F.Cast.Add(Saddle(A,T),F.Face,Damask(F.Hot,T,A),P(.044,.562),P(.042,1.));
    });
    // Folded silk beneath the girdle. The back is higher than the front
    // to clear the existing trailing panel roots.
    F.Surface(14,86,-1,[&](double T,double U){
        const double A=UE_DOUBLE_TWO_PI*U;
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Roll=.5+.36*FMath::Sin(3.*A+12.*T)+.14*FMath::Cos(7.*A-15.*T);
        const double Drop=123.6-10.1*T-4.*Y*Y*Y+1.86*T*FMath::Cos(3.*A);
        const double Skirt=rift::sstep(.22f,.944f,float(T));
        // Keep the roll behind the sewn front leaves at their roots.
        const double Tuck=FMath::Max(.0,Y)*Skirt;
        const V Pt((21.21+.53*Roll+1.66*Skirt)*X,(18.74+.67*Roll+2.76*Skirt-3.68*Tuck)*Y,Drop);
        const bool Seam=T>.941;
        F.Cast.Add(Pt,F.Face,Seam?(F.Hot?F.Smoke:F.Rose):F.Steel*float(.33+.44*Roll),
                   P(Seam?.79:.13,Seam?.27:.49),P(Seam?.115:.04,1.));
    });
}

// Axis follows the exported reference, from thigh_l=(8.98,2.11,110.27)
// to calf_l=(11.43,1.03,57.99). The cloth tucks under the original
// trouser mesh in the lower third. There is no rigid hip-to-knee plate.
static void Leg(Forge& F,int Side)
{
    auto Silk=[Side](double A,double T,double Offset)
    {
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Full=FMath::Sin(T*UE_DOUBLE_PI);
        const double Root=FMath::Clamp((.30-T)/.3,0.,1.);
        const double Fold=Full*(.34*FMath::Sin(9.*A+3.3*T)+.19*FMath::Cos(7.*A-17.*T)
                              +.23*FMath::Sin(25.*T-3.1*X+Y));
        const double R=Fold+Offset;
        // The inner wall of the original front panel at z=100 cm is
        // y=17.6 at x=9, but only 13.8 at x=16. Turn the outer thigh
        // back towards the side seam. Include the raised tasset in this fit.
        const double Width=7.98+1.21*Full+R;
        const double Centre=9.09+1.76*T;
        const double Pinch=FMath::Max(0.,-X)*FMath::Max(.0,Width-Centre+.06);
        const double Front=9.14+2.35*Full+R+1.28*Root;
        const double Bias=FMath::Max(.0,X)*FMath::Max(.0,Y);
        return V(Side*(Centre+X*Width+Pinch),1.41+.62*Full+Front*Y-2.37*Bias,
                 114.3-42.4*T+.74*Full*FMath::Sin(2.*A+T));
    };
    F.Surface(39,60,-Side,[&](double T,double U){
        const double A=UE_DOUBLE_TWO_PI*U;
        F.Cast.Add(Silk(A,T,.0),F.Face,Damask(F.Hot,T,A),P(.052,.51),P(.061,1.));
    });
    // The tasset is cut on the bias. Its long corner sits outside the knee
    // axis. The high inner cut will not sweep through the opposite leg.
    auto Flap=[&](double U,double T,double Offset){
        // Cut the braided corner back at the hip. The polished cord
        // otherwise pokes through the front silk as the thigh rises.
        const double Root=1.-rift::sstep(.08f,.75f,float(T));
        const double A=-.57+2.91*U+.15*T*FMath::Sin(U*UE_DOUBLE_PI)+.22*Root*(1.-U);
        const double End=.644+.205*FMath::Sin(U*UE_DOUBLE_PI)+.078*FMath::Sin(8.*U);
        const double Rib=.27*FMath::Sin(21.*U-2.7*T)+.16*FMath::Cos(15.*U+3.*T);
        const double Tuck=Root*FMath::Max(.0,FMath::Cos(A));
        return Silk(A,.084+(End-.084)*T,.69+.47*T+Rib*(1.-.44*Tuck)+Offset-.33*Tuck);
    };
    for(int Inside:{0,1})
        F.Surface(30,46,Inside?Side:-Side,[&](double T,double U){
            const bool Braid=T>.953||U<.031||U>.965;
            const bool Velvet=T>.817||U<.09||U>.896;
            const C Cloth=Inside?F.Pitch:Velvet?C(.125f,.011f,.027f):Damask(F.Hot,T,3.*U);
            F.Cast.Add(Flap(U,T,Inside?-.27:0.),F.Face,
                       Braid?(F.Hot?F.Smoke:F.Rose)*.57f:Cloth,
                       P(Braid?.76:.095,Braid?.24:.48),P(Braid?.133:.058,1.));
        });
    F.Surface(3,46,Side,[&](double T,double U){
        F.Cast.Add(Flap(U,1.,-.27*T),F.Face,F.Steel,P(.62,.32),P(.09,1.));
    });
    const V Out=V(.51*Side,.86,.0).GetSafeNormal();
    auto Cord=[&](P A,P B,P D,P E,double Width,bool HotLine=false){
        F.Chase([&](double T){
            const P Q=Curve(A,B,D,E,T);
            return Flap(Q.X,Q.Y,.041+.113*rift::sstep(.12f,.62f,float(Q.Y)));
        },Width,.132,F.Hot?F.Ice:F.Rose,HotLine&&F.Hot?.35:.0,27,Out);
    };
    Cord({.052,.065},{.03,.47},{.095,.69},{.05,.956},.221);
    Cord({.063,.923},{.236,.836},{.67,.931},{.741,.87},.128);
    Cord({.13,.221},{.158,.477},{.405,.524},{.44,.817},.33,true);
    Cord({.437,.809},{.513,.48},{.055,.509},{.165,.343},.161);
    Cord({.249,.217},{.398,.4},{.251,.481},{.454,.627},.163);
    Cord({.458,.84},{.534,.616},{.607,.616},{.647,.349},.217,true);
    Cord({.233,.583},{.026,.513},{.21,.823},{.368,.822},.198);
    Cord({.084,.173},{.151,.411},{.421,.163},{.587,.536},.25);
    for(int I=0;I<5;++I)
    {
        const double U=.136+.149*I;
        Cord({U,.908},{U+.027,.823},{U+.069,.912},{U+.131,.837},.12,I%2==0);
    }
    Cord({.725,.91},{.887,.64},{.674,.41},{.838,.209},.253,true);
    Cord({.678,.81},{.849,.65},{.587,.52},{.792,.286},.129);
}

// A small scalloped poleyn is seated on the calf, over the gathering at
// the top of the leather boot. The popliteal crease stays open for flexion.
static void Knee(Forge& F,int Side)
{
    auto Cap=[Side](double T,double U,double Offset)
    {
        const double A=(U-.5)*2.97;
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Arch=FMath::Sin(T*UE_DOUBLE_PI);
        const double Z=60.16+4.38*Y-1.6*X*X-T*(12.42+4.31*Y);
        const double Ridge=Y*Arch*(.55+1.12*FMath::Pow(Y,16.));
        const double W=8.67-.63*T+Arch*.58+Offset;
        const double D=11.21-1.39*T+Ridge+Offset;
        return V(Side*(10.78+1.42*T+W*X),1.46-3.27*T+D*Y,Z);
    };
    for(int Inside:{0,1})
        F.Surface(19,38,Inside?Side:-Side,[&](double T,double U){
            const bool Rim=T<.07||T>.949||U<.035||U>.965;
            const double Bone=.42+.31*FMath::Cos(12.*U-5.*T);
            const C Shell=Inside?F.Pitch:F.Steel*float(.41+.55*Bone);
            F.Cast.Add(Cap(T,U,Inside?-.41:0.),F.Face,
                       Rim?(F.Hot?F.Ash:F.Rose)*.76f:Shell,
                       P(.887,Rim?.191:.281),P(Rim?.101:.021,1.));
        });
    for(int Rim:{0,1})
        F.Surface(3,38,Rim?Side:-Side,[&](double T,double U){
            F.Cast.Add(Cap(Rim,U,-.41*T),F.Face,F.Steel,P(.84,.24),P(.044,1.));
        });
    for(int Wing:{-1,1})
    {
        const V Out=V(.51*Side*Wing,.86,0.);
        for(int Tier=0;Tier<2;++Tier)
            F.Chase([&](double T){
                const double U=.5+Wing*(.028+.426*T);
                const double H=.29+Tier*.275+.165*FMath::Sin(4.14*T);
                return Cap(H,U,.118);
            },Tier?.38:.54,.214,F.Hot?F.Ice:F.Rose,F.Hot&&!Tier?.285:0.,18,Out);
    }
    F.Quill({Cap(.873,.5,.21),Cap(.64,.5,.55),Cap(.29,.5,1.14),
             Cap(.06,.5,.21)},1.54,.95,.0,F.Hot?F.Ash:F.Rose,F.Hot?.38:.0,16);
    F.Chase([&](double T){return Cap(.055+.898*T,.5,.422);},
            .742,.235,F.Hot?F.Ice:F.Rose,F.Hot?.49:.061,19);
}
}

template<class TWear>
static void GuardHem(TWear& Wear)
{
    Wear("pelvis",[](Forge& F){Hem::Seat(F);});
    for(int Side:{-1,1})
    {
        Wear(Side>0?"thigh_l":"thigh_r",[Side](Forge& F){Hem::Leg(F,Side);});
        Wear(Side>0?"calf_l":"calf_r",[Side](Forge& F){Hem::Knee(F,Side);});
    }
}
