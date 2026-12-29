// H_t_mid2 (83:21.20): two chased waves turn over a dark elbow cup.
// The return at the wrist sits over the back of the hand. The palm
// and the inside of the elbow stay open throughout the gesture.
static void PearlBracer(Sheet& Metal,Sheet& Lights,int Side)
{
    const V Elbow(Side*37.3162,-3.3507,123.0001),Wrist(Side*51.4197,13.9203,106.1019);
    const V Span=Wrist-Elbow,Axis=Span.GetSafeNormal();
    const V Outer=V::CrossProduct(Axis,V::RightVector).GetSafeNormal()*Side;
    const V Front=V::CrossProduct(Outer,Axis)*Side;
    const C Oxide(.031f,.014f,.011f),Bronze(.205f,.087f,.035f);
    const C Gold(.996f,.565f,.142f),Electrum(1.f,.868f,.558f),Silver(1.f,.963f,.831f);
    auto Radial=[&](double A){return Outer*FMath::Cos(A)+Front*FMath::Sin(A);};
    auto Bell=[](double X,double W){return FMath::Exp(-FMath::Square(X/W));};
    auto Tip=[](double X,double W){return FMath::Exp(.5-FMath::Sqrt(.25+FMath::Square(X/W)));};
    auto Spline=[](double A,double B,double D,double E,double T)
    {
        return Curve(B,B+(D-A)/6.,D-(E-B)/6.,D,T);
    };

    // Inside radius in 0.01 cm, including fit allowance. Sampled through
    // both arms of Art/Cast/Hero/body.fbx in the lowerarm bind frame.
    // T steps by 0.2 along the shaft, angle by .45 rad from -2.7.
    // The asymmetric section clears the ulna and follows the wrist taper.
    static constexpr int Radius[][11]={
        {632,626,600,541,498,514,559,611,662,678,693},
        {657,632,586,554,515,509,526,538,531,502,456},
        {634,631,585,546,506,479,458,439,418,398,389},
        {532,563,542,489,455,418,384,355,345,330,322},
        {430,475,448,418,390,355,334,341,366,383,378},
        {436,458,437,396,363,337,320,329,369,433,510}
    };
    auto Bore=[&](double T,double A)
    {
        const double X=FMath::Clamp((A+2.7)/.45,0.,10.),Y=FMath::Clamp(T*5.,0.,5.);
        const int J=FMath::Min(9,int(X)),I=FMath::Min(4,int(Y));
        auto Section=[&](int Row)
        {
            const int* R=Radius[FMath::Clamp(Row,0,5)];
            return Spline(R[FMath::Max(0,J-1)],R[J],R[J+1],R[FMath::Min(10,J+2)],X-J);
        };
        const double R=.01*Spline(Section(I-1),Section(I),Section(I+1),Section(I+2),Y-I);
        return R+38.*FMath::Square(FMath::Max(0.,-T))+21.*FMath::Square(FMath::Max(0.,T-.86));
    };
    auto At=[&](double T,double A,double H)
    {
#if !UE_BUILD_SHIPPING
        // Shorten the two swept tips at full palm extension and scoop
        // the open cup on the biceps side, preserving its original taper.
        if(RiftFigureStand::FCombatSkin::Active())
        {
            const double Upper=.329*FMath::Clamp(FMath::Cos(A-1.58)+.05,0.,1.)+
                .173*FMath::Clamp((FMath::Cos(A+2.31)-.57)/.43,0.,1.);
            const double Lower=.161*FMath::Clamp(FMath::Cos(A+.13)+.18,0.,1.);
            T+=Upper*FMath::Max(0.,1.-T/.76)-Lower*FMath::Max(0.,(T-.76)/.36);
        }
#endif
        return Elbow+Span*T+Radial(A)*(Bore(T,A)+H);
    };

    // Move the entire section through each cusp: lining, folded face
    // and bevel share their boundary, including the two raised tips.
    auto Station=[&](double Q,double U)
    {
        const double Mouth=.002+.19*FMath::Square(FMath::Max(0.,U))
            -.194*Tip(U+.118,.097)-.162*Tip(U-.28,.095)-.089*Tip(U+.66,.1)+.022*Bell(U+.45,.109);
        const double Cuff=.919-.159*U*U-.025*U+.194*Tip(U-.132,.103)
            +.158*Tip(U-.435,.094)-.018*Bell(U+.23,.113);
        return .023+.873*Q+(Mouth-.023)*FMath::Square(1.-Q)*(1.-Q)+(Cuff-.896)*Q*Q*Q;
    };
    auto Angle=[](double U){return -.582+1.94*U;};
    auto Skin=[&](double Q,double U,double H)
    {
        return At(Station(Q,U),Angle(U),H);
    };

    // Unequal chisel tracks. The broad, light reflecting edge turns
    // sharply over the elbow, sinks at mid-shaft and rises at the cuff.
    constexpr double Channel[][17]={
        {-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.},
        {-.76,-.81,-.78,-.67,-.62,-.69,-.76,-.74,-.70,-.71,-.79,-.85,-.83,-.74,-.66,-.60,-.54},
        {-.52,-.57,-.56,-.52,-.49,-.56,-.60,-.52,-.43,-.46,-.64,-.71,-.66,-.48,-.41,-.36,-.30},
        {-.22,-.31,-.42,-.45,-.39,-.44,-.48,-.33,-.21,-.23,-.44,-.55,-.49,-.26,-.11,-.04, .02},
        { .01,-.02,-.13,-.24,-.15,-.13,-.18,-.07, .16, .21, .03,-.20,-.26,-.10, .09, .18, .24},
        { .28, .24, .12,-.05, .02, .19, .13, .15, .31, .46, .42, .16,-.02, .06, .23, .36, .44},
        { .55, .52, .43, .26, .27, .38, .44, .42, .55, .68, .67, .46, .28, .35, .50, .61, .65},
        { .76, .77, .70, .56, .54, .62, .79, .76, .79, .85, .86, .77, .66, .64, .75, .81, .83},
        {1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.,1.}
    };
    auto Valley=[&](int Lane,double Q)
    {
        const int J=FMath::Min(15,int(Q*16.));
        const double* Row=Channel[Lane];
        return Spline(Row[FMath::Max(0,J-1)],Row[J],Row[J+1],Row[FMath::Min(16,J+2)],Q*16.-J);
    };
    // Split only the four broad channels. The extra cuts form a narrow
    // gilt lip, a recessed line and the start of the silver shoulder.
    constexpr int Rows=96,Flutes=8;
    constexpr int StartAt[]={0,11,22,35,48,61,74,85,96};
    constexpr int Width=StartAt[Flutes];
    constexpr double Lip[]={0.,.052,.112,.179,.26,.38,.442,.504,.54,.67,.78,.863,.947,1.};
    constexpr double Height[]={0.,.18,.27,.25,.175,.28,.40,.52,.59,.85,.98,.955,.49,0.};
    constexpr double Lustre[]={0.,.13,.91,.26,.027,.09,.014,.025,.32,.82,1.,.96,.21,0.};
    constexpr double Rise[]={.54,.67,.58,1.30,.64,.85,.70,.41};
    struct FBracerCut { int Band,Cut; };
    auto SectionAt=[&](int J)
    {
        int Band=0;
        while(Band+1<Flutes&&J>=StartAt[Band+1])++Band;
        const int Cut=J-StartAt[Band];
        const bool Narrow=Band<2||Band>5;
        return FBracerCut{Band,Narrow&&Cut>5?Cut+2:Cut};
    };
    auto ChaseAt=[&](int Band,double Q)
    {
        // Fade one line before the next takes over, leaving clean dark
        // fields under the rolled lip. Depth is in centimetres.
        switch(Band)
        {
            case 2:return Bell(Q-.688,.157)+.68*Bell(Q-.13,.094);
            case 3:return Bell(Q-.244,.22)+.83*Bell(Q-.818,.17);
            case 4:return Bell(Q-.482,.158)+.65*Bell(Q-.069,.085);
            case 5:return Bell(Q-.27,.146)+.86*Bell(Q-.827,.12);
            default:return 0.;
        }
    };
    auto Track=[&](int Band,int Cut,double Q)
    {
        return FMath::Lerp(Valley(Band,Q),Valley(Band+1,Q),Lip[Cut]);
    };
    auto ReliefAt=[&](int Band,int Cut,double Q,double U)
    {
        const double Wave=FMath::Sin(11.*Q+3.1*U);
        const double Fold=1.+.13*Wave+.11*FMath::Cos(21.*Q+6.*U);
        const double Flare=ChaseAt(Band,Q);
        const double Crest=Height[Cut]*Rise[Band]*Fold*(.84+.25*Flare+.057*FMath::Sin(16.*Q+Band));
        const double Tooling=(Cut==2||Cut==9)?.039*Flare*FMath::Sin(68.*Q+5.*U):.0;
        const double Roll=.4*Bell(Q,.24)+.19*Bell(Q-.92,.165);
        const double Score=Cut==5?.059:(Cut==6?-.044:(Cut==7?-.021:0.));
        const double LipDepth=FMath::Min(Q,1.-Q)*Rows;
        const double Bead=.056*Bell(LipDepth-1.,.58)-.044*Bell(LipDepth-2.,.52);
        return .265+Roll+Crest+1.23*Score*Flare+Bead+Tooling;
    };
    auto Grid=[&](int N,int M,int Winding,auto Sample)
    {
        const int Base=Metal.Positions.Num(),Step=M+1;
        for(int I=0;I<=N;++I)for(int J=0;J<=M;++J)
        {
            Sample(I,J);
            if(!I||!J)continue;
            const int K=Base+I*Step+J;
            if(Winding>0)Metal.Join(K,Step);
            else Metal.Faces.Append({K-Step-1,K,K-Step,K-Step-1,K-1,K});
        }
        // Differentiate the final deformed surface, including the changing
        // width of the channels. Reverse both winding and normals on the right.
        for(int I=0;I<=N;++I)for(int J=0;J<=M;++J)
        {
            const int K=Base+I*Step+J;
            const V Along=Metal.Positions[I<N?K+Step:K]-Metal.Positions[I?K-Step:K];
            const V Across=Metal.Positions[J<M?K+1:K]-Metal.Positions[J?K-1:K];
            Metal.Normals[K]=V::CrossProduct(Along,Across).GetSafeNormal()*Winding;
        }
        return Base;
    };
    const int Top=Grid(Rows,Width,Side,[&](int I,int J)
    {
        const double Q=double(I)/Rows;
        const auto [Band,Cut]=SectionAt(J);
        const double U=Track(Band,Cut,Q);
        const double H=ReliefAt(Band,Cut,Q,U);
        const double Tool=FMath::Sin(47.*Q+16.*U)*FMath::Cos(12.*Q-31.*U);
        const double Roll=.5+.5*FMath::Sin(13.*Q-4.*U);
        const double Mirror=Band==3?1.:(Band==5?.98:(Band==1?.68:(Band==4?.84:.58)));
        const double Face=Band==3&&(Cut==8||Cut==9)?.46:0.;
        const bool Rim=I==1||I==Rows-1;
        const bool Recess=I==2||I==Rows-2;
        const double Line=Cut==5?ChaseAt(Band,Q):0.;
        const double Edge=Cut==2?.31*Bell(Q-.45,.26):0.;
        const double Polish=FMath::Min(1.,Lustre[Cut]*Mirror+Face+.94*Line+Edge);
        const float Buff=Rim?.96f:float(Recess?.35*Polish:Polish);
        const double Hot=FMath::Square(.5+.5*FMath::Sin(16.*Q-4.*U+.65*Band));
        const double Tint=.54+.21*Roll+.21*FMath::Sin(6.*U-5.*Q);
        const float Warm=Rim?.27f:float(Cut==5?(Band%2?.14:.88):Tint);
        const C Foil=Gold*Warm+Silver*(1.f-Warm);
        const float Patina=float(.23+.15*Roll+.08*Tool);
        const C Base=Bronze*Patina+Oxide*(1.f-Patina);
        const C Tone=Base*(1.f-Buff)+Foil*Buff;
        // Let M_Jade reflect the sky across the bright shoulder. Keep
        // the adjacent cut dark so the gold wire reads in silhouette.
        const double ReturnLight=(.147+.168*Mirror+.289*Hot+.144*Line)*Buff*Buff;
        Metal.Add(Skin(Q,U,H),V::ZeroVector,Tone,P(.938+.057*Buff,.204-.09*Buff+.016*Tool),
                  P(ReturnLight,1.+.18*Buff));
    });
    const int Back=Grid(Rows,Width,-Side,[&](int I,int J)
    {
        const double Q=double(I)/Rows;
        const auto [Band,Cut]=SectionAt(J);
        Metal.Add(Skin(Q,Track(Band,Cut,Q),0.),V::ZeroVector,Oxide,P(.78,.32),P(0,1.));
    });
    // Exact shared sample positions on both sides of each turned edge.
    for(int Edge=0;Edge<4;++Edge)
    {
        const bool End=Edge<2;
        const int Start=Edge==1?Rows*(Width+1):(Edge==3?Width:0);
        const int Sign=Edge==1||Edge==2?-1:1;
        Grid(7,End?Width:Rows,Side*Sign,[&](int I,int J)
        {
            constexpr double Cut[]={0.,.074,.167,.242,.335,.425,.61,1.};
            const int K=Start+J*(End?1:Width+1);
            const V A=Metal.Positions[Top+K],B=Metal.Positions[Back+K];
            const C Tint=I==1?Silver:(I==2?Electrum:(I==4?Gold:(I==5?Bronze:Oxide)));
            const bool Bright=I==1||I==2||I==4;
            Metal.Add(A+(B-A)*Cut[I],V::ZeroVector,Tint,P(.97,Bright?.15:.213),
                      P(I==1?.27:(I==4?.18:.016),1.));
        });
    }

    // Raised returns are chased into the casting. Work in developed cm,
    // map every bevel sample back around the arm and bury the roots inside
    // the shell. A fold never spans a hollow as a straight chord.
    auto Return=[&](P A,P B,P D,P E,double W,double H,C Foil)
    {
        constexpr double Across[]={-1.,-.91,-.76,-.64,-.51,-.39,-.18,.18,.46,.74,.92,1.};
        constexpr double HeightAt[]={0.,.49,.77,.78,.62,.56,.67,.91,1.,.96,.68,0.};
        constexpr double Polish[]={0.,.14,.91,.72,.07,.02,.08,.23,.93,1.,.34,0.};
        constexpr int Steps=44;
        Grid(Steps,11,Side,[&](int I,int J)
        {
            const double T=double(I)/Steps;
            const P Ctr=Curve(A,B,D,E,T);
            const P Tangent=(B-A)*FMath::Square(1.-T)+(D-B)*(2.*T*(1.-T))+(E-D)*T*T;
            const P Forward=P(Tangent.X*27.98,Tangent.Y*5.2).GetSafeNormal();
            const double Along=FMath::Max(.001,FMath::Sin(UE_DOUBLE_PI*T));
            const double SpanAt=W*FMath::Pow(Along,.72)*Across[J];
            const double S=Ctr.X-Forward.Y*SpanAt/27.98;
            const double AngleAt=Ctr.Y+Forward.X*SpanAt/5.2;
            const double Peak=H*FMath::Pow(Along,.49)*HeightAt[J];
            const double Flash=FMath::Square(.5+.5*FMath::Cos(12.*T+1.9*AngleAt));
            const float GoldLeaf=float(Polish[J]);
            const C Tone=Oxide*(1.f-GoldLeaf)+Foil*GoldLeaf;
            Metal.Add(At(S,AngleAt,.155+Peak),V::ZeroVector,Tone,
                      P(.965,.205-.055*GoldLeaf),P((.235+.22*Flash)*GoldLeaf*GoldLeaf,1.+.11*GoldLeaf));
        });
    };
    Return({.937,-.45},{.762,-1.38},{.586,-.19},{.763,-.19},.69,1.48,Electrum);
    Return({.692,-.81},{.522,.12},{.520,-1.47},{.277,-1.10},.68,1.64,Silver);
    Return({.413,-1.32},{.165,-1.91},{.088,-.55},{.246,-.81},.71,1.69,Gold);
    Return({.378,-1.65},{.219,-2.16},{.111,-1.88},{.021,-2.13},.54,1.38,Electrum);
    Return({.405,.22},{.176,-.79},{.124,.71},{.047,-.09},.47,1.53,Electrum);

    // Narrow counterturns in the two hollows, inside the wrist and
    // above the elbow scroll. Their tips disappear beneath the next fold.
    Return({.388,-.49},{.222,-.21},{.186,-1.05},{.075,-.69},.285,1.08,Electrum);
    Return({.89,-.06},{.736,-.71},{.657,.20},{.743,.062},.267,1.15,Gold);

    // Rolled edges within the valleys. Q follows the length of the
    // casting, Y counts waves. A fractional Y stays on the same broad
    // face even where its width changes abruptly. Use the triangles of
    // the actual casting, with the same diagonal as Sheet::Join.
    auto Inlay=[&](P A,P B,P D,P E,double W,double H,C Foil,int Steps)
    {
        constexpr double Cut[]={-1.,-.78,-.59,-.34,-.13,.14,.59,.79,1.};
        constexpr double Lift[]={-.063,.21,.56,.47,.31,.71,1.,.51,-.063};
        constexpr double Shine[]={.02,.08,.73,.11,.015,.37,1.,.66,.018};
        Grid(Steps,8,Side,[&](int I,int J)
        {
            const double T=double(I)/Steps;
            const P Ctr=Curve(A,B,D,E,T);
            const P Tangent=(B-A)*FMath::Square(1.-T)+(D-B)*(2.*T*(1.-T))+(E-D)*T*T;
            const P F=P(Tangent.X*27.98,Tangent.Y*2.7).GetSafeNormal();
            const double Flame=FMath::Max(.0001,FMath::Sin(UE_DOUBLE_PI*T));
            const double Press=FMath::Pow(Flame,.67)*(.67+.53*T);
            const double Delta=W*Press*Cut[J];
            const double X=FMath::Clamp(Ctr.X-F.Y*Delta/27.98,0.,1.)*Rows;
            const double Y=FMath::Clamp(Ctr.Y+F.X*Delta/2.7,.0,double(Flutes));
            const int Band=FMath::Min(Flutes-1,int(Y));
            const double Column=StartAt[Band]+(Y-Band)*(StartAt[Band+1]-StartAt[Band]);
            const int Row=FMath::Min(Rows-1,int(X)),Index=FMath::Min(Width-1,int(Column));
            const int K=Top+Row*(Width+1)+Index;
            const double U=X-Row,V0=Column-Index;
            const V P0=Metal.Positions[K],P1=Metal.Positions[K+Width+2];
            const V Pt=U>V0?P0*(1.-U)+Metal.Positions[K+Width+1]*(U-V0)+P1*V0:
                            P0*(1.-V0)+Metal.Positions[K+1]*(V0-U)+P1*U;
            const V Offset=Pt-(Elbow+Axis*V::DotProduct(Axis,Pt-Elbow));
            const double Camber=H*FMath::Sqrt(Press)*Lift[J]-.019-.042*(1.-Flame);
            const double Flash=FMath::Square(.5+.5*FMath::Cos(T*8.15+1.79*Y));
            const float Polish=float(Shine[J]);
            const C Tone=Oxide*(1.f-Polish)+Foil*Polish;
            Metal.Add(Pt+Offset.GetSafeNormal()*Camber,V::ZeroVector,Tone,
                      P(.965,.221-.108*Polish),P((.26+.32*Flash)*Polish*Polish,1.09));
        });
    };
    // Broken crest under the elbow hook. The two leaves meet at the
    // heel and turn in opposite directions, leaving a dark pocket.
    Inlay({.324,3.54},{.205,3.38},{.068,2.51},{.163,2.28},.281,.325,Electrum,39);
    Inlay({.167,2.28},{.217,2.13},{.254,2.62},{.176,2.64},.191,.191,Gold,23);
    Inlay({.055,3.71},{.232,3.93},{.157,3.16},{.266,3.24},.264,.288,Silver,31);
    Inlay({.061,4.71},{.168,4.47},{.152,4.07},{.272,4.23},.267,.32,Gold,27);
    Inlay({.104,5.63},{.202,5.34},{.143,4.8},{.289,4.49},.303,.282,Electrum,32);
    // Offset flares inside the opposite elbow. In the prayer pose this
    // is the surface just below the skin of the lower forearm.
    Inlay({.026,.51},{.172,.38},{.093,1.53},{.27,1.35},.376,.35,Gold,36);
    Inlay({.351,1.48},{.094,1.67},{.223,.43},{.292,.73},.255,.27,Electrum,38);
    Inlay({.183,6.42},{.312,6.83},{.24,7.77},{.427,7.44},.325,.36,Gold,37);
    Inlay({.223,6.26},{.497,6.41},{.35,7.46},{.329,6.9},.243,.244,Silver,35);
    // Little barbs reveal the direction of the chisel inside the
    // deepest channel. Break their spacing toward the high fold.
    for(int I=0;I<4;++I)
    {
        const double X=.316+.031*I+.002*I*I;
        const double Y=3.19-.061*I;
        Inlay({X,Y},{X-.016,Y-.25},{X+.033,Y-.31},{X+.026,Y-.63},
              .167-.014*I,.172-.013*I,I==2?Electrum:Gold,13);
    }
    // A band of silver turns back on itself short of the wrist. The
    // adjacent pair of narrow spurs taper away before the folded edge.
    Inlay({.474,4.16},{.62,4.58},{.503,5.58},{.651,5.28},.419,.387,Electrum,41);
    Inlay({.659,5.27},{.748,4.91},{.561,4.67},{.636,5.09},.212,.215,Gold,26);
    Inlay({.683,3.51},{.805,4.41},{.782,3.08},{.941,3.22},.219,.292,Gold,35);
    Inlay({.635,5.71},{.807,5.46},{.688,4.44},{.946,4.48},.289,.35,Silver,41);
    Inlay({.461,1.42},{.597,.54},{.698,1.65},{.59,1.26},.218,.258,Gold,32);
    Inlay({.531,6.35},{.728,7.53},{.769,6.36},{.91,6.43},.305,.309,Electrum,41);
    Inlay({.669,7.32},{.742,7.54},{.772,6.74},{.854,6.92},.174,.241,Gold,26);

    // Interrupted hot reflections only at the two turns of the high ridge.
    for(int I=0;I<2;++I)
    {
        auto Glint=[&](double T)
        {
            const double Q=(I?.657:.075)+T*(I?.167:.143);
            const double U=Track(3,10,Q);
            return Skin(Q,U,ReliefAt(3,10,Q,U)+.035);
        };
        Lights.Brush(Glint,.071,Electrum,.45,20,Radial(I?-1.27:-.94));
    }
}
