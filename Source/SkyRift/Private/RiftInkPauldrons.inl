// Hero's lacquered beast armour. All points are in the same centimetre bind
// space as the reference pose, before the socket inverse is applied.
namespace InkCarving
{
using Rail=Armour::Arch;
static const C Jet(.021f,.017f,.029f), Gun(.102f,.094f,.115f), Umber(.122f,.092f,.084f);
static const C Bronze(.315f,.225f,.162f), Gilt(.665f,.548f,.399f), Pearl(.945f,.821f,.704f);
static const C Beryl(.029f,.82f,.141f), Mint(.44f,1.f,.21f);
static const C Platinum(.671f,.677f,.711f), Slate(.202f,.204f,.243f);

static int Hammered(Sheet& M,V Pos,V Normal,C Ground,C Foil,double Profile,double Glow)
{
    // Alternating matte kerfs, buffed silver peaks and warm bare bronze.
    // The waves are evaluated in bind space only, so the marks travel with the armour.
    const double Grain=FMath::Sin(2.94*Pos.X-1.92*Pos.Z+.17*Pos.Y);
    const double Edge=.5+.5*FMath::Sin(Pos.Z*1.04+Pos.X*.61+Pos.Y*.94+.57*Grain);
    const double Tool=.5+.5*FMath::Cos(11.9*Pos.Z+3.06*Pos.X-5.8*Pos.Y+Grain*2.7);
    const double Spark=Edge*Edge*Edge*Edge*Edge*Edge;
    const float S=float(Profile*(.46+.33*Edge+.21*Spark));
    const float Tint=float((Spark*.67+Tool*Tool*.28)*Profile*Profile);
    const C Tone=Ground*(1.f-S)+Foil*S;
    const C Bleach=Tone*(1.f-Tint)+C(.952f,.867f,.77f)*Tint;
    const V Engraved=(Normal+V(.039*Grain,.03*(Tool-.5),.05*(Grain+Tool-.5))*Profile).GetSafeNormal();
    return M.Add(Pos,Engraved,Bleach,P(.67+.215*Profile,.305-.129*Profile-.042*Grain),
                 P(.009+Glow*(.36+.94*Spark)*Profile+.29*Tint,1.));
}

// Closed rolled section with two raised lips. A transported section keeps
// the engraving continuous around the tight return of each cloud scroll.
template<class Path>
static void Chase(Sheet& M,Path Point,V Front,double W,double H,C Ground,C Foil,
                  int Count=16,double Taper=1.,double Glow=.12)
{
    constexpr double X[]={-1.,-.91,-.76,-.55,-.19,0.,.19,.55,.76,.91,1.,.73,0.,-.73,-1.};
    constexpr double Y[]={0.,.47,.72,.44,.88,1.,.88,.44,.72,.47,0.,-.64,-.83,-.64,0.};
    constexpr float Polish[]={.06f,.65f,.98f,.025f,.26f,.76f,.27f,.036f,.99f,.64f,.06f,.04f,.05f,.04f,.06f};
    for(int I=0;I<=Count;++I)
    {
        const double T=double(I)/Count;
        const V Dir=(Point(FMath::Min(1.,T+.001))-Point(FMath::Max(0.,T-.001))).GetSafeNormal();
        const V Side=V::CrossProduct(Front,Dir).GetSafeNormal();
        Front=V::CrossProduct(Dir,Side).GetSafeNormal();
        const double Q=1.-Taper*(1.-(.014+.985*FMath::Pow(FMath::Max(0.,FMath::Sin(T*UE_DOUBLE_PI)),.73)));
        const V Center=Point(T);
        for(int J=0;J<15;++J)
        {
            const int A=(J+13)%14,B=(J+1)%14;
            const V Normal=(Side*((Y[A]-Y[B])*H)+Front*((X[B]-X[A])*W)).GetSafeNormal();
            const int K=Hammered(M,Center+(Side*(X[J]*W)+Front*(Y[J]*H))*Q,Normal,Ground,Foil,Polish[J],Glow);
            if(I && J) M.Join(K,15);
        }
    }
}

// A hairline of polished metal set into a dark, shallow channel. Give
// the two edges opposite normals so the highlight sweeps across the cut
// as the player turns. The grooves are cast into the metal in bind space.
template<class Path>
static void Wire(Sheet& M,Path Point,V Front,double W,C Foil,int Count=16,
                 double Glow=.115,double Taper=1.)
{
    constexpr double X[]={-1.,-.66,-.41,.03,.24,.47,1.};
    constexpr double Z[]={-.26,.18,.19,.61,.52,.06,-.25};
    constexpr double Slope[]={-.77,-.32,-.56,-.39,.74,.87,.49};
    constexpr float Vein[]={0.f,.13f,.043f,.89f,1.f,.08f,.013f};
    for(int I=0;I<=Count;++I)
    {
        const double T=double(I)/Count;
        const V Dir=(Point(FMath::Min(1.,T+.001))-Point(FMath::Max(.0,T-.001))).GetSafeNormal();
        const V Side=V::CrossProduct(Front,Dir).GetSafeNormal();
        Front=V::CrossProduct(Dir,Side).GetSafeNormal();
        const double R=W*(1.-Taper*(.975-.975*FMath::Pow(FMath::Max(.0,FMath::Sin(UE_DOUBLE_PI*T)),.62)));
        const V Base=Point(T);
        const double Glint=.5+.5*FMath::Sin(Base.X*1.52-Base.Y+.93*Base.Z);
        for(int J=0;J<7;++J)
        {
            const V Position=Base+(Side*X[J]+Front*Z[J])*R;
            const V N=(Front+Side*(Slope[J]+.14*Glint)).GetSafeNormal();
            const float Leaf=Vein[J];
            const C Tone=Jet*(1.f-Leaf)+Foil*Leaf;
            const int K=M.Add(Position,N,Tone,P(.78+.14*Leaf,.267-.112*Leaf),
                              P(.006+Leaf*Glow*(.44+Glint*Glint),1.));
            if(I && J) M.Join(K,7);
        }
    }
}

// One continuous bowl, with an undercut just below the scalloped lower lip.
// The same lathe also closes the wrist edge of the arm guard.
template<class Surface>
static void Shell(Sheet& M,Surface At,V Origin,int Rings)
{
    constexpr int Steps=48;
    for(int I=0;I<=Rings;++I)
    {
        const double T=double(I)/Rings;
        for(int J=0;J<=Steps;++J)
        {
            const double A=UE_DOUBLE_TWO_PI*J/Steps;
            const V Pos=At(A,T);
            V N=V::CrossProduct(At(A+.003,T)-At(A-.003,T),
                   At(A,FMath::Min(1.,T+.003))-At(A,FMath::Max(0.,T-.003))).GetSafeNormal();
            const bool Flip=V::DotProduct(N,Pos-Origin)<0.;
            if(Flip) N=-N;
            const double F=.09+.46*FMath::Pow(.5+.5*FMath::Cos(8.*A+1.6*T),4.);
            const int K=Hammered(M,Pos,N,Jet,Slate,F,.035);
            if(I && J)
            {
                if(Flip) M.Join(K,Steps+1);
                else M.Faces.Append({K-Steps-2,K,K-Steps-1,K-Steps-2,K-1,K});
            }
        }
    }
}

// Twisted cast tongues, with a hollow flute either side of the central land.
// The front and the back have different bevel cuts. The paired cusps remain
// visible as thin lines when the shoulder is seen from a grazing angle.
static void Flame(Sheet& M,Rail Line,V Face,double W,double H,double Twist,C Base,C Lip,int Steps)
{
    constexpr double X[]={-1.,-.93,-.87,-.71,-.54,-.48,-.38,-.13,0.,.11,.36,.57,.71,.83,.94,1.,.72,.23,-.16,-.65,-1.};
    constexpr double Y[]={0.,.26,.34,.23,.55,.68,.49,.93,1.,.77,.44,.51,.33,.31,.25,0.,-.43,-.86,-.77,-.42,0.};
    constexpr double Foil[]={.36,.98,.44,.09,.38,.77,.07,.45,.69,.36,.05,.79,.24,.63,.94,.18,.07,.74,.19,.52,.36};
    for(int I=0;I<=Steps;++I)
    {
        const double T=double(I)/Steps;
        const V Tangent=(Line(FMath::Min(1.,T+.001))-Line(FMath::Max(0.,T-.001))).GetSafeNormal();
        const V Cross=V::CrossProduct(Face,Tangent).GetSafeNormal();
        Face=V::CrossProduct(Tangent,Cross).GetSafeNormal();
        const double Phase=Twist*T*(.73+.27*T);
        const V Side=Cross*FMath::Cos(Phase)+Face*FMath::Sin(Phase);
        const V Top=Face*FMath::Cos(Phase)-Cross*FMath::Sin(Phase);
        const double Q=.004+FMath::Pow(1.-T,.84)*(.77+.3*FMath::Sin(7.5*T)+.04*FMath::Sin(21.*T));
        const V O=Line(T);
        for(int J=0;J<21;++J)
        {
            const int A=(J+19)%20,B=(J+1)%20;
            const double Roll=.105*FMath::Sin(2.1*J+T*13.)+.08*FMath::Sin(T*22.);
            const double DX=(X[B]-X[A])*W,DY=(Y[A]-Y[B])*H;
            const V N=(Side*(DY+Roll*DX)+Top*(DX-Roll*DY)+Tangent*(.035+.088*T)).GetSafeNormal();
            const V P0=O+(Side*(W*X[J])+Top*(H*Y[J]))*Q;
            const int K=Hammered(M,P0,N,Base,Lip,Foil[J],.13);
            if(I && J) M.Join(K,21);
        }
    }
}

// Both faces of a swept fin can turn into the light. The cross section
// runs from a narrow rolled edge through a hollow to the second cutting
// edge. A thin exposed alloy sits inside the darker oxidised bronze.
template<class Path,class Width>
static void Lacquer(Sheet& M,Path Line,Width Taper,V Face,double W,double H,double Twist,C Alloy,int Steps,double Span=.001,bool Spear=false,bool Chased=false)
{
    struct FSection { double X,Y,Polish; };
    constexpr FSection Section[]={
        {-1.,0.,.45},{-.997,.053,.91},{-.99,.122,1.},{-.977,.19,.92},{-.961,.221,.75},{-.939,.224,.08},
        {-.919,.209,.015},{-.875,.213,.015},{-.803,.285,.13},{-.766,.323,.36},{-.746,.349,.075},
        {-.714,.391,.17},{-.679,.38,.04},{-.616,.408,.05},{-.574,.417,.14},{-.542,.46,.36},
        {-.511,.477,.03},{-.43,.526,.025},{-.37,.613,.015},{-.31,.697,.14},{-.287,.699,.07},
        {-.257,.703,.02},{-.18,.774,.025},{-.055,.798,.12},{-.018,.782,.32},{.018,.73,.027},
        {.14,.616,0.},{.27,.55,.09},{.31,.539,.05},{.42,.482,.06},{.466,.479,.18},{.49,.463,.03},
        {.58,.38,.04},{.625,.394,.25},{.66,.37,.11},{.698,.356,.025},{.84,.281,.03},{.913,.274,.07},
        {.941,.273,.47},{.959,.251,.82},{.981,.19,1.},{.996,.088,.87},{1.,0.,.46}
    };
    constexpr int Half=UE_ARRAY_COUNT(Section)-1;
    constexpr int Stride=2*Half+1;
    for(int I=0;I<=Steps;++I)
    {
        const double T=double(I)/Steps;
        // Transport tight return bends over a wider interval than the
        // section pitch so the inner bevel does not double back on itself.
        V Tangent=(Line(FMath::Min(1.,T+Span))-Line(FMath::Max(0.,T-Span))).GetSafeNormal();
        if(Span>.01)
        {
            // The broad root and the tip each need a different bank.
            const double Upright=.23+.17*FMath::Exp(-FMath::Square((T-.64)*10.));
            Tangent=(Tangent*(1.-Upright)+V::UpVector*Upright).GetSafeNormal();
        }
        const V Cross=V::CrossProduct(Face,Tangent).GetSafeNormal();
        Face=V::CrossProduct(Tangent,Cross).GetSafeNormal();
        const double Phase=Twist*T*(.73+.27*T);
        const V Side=Cross*FMath::Cos(Phase)+Face*FMath::Sin(Phase);
        const V Top=Face*FMath::Cos(Phase)-Cross*FMath::Sin(Phase);
        const double Q=Taper(T);
        const V O=Line(T);
        auto Offset=[&](int Lane)
        {
            const bool Back=Lane>Half;
            const auto& S=Section[Back?2*Half-Lane:Lane];
            if(Spear)
            {
                // Dark planar blade with a narrow raised ferrule, a polished
                // edge and an off-axis fuller, unlike the rippled left fork.
                const double Z=FMath::Pow(FMath::Max(0.,1.-S.X*S.X),.69);
                const double Raised=.108*FMath::Exp(-FMath::Square((S.X+.34)*9.));
                const double Flute=.14*FMath::Exp(-FMath::Square((S.X-.50)*6.));
                const double Relief=Z*(.71-.14*S.X+Raised-Flute);
                return Side*(S.X*W)+Top*(Relief*H*(Back?-.78:1.));
            }
            const double Roll=.044*FMath::Sin(17.*T+5.4*S.X)+.028*FMath::Cos(26.*T-3.1*S.X);
            return Side*(S.X*W)+Top*(S.Y*H*(Back?-.84:1.)*(1.+Roll));
        };
        for(int J=0;J<Stride;++J)
        {
            const auto& S=Section[J>Half?2*Half-J:J];
            const V D=Offset(J);
            const V Across=Offset((J+1)%(2*Half))-Offset((J+2*Half-1)%(2*Half));
            const V Surface=O+D*Q;
            const double Pitting=FMath::Sin(19.2*Surface.X+21.3*Surface.Y-7.9*Surface.Z)*
                FMath::Cos(33.1*Surface.Y+11.9*Surface.Z);
            const double Wave=FMath::Sin(19.3*T+2.56*S.X)*.019+.013*FMath::Cos(31.3*T-8.8*S.X);
            // Pitting is locked to the cast and breaks up the reflected
            // strip. The sharp glints come from the lights, never UV1.x.
            const float Edge=float(S.Polish);
            const double Cut=.053*FMath::Sin(34.1*S.X+2.6*FMath::Cos(11.6*T));
            // A chased groove follows the cast, finer pits interrupt the
            // polish on the web between grooves. Keep the cutting lip clean.
            const double Groove=FMath::Sin(61.*S.X+3.1*FMath::Sin(8.7*T+S.X));
            const double Hammer=FMath::Sin(73.31*Surface.Z+47.19*Surface.X+21.69*Surface.Y);
            const double Wear=(1.-Edge)*(.56+.44*FMath::Cos(12.1*S.X+7.61*T));
            const double Grain=Pitting*(.086-.064*Edge)+Wear*(Hammer*.098+.052*Groove);
            const V N=(V::CrossProduct(Tangent,Across).GetSafeNormal()+
                Side*(Spear?.11*Grain:Wave+Grain+Cut*(1.-Edge))+
                Tangent*(Spear?.03*T+.012*Pitting:.054*T+.048*Pitting-.072*Wear*Hammer)).GetSafeNormal();
            const float AlloyMix=float(Edge*Edge*(.67+.19*FMath::Sin(9.46*T+S.X*2.7)+.09*Pitting));
            const float Depth=float(.81+.17*FMath::Sin(8.7*T+6.6*S.X)+.09*Pitting+Cut+.08*Wear*Groove);
            const C BronzeBlack=(Spear?C(.084f,.073f,.066f):C(.19f,.105f,.084f))*Depth;
            const C Dye=BronzeBlack*(1.f-AlloyMix)+(Alloy*.52f+Pearl*.48f)*AlloyMix;
            const double Rough=Spear?.192-.048*Edge+.021*Pitting:
                .206-.076*Edge+.027*Pitting+.023*FMath::Cos(12.7*T+4.37*S.X)+.044*Hammer*Wear;
            const int K=M.Add(Surface,N,Dye,P(.823+.174*Edge,FMath::Max(.15,Rough)),P(0.,1.));
            if(I && J)M.Join(K,Stride);
        }
    }
    if(Chased)
    {
        // Fit the silver and brass to the actual section, including its
        // change of bank. The sides meet the openwork below the tip.
        const int Base=M.Positions.Num()-(Steps+1)*Stride;
        for(int Lane:{10,17,22,32})
        {
            auto Track=[&](double T)
            {
                const double F=(.042+T*.887)*Steps;
                const int I=int(F);
                const int K=Base+I*Stride+Lane;
                const V A=M.Positions[K]+M.Normals[K]*.021;
                const V B=M.Positions[K+Stride]+M.Normals[K+Stride]*.021;
                return A+(B-A)*(F-I);
            };
            Wire(M,Track,M.Normals[Base+Stride*(Steps/2)+Lane],
                 Lane==22?.134:.089,Lane==10||Lane==22?Platinum:Alloy,Steps,.105);
        }
    }
}

// Continuous convex jade under a slanted, bevelled socket. The glowing
// inclusions are fixed to the stone, independent of world position and time.
static void JadeEye(Sheet& M,Sheet& Lights,V At,V Wide,V Face,V Up)
{
    constexpr double Radius[]={1.67,1.51,1.36,1.21,1.125,1.061,1.,.93,.84,.72,.59,.47,.35,.22,.11,.015};
    constexpr double Lift[]={-1.42,-.33,.115,.04,.31,.167,.05,.19,.34,.46,.54,.606,.65,.696,.714,.722};
    constexpr double Flux[]={.07,.45,.82,.016,.69,.13,.025};
    constexpr int Steps=40;
    auto Offset=[&](double A)
    {
        const double X=FMath::Cos(A),Z=FMath::Sin(A);
        return Wide*(1.91*X)+Up*(1.47*Z*(1.+.42*X-.16*X*X)+.58*X+.37*X*X-.17);
    };
    for(int I=0;I<16;++I)
    {
        const double R=Radius[I];
        for(int J=0;J<=Steps;++J)
        {
            const double A=UE_DOUBLE_TWO_PI*J/Steps;
            const V Delta=Offset(A)*R;
            const V Pos=At+Delta+Face*Lift[I];
            const V Tangent=Offset(A+.01)-Offset(A-.01);
            const V Radial=V::CrossProduct(Face,Tangent).GetSafeNormal();
            const double Bias=I<6?(Lift[I+1]-Lift[I==0?0:I-1])/.53:.54*R;
            const V N=(Face+Radial*Bias).GetSafeNormal();
            int K;
            if(I<=6) K=Hammered(M,Pos,N,Jet,I==2?Gilt:Platinum,Flux[I],.08);
            else
            {
                const double U=V::DotProduct(Wide,Delta),D=Delta.Z;
                const double Plume=.5+.5*FMath::Sin(3.*U-2.1*D+FMath::Sin(4.3*D+2.*U));
                const double Glint=FMath::Max(0.,1.-((U+.41)*(U+.41)+(D-.22)*(D-.22))*3.);
                const float Inlay=float(.046+.093*Plume+.19*Glint);
                const C Stone=C(.005f,.49f,.011f)*(1.f-Inlay)+Mint*(Inlay*.42f);
                K=M.Add(Pos,N,Stone,P(.136,.31),P(.14+.27*(1.-R)+.21*Plume+.12*Glint,.63+.34*(1.-R*R)));
            }
            if(I && J) M.Join(K,Steps+1);
        }
    }
    Wire(M,[&](double T){return At+Offset(T*UE_DOUBLE_TWO_PI)*1.127+Face*.323;},
         Face,.132,Gilt,Steps,.104,0.);
    Lights.Brush([&](double T){return At+Face*.74+Wide*(T*1.12-.88)+Up*(.009+.29*T);},
                 .096,Mint,.096,9,Face);
}
}

static void InkShoulder(Sheet& Metal,Sheet& Lights,int Sign)
{
    using namespace InkCarving;
    const bool Great=Sign<0;
    const double Size=Great?.887:.795;
    const double Seat=RiftUpperBack::TorsoWeight();
    const V Root(Sign*((Great?19.81:20.18)-1.36*Seat),-2.58,(Great?148.72:146.84)-1.43*Seat);
    // Turn the smaller relief toward the sternum. Its scrolls were
    // edge-on in front view, hiding most of the engraving.
    const double Yaw=Great?.705:.462;
    const V Out(Sign*FMath::Sin(Yaw),FMath::Cos(Yaw),0.),Along(-Sign*Out.Y,FMath::Sin(Yaw),0.);
    const V Up=V::UpVector;
    // Seat the bowl lower on the acromion. Preserve the long forged
    // tips above it without scaling the entire casting up to their height.
    auto Local=[&](double X,double Y,double Z){
        const double Crest=FMath::SmoothStep(8.7,21.5,Z);
        const double Pitch=FMath::Clamp(Sign*Along.X*X+Sign*Out.X*Y,-9.,12.);
        return Root+(Along*X+Out*Y+Up*Z)*Size+
            Up*(Crest*(Great?3.72:3.49)-.063*Pitch*(1.-Crest));
    };
#if !UE_BUILD_SHIPPING
    const bool bMovingSuit=RiftFigureStand::FCombatSkin::Active();
#endif
    auto Dome=[&](double A,double T)
    {
#if !UE_BUILD_SHIPPING
        if(bMovingSuit)
        {
            // Retain the crown and roll the hem up around the clavicle
            // and upper arm. One knot per 15 degrees in the bowl frame.
            static constexpr double Hem[2][24]={
            {0.64,0.76,0.97,1.00,1.00,0.75,0.32,0.27,0.27,0.33,0.41,0.49,
             0.59,0.90,1.00,1.00,0.94,0.90,0.91,0.94,0.76,0.61,0.58,0.60},
            {0.67,0.82,1.00,1.00,0.50,0.22,0.17,0.16,0.17,0.24,0.46,0.88,
             1.00,1.00,1.00,0.94,0.85,0.82,0.79,0.69,0.58,0.47,0.47,0.55}
            };
            const auto& CurvePoints=Hem[Great?0:1];
            const double K=A*(12./UE_DOUBLE_PI);
            const int32 I=FMath::FloorToInt(K);
            const double U=K-I;
            const auto Knot=[&](int32 J){return CurvePoints[((I+J)%24+24)%24];};
            const double P=Knot(-1),B0=Knot(0),B1=Knot(1),N=Knot(2);
            const double Edge=B0+.5*U*(B1-P+U*(2.*P-5.*B0+4.*B1-N+U*(3.*(B0-B1)+N-P)));
            T*=FMath::Min(1.,Edge);
        }
#endif
        const double B=.008+T*(1.9+.29*FMath::Cos(A)+.16*FMath::Cos(A*3.));
        const double R=FMath::Sin(B)*(1.+.037*FMath::Cos(6.*A+T*1.6)+.026*FMath::Sin(11.*A-7.*T));
        const double Tall=Great?11.2:10.4;
        const double Ridge=R*(1.1*FMath::Cos(A*3.-T)+.42*FMath::Cos(A*8.+4.*T));
        return Local(R*12.33*FMath::Sin(A),R*13.4*FMath::Cos(A),
                     Tall*FMath::Cos(B)+Ridge+(Great?-.25:1.75)*R*FMath::Sin(A));
    };
    const int BowlStart=Metal.Positions.Num();
    Shell(Metal,Dome,Root,42);
    for(double T:{.887,.978})
        Chase(Metal,[&](double U){return Dome(U*UE_DOUBLE_TWO_PI,T);},Out,.28,.34,
              Jet,T>.9?Gilt:Slate,42,0.);

    auto Horn=[&](V A,V B,V D,V E,double W,double H,double Twist,C Lip=Platinum)
    {
        const int Steps=W>=3.3?153:W>=2.4?81:44;
        auto Width=[](double T)
        {
            return .002+FMath::Pow(1.-T,.66)*(.77+.10*FMath::Sin(7.5*T)+.071*FMath::Sin(18.*T));
        };
        Lacquer(Metal,Rail{A,B,D,E},Width,Out,W*Size*.81,H*Size*.77,Twist*Sign,Lip,Steps);
    };
    auto Rib=[&](V A,V B,V D,V E,double W,double H,C Lip=Slate,V Normal=V::RightVector)
    {
        const Rail Line{A,B,D,E};
        if(W<.52)
        {
            Wire(Metal,Line,Normal,W*Size*.74,Lip,18);
            return;
        }
        // Keep the cheek and forehead masses full. Narrow the upturned
        // scrolls and lower the height of the raised silver work.
        const double Spread=W*Size*(W>3.1?.65:.602);
        const double Height=H*Size*(W>3.1?.72:.62);
        constexpr int Cuts=36;
        Chase(Metal,Line,Normal,Spread,Height,Jet,Lip,Cuts,1.,.03);
        if(W>1.16)
        {
            const V Lift=Normal;
            // Chase rolls with the surface. Recover its centre crest and a
            // shoulder from the actual section, avoiding a floating overlay.
            const int First=Metal.Positions.Num()-(Cuts+1)*15;
            for(int Pass=0;Pass<(W>2.9?2:1);++Pass)
            {
                const int Lane=Pass?2:5;
                const auto Track=[&](double T)
                {
                    const double F=T*Cuts;
                    const int Step=FMath::Min(Cuts-1,int(F));
                    const int K=First+Step*15+Lane;
                    const V P1=Metal.Positions[K]+Metal.Normals[K]*.025;
                    const V P2=Metal.Positions[K+15]+Metal.Normals[K+15]*.025;
                    return P1+(P2-P1)*(F-Step);
                };
                Wire(Metal,Track,Lift,Pass?.11:.169,Pass?Platinum:Gilt,Cuts,.081);
            }
        }
    };
    // Hammered facets with a raised, returning silver edge over the clavicle.
    // These run over the crown of the bowl instead of ending at the frontal rim.
    for(int I=0;I<(Great?7:5);++I)
    {
        const double D=I*(Great?.394:.48)-1.38;
        const double Phase=I*1.87;
        auto Land=[&](double T)
        {
            const double A=D+.42*FMath::Sin(4.8*T+Phase)*(.32+.68*T)+.36*(1.-T);
            // Expose the root of the large bronze crest above the ribs.
            const double U=(Great?.106-.056*T:.05)+.069*FMath::Sin(Phase)*T+.609*T;
            const V P0=Dome(A,U);
            return P0+(P0-Root).GetSafeNormal()*(.68*FMath::Sin(UE_DOUBLE_PI*T));
        };
        Chase(Metal,Land,Up,(I%2?.79:1.25)*Size,(I%2?.66:.98)*Size,
              Gun,I%3?Slate:Gilt,17);
        const V N=(Land(.51)-Root).GetSafeNormal();
        Chase(Metal,[&](double T)
        {
            const V P0=Land(T);
            return P0+(P0-Root).GetSafeNormal()*((I%2?.66:.98)*Size*FMath::Sin(UE_DOUBLE_PI*T));
        },N,.16*Size,.127*Size,Umber,I%2?Platinum:Bronze,17);
    }

    // Narrow embossed vanes turn across the inner shoulder. Fan out over
    // the clavicle towards the rim instead of repeating the front mask.
    for(int I=0;I<(Great?5:6);++I)
    {
        const double A0=1.36+I*.237;
        auto Feather=[&](double T)
        {
            const double Wave=FMath::Sin(T*6.8+I*.36);
            const double A=A0+.21*Wave+T*.14;
            const double U=(Great?.183-.067*T:.116)+.72*T+.08*FMath::Cos(1.7*I)*T;
            const V P0=Dome(A,U);
            return P0+(P0-Root).GetSafeNormal()*(Size*.45*FMath::Sin(UE_DOUBLE_PI*T));
        };
        const V N=(Feather(.51)-Root).GetSafeNormal();
        const double H=Size*(I%2?.65:.89);
        Chase(Metal,Feather,N,Size*(I%2?.92:1.16),H,Jet,I%2?Platinum:Bronze,17,1.,.075);
        Chase(Metal,[&](double T)
        {
            const V P0=Feather(T);
            return P0+(P0-Root).GetSafeNormal()*(H*.98*FMath::Sin(UE_DOUBLE_PI*T));
        },N,.158,.205,Gun,I%2?Gilt:Platinum,16);
    }

    // A continuous cast border under the raised tongues. Sweep each
    // flute along the actual dome and sink its two ends into the shell.
    // The turns alongside the eye project outwards, not across the socket.
    for(int I=0;I<(Great?9:6);++I)
    {
        const double Start=-1.42+I*(Great?.347:.519);
        const double Curl=(I%3==0?-.44:.41);
        const double End=.697+.109*FMath::Cos(1.82*I);
        auto Fold=[&](double T)
        {
            const double A=Start+Curl*FMath::Sin(6.6*T-.95)*(.42+.51*T)+.17*FMath::Sin(10.*T+I*.2);
            const V P0=Dome(A,.078+(End-.078)*T);
            return P0+(P0-Root).GetSafeNormal()*(1.12*FMath::Sin(T*UE_DOUBLE_PI)-.15);
        };
        const V Forward=(Fold(.56)-Root).GetSafeNormal();
        Chase(Metal,Fold,Forward,1.54*Size,1.17*Size,Umber,I%3?Slate:Bronze,48,1.,.026);
        auto Crest=[&](double T)
        {
            const V P0=Fold(T);
            return P0+(P0-Root).GetSafeNormal()*(1.15*Size*FMath::Sin(T*UE_DOUBLE_PI));
        };
        Chase(Metal,Crest,Forward,.196*Size,.137*Size,Jet,I%2?Bronze:Platinum,48,1.,.039);
    }

    // Coiled ribbon recessed into one cheek of the mask. Varying pitch and
    // rolled shoulders on the outer turn give a solid cloud, not a hollow hoop.
    auto Scroll=[&](V Center,V Normal,double Radius,double Turn,double StartAngle,C Lip)
    {
        const V Across=V::CrossProduct(Normal,Up).GetSafeNormal();
        auto Spiral=[&](double T)
        {
            const double R=Radius*(1.-.86*T);
            const double A=StartAngle+T*Turn*UE_DOUBLE_TWO_PI;
            return Center+Across*(R*FMath::Cos(A))+Up*(R*.83*FMath::Sin(A))+
                   Normal*(Radius*(.26*FMath::Sin(UE_DOUBLE_PI*T)-.32*(1.-T)*(1.-T)));
        };
        Chase(Metal,Spiral,Normal,Radius*.201,Radius*.207,Jet,Lip,44,.89,.074);
        Chase(Metal,[&](double T)
        {
            return Spiral(T)+Normal*(Radius*(.029+.174*FMath::Sin(UE_DOUBLE_PI*T)));
        },Normal,Radius*.064,Radius*.059,Gun,Platinum,44,.94,.055);
        auto Groove=[&](double T)
        {
            return Spiral(T)+Normal*(Radius*(.024+.238*FMath::Sin(UE_DOUBLE_PI*T)));
        };
        Wire(Metal,Groove,Normal,Radius*.056,Pearl,44,.126);
        if(Radius>3.)
        {
            Wire(Metal,[&](double T)
            {
                const double A=StartAngle+T*Turn*UE_DOUBLE_TWO_PI;
                const double Q=FMath::Sin(UE_DOUBLE_PI*T);
                return Spiral(T)+(Across*FMath::Cos(A)+Up*FMath::Sin(A))*(.154*Q*Radius)+
                       Normal*(Radius*(.029+.147*Q));
            },Normal,Radius*.047,Platinum,44,.112);
        }
    };

    // Inlaid wire follows the rim of the cheek plates over their high
    // points. The irregular rolled return breaks up long specular streaks.
    for(int I=0;I<5;I++)
    {
        const double U=I*.88;
        const double Drop=U*.46;
        Rib(Local(-10,6,3+U),Local(-9+U,12,6.1+U),Local(-1,12,4+U),Local(2+U,8.5,10.4+U*.52),
            .38,.26,I%2?Bronze:Platinum,Out);
        Rib(Local(-8,9,-2-Drop),Local(-6,13,-6.8-Drop),Local(.6,14,-5.7-Drop),Local(5+U,8,-2.5-Drop),
            .42,.31,I%2?Platinum:Gilt,Out);
    }
    Scroll(Local(4.44,13.07,-1.22),Out,2.52,1.58,.47,Gilt);
    Scroll(Local(-4.79,12.05,5.86),Out,2.31,-1.53,1.26,Platinum);
    if(Great)
    {
        // Long, swept pinions behind the temple, then a cluster of shorter
        // tongues. Each follows a different arc through the crown.
        // Sweep the crest inward over the clavicle. Leave a channel
        // between its tip and the temple, even as the arm comes forward.
        // The large casting broadens twice, once over the bowl and once
        // above the fork, before it curls back to a near vertical point.
        // Interpolate position and section size together through both bends.
        const V Spine[]={
            Local(-3.12,1.,7.61),Local(-2.01,-.74,10.39),Local(-.22,-1.99,12.71),
            Local(-.03,-2.60,14.31),Local(.69,-3.11,15.77),Local(-.89,-3.22,16.55),
            Local(-2.13,-3.57,17.43),Local(-2.24,-3.95,18.48),Local(-1.73,-4.18,19.60),
            Local(-.50,-4.63,20.51),Local(.02,-5.01,21.08),Local(.09,-5.24,21.60)
        };
        constexpr double Widths[]={1.22,1.20,.724,.529,.636,.579,.54,.483,.365,.216,.108,.002};
        static_assert(UE_ARRAY_COUNT(Spine)==UE_ARRAY_COUNT(Widths));
        auto Sample=[](const auto& Knots,double T)
        {
            constexpr int Last=UE_ARRAY_COUNT(Knots)-1;
            const double F=T*Last;
            const int I=FMath::Min(Last-1,int(F));
            const auto& A=Knots[I];
            const auto& B=Knots[I+1];
            return Curve(A,A+(B-Knots[FMath::Max(0,I-1)])/6.,
                           B-(Knots[FMath::Min(Last,I+2)]-A)/6.,B,F-I);
        };
        Lacquer(Metal,[&](double T){return Sample(Spine,T);},
                      [&](double T){return Sample(Widths,T);},
                      Out,3.1*Size,2.41*Size,1.04,Bronze,223,.155);
        // Inner barb, flattened outer return, narrow tongue and broad wing.
        Horn(Local(-1.29,-3.15,16.42),Local(-1.19,-3.09,17.27),Local(-2.04,-3.46,18.24),Local(-1.18,-4.14,18.76),1.25,1.13,-.39,Bronze);
        Horn(Local(-1.6,-1.62,9.95),Local(4.94,-1.27,18.24),Local(-5.56,-3.02,13.56),Local(-5.58,-5.08,16.27),1.78,1.32,-1.47,Umber);
        Horn(Local(-2.3,-1,10.4),Local(4.36,-4.11,11.32),Local(-1.46,-5.65,13.36),Local(.87,-6.69,15.08),2.36,1.63,.93,Bronze);
        Horn(Local(-3.4,-2.32,8.16),Local(.13,-3.18,8.04),Local(6.21,-4.68,10.63),Local(3.03,-6.55,14.78),5.23,2.78,-.31,Slate);
        Horn(Local(-3,2,8),Local(-3,5,16),Local(-8,2,16),Local(-8,.8,17.4),2.51,1.96,.94,Gilt);
        Horn(Local(-7,-2,6),Local(-15,0,9),Local(-15,1,12),Local(-11.1,2,14.45),2.72,1.95,1.44);
        Horn(Local(-4,-7,4),Local(-15,-6,9),Local(-12,-2.7,9),Local(-12.4,-2,12.1),2.84,1.75,1.36,Gilt);
        Horn(Local(-7,6,6),Local(-9,9,10),Local(-8.1,9.5,11.1),Local(-8.1,9,12.7),2.76,1.82,-.87,Slate);
        Horn(Local(-6,9,5),Local(-9,10,8),Local(-10.3,8.4,8),Local(-9.75,8.1,10.4),2.02,1.5,-1.39);
        Horn(Local(1,9,5),Local(4,10,11),Local(1.8,5.6,13.1),Local(.55,5.24,15.44),1.99,1.62,.7);
        Horn(Local(3,8,7),Local(6,9,13),Local(7,7,11),Local(8,7,13),1.52,1.21,-.33,Gilt);

        const int MaskStart=Metal.Positions.Num();
        const int InlayStart=Lights.Positions.Num();
        // A broad forehead boss, tapered nasal ridge, deep lower jaw and
        // overlapping cheek plates. Negative X follows the projecting snout.
        Rib(Local(-10,3,7),Local(-8,10,9),Local(-5,15,4),Local(.6,12,5.6),2.73,1.71,Slate,Out);
        Rib(Local(-7,8,4),Local(-9,15,2),Local(-6,15,-4),Local(-1,11,-6),2.52,1.94,Slate,Out);
        Rib(Local(-5,8,2),Local(-6,14,-4),Local(0,16,-7),Local(7,6,-6),3.85,2.4,Umber,Out);
        Rib(Local(1,10,-7),Local(8,15,-.6),Local(2,12,5.2),Local(5,4,12),3.4,1.91,Slate,Out);
        Rib(Local(-10,9,4),Local(-7,13,9),Local(-5,16,2),Local(-3,12,6),1.85,1.12,Platinum,Out);
        Rib(Local(-1,6,11),Local(-.3,14,6),Local(-3,15,9),Local(-5,11,5),1.35,1.12,Gilt,Out);
        Rib(Local(-4,14,-3),Local(-6,15.2,-4),Local(-9,12.4,-3.3),Local(-9.8,11,-1.7),1.23,.86,Platinum,Out);
        Horn(Local(-5.4,13,-2.5),Local(-6.8,14,-1.7),Local(-8,12,-2.6),Local(-8.7,12.3,-.6),1.24,1.05,-.47,Gilt);
        Horn(Local(-2,12,-6),Local(-5,13,-9),Local(-6,10.5,-8.4),Local(-6.35,9.45,-10.65),1.84,1.65,-1.32,Slate);
        Horn(Local(3,12,-5),Local(-1,13,-8.4),Local(-5,11,-7),Local(-5.3,11.4,-9.6),1.18,1.12,-.84,Gilt);

        // Four leaves fan out of the brow. The flare and the groove run
        // continuously up each tongue. Sink the feet under the socket.
        auto Plume=[&](V A,V B,V D,V E,double Width,double Height,double Bank,C Edge)
        {
            const Rail Path{A,B,D,E};
            auto Span=[](double T)
            {
                const double Swell=FMath::Sin(UE_DOUBLE_PI*T);
                return .002+FMath::Pow(1.-T,.74)*(.37+Swell*(1.17+.28*FMath::Sin(9.*T)));
            };
            Lacquer(Metal,Path,Span,Out,Width*Size*.87,Height*Size*.94,Bank,Edge,68,.018,false,true);
        };
        Plume(Local(-10.2,9.3,.3),Local(-13.1,10.5,4.6),Local(-8.1,9.8,5.6),Local(-8.64,6.53,10.2),1.81,1.12,-.28,Slate);
        Plume(Local(-6.3,13.71,.26),Local(-9.8,14.18,7.33),Local(-3.2,11.67,6.19),Local(-4.2,7.72,12.19),2.02,1.13,.37,Gilt);
        Plume(Local(-2.39,15.08,2.1),Local(-5.6,17.92,8.94),Local(1.62,10.3,5.1),Local(.34,3.8,12.74),2.46,1.27,-.55,Platinum);
        Plume(Local(2.33,14.23,1.53),Local(-.73,17.32,7.12),Local(5.17,11.73,5.27),Local(4.32,6.73,10.97),2.13,1.16,.52,Bronze);
        Scroll(Local(-7.17,13.78,2.21),Out,1.61,1.28,1.1,Bronze);
        Scroll(Local(-2.94,15.95,4.3),Out,1.83,-1.23,1.16,Slate);
        Scroll(Local(1.93,15.07,3.33),Out,1.94,1.38,1.64,Platinum);
        JadeEye(Metal,Lights,Local(-1.83,15.4,.29),Along,Out,Up);
        Rib(Local(-6.6,12.78,-1.7),Local(-5.1,16.76,3.85),Local(-2.31,15.7,.58),Local(1.93,14.78,4.19),.72,.69,Gilt,Out);
        Rib(Local(-5,14,-3),Local(-1,17,-3.6),Local(3,17,-.4),Local(7,10,1),.98,.85,Slate,Out);
        Rib(Local(-9,14,-8),Local(-4,14,-3),Local(-3,14.4,-7),Local(4,12.7,-3),1.25,1.06,Gilt,Out);
        Rib(Local(-5.6,9.3,-9.3),Local(-2,14.2,-6),Local(5,13,-9),Local(6,10,1),1.73,1.29,Platinum,Out);
        Rib(Local(-2,12,-6),Local(1,17,-3),Local(6,14,-3),Local(8,15,0),.91,.73,Gilt,Out);
        Horn(Local(-2.73,15,-4.2),Local(-2.82,17,-2.5),Local(-2.4,16.8,-1.7),Local(-1.67,16.43,-.49),.72,.59,-.16,Gilt);
        Scroll(Local(7.43,12.17,1.28),V(-.176,.984,.046).GetSafeNormal(),4.35,1.91,2.46,Platinum);
        Scroll(Local(-5.43,13.35,-.65),Out,1.76,-1.32,1.04,Bronze);
        Scroll(Local(1.53,12.41,7.44),V(-.61,.62,.48).GetSafeNormal(),1.96,1.25,1.31,Slate);
        Scroll(Local(-11.33,2.76,1.46),V(-.88,-.474,0.),3.71,-1.51,.74,Bronze);
        Plume(Local(4.5,13.4,1.83),Local(1.37,16.58,7.53),Local(10.03,12.37,6.8),Local(8.82,9.21,11.31),2.61,1.53,.32,Platinum);
        Rib(Local(5,13,-1),Local(3,16,6),Local(9,12,6),Local(9,11,13),1.1,.86,Gilt,Out);
        // Roll the relief out toward the upper arm. Its setting and
        // reflected green pinlight belong to the same rigid casting.
        const FQuat Roll(Up,.172);
        auto Turn=[&](Sheet& Part,int Start)
        {
            for(int K=Start;K<Part.Positions.Num();++K)
            {
                Part.Positions[K]=Root+Roll.RotateVector(Part.Positions[K]-Root)+Up*.39;
                Part.Normals[K]=Roll.RotateVector(Part.Normals[K]);
            }
        };
        Turn(Metal,MaskStart);
        Turn(Lights,InlayStart);
    }
    else
    {
        Horn(Local(8,-2,4),Local(8,3,11),Local(3,3,11),Local(4,4,13),2.08,1.75,-.95,Gilt);
        Rib(Local(11,-5,-3),Local(14,3,-4),Local(12,6,6),Local(4,5,11),1.69,1.56,Platinum);
        Rib(Local(12,-1,2),Local(13,5,6),Local(7,7,10),Local(1,1,13),1.17,.92,Gilt);
        // The small shoulder is a swept asymmetric wing with a single
        // hooked silver spur at its forward tip and an exposed throat.
        const Rail Spur{Local(2.32,2.7,5),Local(2.84,2.55,12.18),Local(-.76,1.33,16.75),Local(-1.14,.71,20.42)};
        Lacquer(Metal,Spur,[](double T)
        {
            return .0015+FMath::Pow(1.-T,.77)*(.886+.196*FMath::Sin(4.5*T-1.42));
        },Out,3.12*Size,1.62*Size,.61,Pearl,151,.001,true);
        Horn(Local(-7,5,2),Local(-12,5,10),Local(-10,3,10),Local(-12,2,11.1),2.58,2.19,-1.34,Gilt);
        Horn(Local(6,6,1),Local(7,11,8),Local(3,7,9.6),Local(5,9,12.4),2.4,1.86,1.28);
        Horn(Local(9,4,-3),Local(10,11,1),Local(11,10,3),Local(14,9,5),1.47,1.53,-.7,Gilt);
        Horn(Local(-4,8,-2),Local(0,18,-9),Local(6,15,-6),Local(5,14,-11),2.67,1.77,-1.07,Platinum);
        Rib(Local(-8,2,10),Local(-6,11,10),Local(4,17,-7),Local(9,10,-6),2.83,2.09,Pearl,Out);
        Rib(Local(8,10,-5),Local(8,18,2),Local(4,10,10),Local(-3,.5,11.7),2.46,2.07,Platinum,Out);
        Rib(Local(7,11,0),Local(12,9,9),Local(6,4,7),Local(2,2,13),2.07,1.86,Gilt,Out);
        Rib(Local(-12,1,2),Local(-6,18,3),Local(2,13,-11),Local(9,10,-7),1.85,1.41,Gilt,Out);
        Rib(Local(-13,3,11),Local(-6,14,-2),Local(-2,18,8),Local(5,12,9),1.89,1.43,Slate,Out);
        Rib(Local(-7,13,-1),Local(-6,18,-9),Local(4,14,-8),Local(3,9,-14),1.21,.97,Platinum,Out);
        Scroll(Local(-2.78,13.66,1.94),Out,3.18,-1.38,1.71,Bronze);
        Scroll(Local(6.81,10.71,-4.59),V(.31,.951,0.),2.36,1.26,2.42,Slate);
        Scroll(Local(-11.98,2.46,1.62),V(.86,-.51,0.),3.91,-1.52,1.01,Slate);
    }
    // Heat-blue recesses give way to a thin layer of gold on the raised
    // flutes. Keep the low roughness of the cutting edge and the jade.
    for(int K=BowlStart;K<Metal.Positions.Num();++K)
    {
        if(Metal.Finish[K].X<.5)continue;
        const V& X=Metal.Positions[K];
        const double Mark=FMath::Sin(9.72*X.Z+6.12*X.Y)*FMath::Cos(12.97*X.X+4.22*X.Z);
        C& Tone=Metal.Colours[K];
        const float Peak=FMath::Max3(Tone.R,Tone.G,Tone.B);
        const float Leaf=FMath::SmoothStep(.18f,.76f,Peak);
        const float Brush=float(.5+.5*FMath::Cos(X.Z*.94+X.X*.61+X.Y*.39+.31*Mark));
        const float Glint=Brush*Brush*Brush;
        const bool Edge=Metal.Detail[K].X<=0.;
        const float Veil=float(.87+.07*Mark+.12*Glint);
        const C BronzeTone(Tone.R*1.39f+.028f,Tone.G*1.13f+.009f,Tone.B*.78f+.004f);
        const C LeafTone(1.f,.56f+.18f*Glint,.115f+.18f*Glint);
        Tone=(BronzeTone*(1.f-.82f*Leaf)+LeafTone*(.82f*Leaf))*Veil;
        Metal.Detail[K].X=.025+.068*Peak+Leaf*(.155+.43*Glint)+FMath::Min(.32,Metal.Detail[K].X*.74);
        if(!Edge)
        {
            Metal.Finish[K].Y=FMath::Clamp(Metal.Finish[K].Y+.029*Mark,.15,.37);
            Metal.Normals[K]=(Metal.Normals[K]+V(.041,-.027,.049)*Mark).GetSafeNormal();
        }
    }
}

static void InkBracer(Sheet& Metal,Sheet& Lights,int Sign)
{
    using namespace InkCarving;
    const C Patina(.075f,.038f,.032f),Aurum(.972f,.577f,.145f),Frost(1.f,.838f,.478f);
    const V Elbow(Sign*37.3162,-3.3507,123.0001),Wrist(Sign*51.4197,13.9203,106.1019);
    const V Span=Wrist-Elbow,Dir=Span.GetSafeNormal();
    const V U=V::CrossProduct(Dir,V::RightVector).GetSafeNormal()*Sign;
    const V B=V::CrossProduct(Dir,U);
    auto Radial=[&](double A){return U*FMath::Cos(A)+B*FMath::Sin(A);};
    auto Guard=[&](double A,double T)
    {
        const double Bell=.072*FMath::Cos(A)+.031*FMath::Cos(3.*A+Sign*.39);
        const double D=.115+.878*T-Bell*(1.-T)*(1.-T)+.019*T*T*FMath::Cos(4.*A);
        const double Flute=FMath::Cos(5.*A+Sign*(1.9*T-.53*FMath::Sin(6.7*T)));
        const double Radius=Curve(7.31,7.53,4.41,4.53,T)+.18*Flute+.14*Flute*Flute;
        // Relieve only the inside of the elbow and the palm-facing rim.
        // Keep the chased bands in the same coordinates as the metal.
        double Station=D;
#if !UE_BUILD_SHIPPING
        if(RiftFigureStand::FCombatSkin::Active())
        {
            const double AA=-Sign*A;
            const double Upper=.422*FMath::Clamp(FMath::Cos(AA-1.96)+.08,0.,1.);
            const double Lower=.071*FMath::Clamp(FMath::Cos(AA-1.48)+.09,0.,1.);
            Station+=Upper*FMath::Max(0.,1.-D/.76)-Lower*FMath::Max(0.,(D-.76)/.25);
        }
#endif
        return Elbow+Span*Station+Radial(A)*Radius;
    };
    auto Surface=[&](double A,double T,double Depth)
    {
        return Guard(A,T)+Radial(A)*Depth;
    };
    Shell(Metal,Guard,Elbow+Span*.49,27);

    // Interrupted bands follow the flared mouth and the four scallops of
    // the wrist. The cuff lip is continuous even where the scrolls cross.
    for(double T:{.012,.076,.851,.979})
    {
        const bool Edge=T<.02||T>.93;
        auto Rim=[&](double Q)
        {
            const double A=Q*UE_DOUBLE_TWO_PI;
            return Surface(A,T+(Edge?0.:.024*FMath::Sin(5.*A+T*9.)),.08);
        };
        Chase(Metal,Rim,U,Edge?.53:.31,Edge?.48:.29,Patina,Edge?Aurum:Bronze,64,0.,Edge?.29:.12);
        Wire(Metal,[&](double Q)
        {
            return Rim(Q)+Radial(Q*UE_DOUBLE_TWO_PI)*(Edge?.476:.286);
        },U,.142,Edge?Frost:Aurum,64,Edge?.38:.22,0.);
    }

    auto CScroll=[&](double A,double AlongArm,double Arc,double SpanT,double Start,
                     double Sweep,double Rise,C Edge)
    {
        auto Curl=[&](double T)
        {
            const double R=1.-T*.86;
            const double Phi=Start+Sweep*T;
            const double Theta=A+Arc*R*FMath::Cos(Phi);
            return Surface(Theta,AlongArm+SpanT*R*FMath::Sin(Phi),
                           Rise*(.75+.48*FMath::Sin(UE_DOUBLE_PI*T)));
        };
        const V Plane=Radial(A);
        const double W=Arc*1.12;
        Chase(Metal,Curl,Plane,W,W*.87,Patina,Edge,28,.93,.245);
        Wire(Metal,[&](double T)
        {
            return Curl(T)+Plane*(W*(.11+.78*FMath::Sin(T*UE_DOUBLE_PI)));
        },Plane,W*.36,Frost,28,.38);
    };

    // Large sweeping leaves surround an openwork fan at the elbow.
    // The thin centre line forks into a shorter side vein before the tip.
    for(int I=0;I<5;++I)
    {
        const double A=-Sign*UE_DOUBLE_TWO_PI*(I+.17)/5.;
        const double Phase=I*1.91;
        const double Bend=Sign*(I%2?1.:-1.);
        const V N=Radial(A);
        auto LeafAngle=[&](double T)
        {
            return A+Bend*(.245*FMath::Sin(5.41*T+Phase*.21)+.28*T-.18);
        };
        auto Leaf=[&](double T)
        {
            return Surface(LeafAngle(T),.028+T*(.763+.064*FMath::Sin(Phase)),
                           .09+.41*FMath::Sin(UE_DOUBLE_PI*T));
        };
        const double W=I%2?1.54:1.93;
        const double H=I%2?.62:.87;
        Chase(Metal,Leaf,N,W,H,Patina,I%2?Bronze:Gilt,25,.99,.14);
        for(int Side:{-1,0,1})
        {
            auto Vein=[&](double T)
            {
                const double Q=.015+.985*FMath::Sin(UE_DOUBLE_PI*T);
                const double Angle=LeafAngle(T);
                const V Across=V::CrossProduct(Dir,Radial(Angle));
                return Leaf(T)+(Radial(Angle)*(H*(Side?.71:1.))+
                       Across*(Side*W*.74))*Q;
            };
            Wire(Metal,Vein,N,Side?.12:.21,Side?Gilt:Aurum,24,Side?.16:.37);
        }
        // Keep the main field dark between the elbow crest and wrist clasp.
        CScroll(A+.41*Bend,.228+.037*FMath::Cos(Phase),.43,.107,1.04+Phase,8.25*Bend,.83,Aurum);
        if(I%2==0)CScroll(A-.345*Bend,.561+.021*FMath::Sin(Phase),.297,.071,-.36+Phase,-7.76*Bend,.64,Gilt);
        auto Fork=[&](double T)
        {
            const double Angle=A+Bend*(.2+.49*FMath::Sin(T*4.5-1.6));
            return Surface(Angle,.308+T*.454,.56+.52*FMath::Sin(T*UE_DOUBLE_PI));
        };
        Chase(Metal,Fork,N,.425,.314,Umber,Bronze,17);
        Wire(Metal,[&](double T)
        {
            return Fork(T)+N*(.292*FMath::Sin(UE_DOUBLE_PI*T));
        },N,.154,Aurum,17,.29);
    }

    // Raised wave on the outside of the elbow. Three unequal, rolled lips
    // peel away from a single crest and return over the dark flutes.
    for(int Row=0;Row<3;++Row)
    {
        const double Crest=-Sign*(.64+.054*Row);
        const V Plane=Radial(Crest);
        auto Wave=[&](double T)
        {
            const double A=Crest+Sign*(T-.5)*(2.97-.31*Row);
            const double Dip=.095*FMath::Sin(7.34*T-.91)+.041*FMath::Sin(13.9*T+.33);
            const double Depth=FMath::Sin(UE_DOUBLE_PI*T);
            return Surface(A,.297-.05*Row+Dip*(1.-.19*Row),.16+(1.57-.19*Row)*Depth);
        };
        const double H=Row==0?.79:.47;
        Chase(Metal,Wave,Radial(Crest-Sign*(1.485-.155*Row)),Row==0?1.12:.64,H,
              Row==0?Gun:Patina,Row==0?Gilt:Aurum,41,.93,Row==0?.13:.34);
        auto Flare=[&](double T)
        {
            const double A=Crest+Sign*(T-.5)*(2.97-.31*Row);
            return Wave(T)+Radial(A)*(H*(.07+.95*FMath::Sin(UE_DOUBLE_PI*T)));
        };
        Wire(Metal,Flare,Radial(Crest-Sign*(1.485-.155*Row)),.17,Frost,39,.33);
        if(Row!=1)
            Lights.Brush([&](double T){return Flare((Row?.44:.21)+.263*T)+Plane*.095;},
                         .101,Frost,.49,14,Plane);
    }

    // One tall elbow spur with short flanking leaves. These grow back from
    // the guard rather than reaching inside the flexor side of the joint.
    for(int I:{-1,0,1})
    {
        const double A=-Sign*(.672*I+.13);
        const V N=Radial(A);
        const Rail Line{Surface(A,.411,.08),Surface(A-.26*Sign,.23,1.6),
                        Surface(A+.32*Sign,.07,2.25),Surface(A,.022,I?2.16:3.26)-Dir*(I?2.1:5.7)};
        Flame(Metal,Line,N,I?1.22:2.26,I?.84:1.4,.45*Sign,Patina,I?Aurum:Gilt,22);
    }

    // Small cusps interlock across the cuff. The gilded lips open onto
    // a cool blue inset at the outside of each wrist.
    for(int I=0;I<8;++I)
    {
        const double A=I*UE_DOUBLE_TWO_PI/8.;
        const V N=Radial(A);
        auto Vane=[&](double T)
        {
            const double Q=FMath::Sin(T*UE_DOUBLE_PI);
            return Surface(A+.65*(T-.5)-.023*FMath::Sin(T*UE_DOUBLE_TWO_PI),
                           .899-.081*Q+.031*T,.32+.33*Q);
        };
        Chase(Metal,Vane,N,.72,.44,Patina,I%2?Aurum:Gilt,16,.91,.29);
        Wire(Metal,[&](double T)
        {
            return Vane(T)+N*(.437*FMath::Sin(T*UE_DOUBLE_PI));
        },N,.148,Frost,16,.37);
    }
    const double EyeAngle=-Sign*.43;
    const V Plane=Radial(EyeAngle);
    auto Jewel=[&](double T)
    {
        const double A=EyeAngle+Sign*(T-.5)*1.13;
        return Surface(A,.779-.092*T-.027*FMath::Sin(T*UE_DOUBLE_PI),1.08);
    };
    const C Azure(.064f,.206f,.699f);
    Chase(Metal,Jewel,Plane,1.07,.61,Patina,Aurum,20,1.,.31);
    Chase(Metal,[&](double T){return Jewel(T)+Plane*(.525*FMath::Sin(UE_DOUBLE_PI*T));},
          Plane,.498,.315,Azure,Platinum,18,1.,.31);
    Lights.Brush([&](double T){return Jewel(T)+Plane*(.816*FMath::Sin(UE_DOUBLE_PI*T));},
                 .241,Azure,.83,14,Plane);
    CScroll(EyeAngle+Sign*.39,.821,.35,.064,.89,8.6*Sign,1.08,Aurum);
    CScroll(EyeAngle-Sign*.47,.701,.29,.059,-.47,-8.2*Sign,1.16,Gilt);
}
