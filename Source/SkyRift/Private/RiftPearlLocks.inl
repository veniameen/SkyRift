// Inside FSilk. The light form shares the eye-plane origin and five wind
// pivots of the dark groom. The crown and the outer fall overlap behind the
// occiput. Even the innermost courses are individual hairs, via Comb/Grow.
// Stations are in cm, from the roots to the tip. Interpolate through each
// one using the same tangent on either side, including at the shoulder.
static V PearlPath(double T,V A,V B,V D,V E,V G,V H)
{
    const double S=T*5.;
    const V AB=(D-A)/6.,BD=(E-B)/6.,DE=(G-D)/6.,EG=(H-E)/6.;
    if(S<1.)return Curve(A,A+(B-A)/3.,B-AB,B,S);
    if(S<2.)return Curve(B,B+AB,D-BD,D,S-1.);
    if(S<3.)return Curve(D,D+BD,E-DE,E,S-2.);
    if(S<4.)return Curve(E,E+DE,G-EG,G,S-3.);
    return Curve(G,G+EG,H-(H-G)/3.,H,S-4.);
}

static double PearlLine(double X)
{
    const double U=FMath::Abs(X)/5.94;
    return 5.03+.69*FMath::Sin(U*4.67)-.53*U*U*U
        +.047*FMath::Sin(13.4*X)+.076*FMath::Sin(3.43*X);
}

void PearlCrown()
{
    for(int Sign:{-1,1})
    {
        auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
        auto Radial=[&](double U,double T){
            const double Phi=U*1.51,Arc=3.71*T;
            return Pt(FMath::Sin(Phi),FMath::Cos(Phi)*FMath::Cos(Arc),FMath::Cos(Phi)*FMath::Sin(Arc));
        };
        auto Dome=[&](double U,double T){
            const double X=5.94*U,Z=PearlLine(X);
            const double R=FMath::Sin(1.48*U),H=FMath::Cos(1.48*U);
            return PearlPath(T,
                Pt(X,Relief(false,X,Z)-.27,Z+.42),
                Pt(7.43*R,8.94-5.8*R*R,4.18+4.94*H),
                Pt(9.04*R,1.44-1.42*R,2.21+9.64*H),
                Pt(9.19*R,-8.65+3.89*R*R,.21+8.84*H),
                Pt(9.38*R,-13.21+4.37*R*R,-5.61+5.26*H),
                Pt(10.51*R,-16.13+4.93*R*R,-14.91+1.16*H+2.55*FMath::Sin(9.31*U)));
        };
        auto Bed=[&](double K,double T){return Dome(K*1.08-.063,T);};
        Comb(Bed,Radial,37021+Sign,238,28,2.7,24,.29);

        // A short inner course emerges across the part, then rolls away
        // under the moving temple locks. Both banks overlap at the roots.
        auto Part=[&](double K,double T){
            const double X=K*3.47-.71+.09*Sign;
            const double Z=PearlLine(X)-.21+.047*FMath::Sin(20.*X+.81*Sign);
            const double Y=Relief(false,X,Z);
            const double Lift=FMath::Sin(K*UE_DOUBLE_PI);
            return PearlPath(T,
                Pt(X,Y-.41,Z-.04),
                Pt(X+.11+.32*K,Y+.26-.17*K,Z+1.34+.23*Lift),
                Pt(.42+3.23*K,10.91-1.48*K,8.44+.44*Lift),
                Pt(1.64+3.23*K,10.11-2.36*K,9.46-.61*K),
                Pt(3.41+2.23*K,7.85-3.09*K,9.62-.53*K),
                Pt(6.41+1.14*K,1.31-2.13*K,6.45-.67*K));
        };
        auto Arch=[&](double U,double T){return Pt(.18+.43*U,1.-1.19*T,.15+T);};
        Comb(Part,Arch,37171+Sign,79,22,.55,7,.21);

        // The middle of each side passes underneath the other. Keep these
        // roots stationary while the longer sections lift and spread.
        auto Rear=[&](double U,double T){return Pt(.71*U,-1.,.62-1.01*T);};
        auto Lining=[&](double K,double T){
            const double U=1.36*K-.36,S=U*U,W=FMath::Sin(14.1*U+Sign*.71);
            return PearlPath(T,
                Pt(6.11*U,-3.61,8.35-4.1*S),Pt(7.01*U,-10.65+2.55*S,5.86-3.73*S),
                Pt(8.67*U-.44,-13.93+3.41*S,.47-2.26*S),
                Pt(9.82*U-.36,-16.21+3.46*S,-7.28+W*.73),
                Pt(11.77*U+1.15,-19.2+2.67*S,-14.7+1.52*W),
                Pt(14.8*U+1.21,-25.1+2.36*W,-36.86+3.75*W));
        };
        Comb(Lining,Rear,37111+Sign,192,22,1.72,12,.53);
        for(int I=0;I<14;++I)
        {
            const double Mid=(I+.5)/14.,Phase=2.39996*I+.86*Sign;
            auto Sweep=[&](double K,double T){
                const double Lift=FMath::Sin(UE_DOUBLE_PI*T);
                const double U=Mid+(K-.5)*.11+.019*Lift*FMath::Sin(Phase+7.*T);
                const double Swell=.21+.38*FMath::Sin(UE_DOUBLE_PI*K)+.18*FMath::Cos(Phase+5.3*T);
                const V Base=Dome(U,T);
                // Comb the front across the part, then down into the nape.
                const double Turn=rift::sstep(.28f,.04f,float(T));
                const double Tail=rift::sstep(.49f,1.f,float(T));
                return Base+Pt(-.67*U*Turn,-Turn*(.53+.47*U),Turn*(.45+.23*U))
                    +Radial(U,T)*(Swell*Lift)+Pt(1.34*FMath::Sin(Phase),-.91,-3.84)*Tail;
            };
            auto Axis=[&](double,double T){return Radial(Mid,T);};
            Comb(Sweep,Axis,37221+I*3+Sign,12,27,.36,8,.35);
        }
    }
}

void PearlTemple(int Sign,bool RootLayer)
{
    FrameSide=Sign;
    auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
    auto Front=[&](double K,double T){return Pt(.19+.62*K,1.-.55*T,.37-.67*T);};
    const double Left=Sign<0?1.:0.;
    // Continue the part over the brow in one family. Side roots start
    // further back than centre roots, with no row ending across the arch.
    auto Parted=[&](double U,double T){
        const double X=4.97*U-.075-.121*Sign;
        const double Z=PearlLine(X)-.23+.065*FMath::Sin(38.1*U+Sign);
        const double Y=Relief(false,X,Z);
        const double Arc=FMath::Sin(U*UE_DOUBLE_PI);
        return PearlPath(T,
            Pt(X,Y-.24,Z),Pt(X+.33+.68*U,Y+.44-.26*U,Z+1.67-.56*U),
            Pt(2.29+4.18*U,10.67-4.11*U*U,8.43-1.79*U-.19*Left+.32*Arc),
            Pt(4.73+3.12*U,10.96-6.02*U,5.98-1.13*U),
            Pt(6.51+2.38*U,9.37-6.91*U,.78-.87*U),
            Pt(8.33+5.83*U,4.11-9.83*U,-11.6+.74*Arc));
    };
    auto Roots=[&](double K,double T){
        const double U=K*1.083-.081;
        return Parted(U,T)-Front(K,T)*(.16+.27*FMath::Sin(T*UE_DOUBLE_PI));
    };
    if(RootLayer)Comb(Roots,Front,37601+Sign,175,25,1.2,32,.16);
    for(int I=0;RootLayer&&I<12;++I)
    {
        const double Lane=(I+.5)/12.,Phi=2.39996*I+.41*Sign;
        auto Bridge=[&](double K,double T){
            const double U=Lane+.109*(K-.5);
            const double Bow=FMath::Sin(T*UE_DOUBLE_PI);
            const double CombHeight=.14*FMath::Sin(Phi+4.43*T);
            return Parted(U,T)+Pt(.037*FMath::Sin(Phi),.18*FMath::Sin(UE_DOUBLE_PI*K),CombHeight)*Bow;
        };
        Comb(Bridge,Front,37431+I*3+Sign,12,30,.31,6,.10);
    }
    FRandomStream Loose(37629+Sign);
    for(int I=0;I<371;++I)
    {
        const double U=Loose.FRandRange(-.01f,.926f);
        const double Reach=Loose.FRandRange(.15f,.47f);
        const double Height=Loose.FRandRange(-.19f,.04f);
        const double Angle=Loose.FRandRange(-.09f,.09f);
        auto Down=[&](double,double T){
            return Parted(U,Reach*T)+Pt(Angle,.05,Height)*(1.-T*T)-Front(U,T)*(.52*rift::sstep(.22f,.98f,float(T)));
        };
        if(RootLayer)Comb(Down,Front,37711+I*3+Sign,1,10,.01,0,0.);
    }
    if(RootLayer){FrameSide=0;return;}
    // A slim lock is left at the cheek. The broad opposite bank turns
    // outward before the ear and catches the wind high above the shoulder.
    auto Curtain=[&](double U,double T){
        const double S=U*U,Wave=FMath::Sin(U*4.3);
        const double Early=(1.-Left)*(1.01-.49*U);
        const double Mid=rift::sstep(.62f,.04f,float(U));
        return PearlPath(T,
            Pt(.11+.61*U-.119*Sign,9.52-6.08*U,5.75+5.23*U),
            Pt(1.45+2.16*U,11.71-4.66*U,9.09+3.13*U-.17*Left+.31*Wave),
            Pt(3.66+4.15*U+.17*Left,12.41-5.47*U,6.11+2.17*U+.28*Wave),
            Pt(5.73+4.82*U+.21*Early,11.72-6.98*U,-.71+1.66*U+.34*Wave),
            Pt(6.82+7.82*U+2.42*Early,10.18-6.84*U,-8.16+2.55*U+2.11*Early+.61*Wave),
            Pt(15.79+15.03*U+4.61*Early,1.75-8.74*U-6.69*S,
               -20.71+8.72*U+6.03*Early-.67*Wave))
            +Pt(.31*Wave,.19*Mid,.21*Wave)*FMath::Sin(UE_DOUBLE_PI*T);
    };
    auto Base=[&](double K,double T){return Curtain(.013+.974*K,T)-Front(K,T)*.59;};
    Comb(Base,Front,38931+Sign,152,28,2.11,24,.31);
    // Fine overlaid arcs bridge the shaded roots and the outer fall.
    // The part remains narrow even under a steep upshot. Each hair leaves
    // the root bed separately and disappears beneath a longer lock.
    for(int I=0;I<16;I++)
    {
        const double Course=(I+.5)/16.,Phi=I*2.39996+.51*Sign;
        auto Feather=[&](double K,double T){
            const double U=Course+.123*(K-.5);
            const double X=3.12*U-.27-.051*Sign;
            const double Z=PearlLine(X)-.29+.092*FMath::Sin(U*54.1+Phi);
            const double Y=Relief(false,X,Z);
            const double F=FMath::Sin(K*UE_DOUBLE_PI);
            const double H=UE_DOUBLE_PI*T;
            const V Pn=PearlPath(T,Pt(X,Y-.34,Z),
                Pt(X+.39+.53*U,Y+.33-.41*U,Z+1.21-.56*U),
                Pt(1.31+3.02*U,11.67-1.59*U,8.71-1.75*U+.71*FMath::Cos(1.59*U)),
                Pt(2.81+2.15*U,12.41-1.43*U,7.59-1.71*U),
                Pt(4.10+1.73*U,12.12-2.14*U,4.35-1.81*U),
                Pt(5.96+1.37*U,9.83-2.29*U,.16-1.61*U));
            return Pn+Pt(.108*FMath::Sin(Phi+H),.17*F+.16*FMath::Cos(Phi),.147*F)*
                FMath::Sin(H);
        };
        Comb(Feather,Front,37853+I*3+Sign,9,26,.17,3,.143);
    }
    for(int I=0;I<13;++I)
    {
        const double M=(I+.5)/13.,Phase=I*2.39996+.87*Sign;
        const double Curl=FMath::Sin(Phase),D=FMath::Cos(Phase);
        auto Tress=[&](double K,double T){
            const double S=FMath::Sin(UE_DOUBLE_PI*T);
            const double Tip=rift::sstep(.52f,1.f,float(T));
            const double U=M+(K-.5)*.099*(1.-.96*Tip)+.009*S*FMath::Sin(Phase+8.53*T);
            const double Roll=.28*FMath::Sin(UE_DOUBLE_PI*K)+.174*FMath::Sin(5.73*T+Phase);
            return Curtain(U,T)+Front(U,T)*(S*Roll)
                   +Pt(.18*Curl,.22*D,.25*Curl)*S+Pt(1.21*D,1.21*Curl,2.41*D)*Tip;
        };
        Comb(Tress,Front,39001+I*3+Sign,25,32,.49,12,.31);
        for(int J=0;J<10;++J)
        {
            const double Lane=Loose.FRandRange(.01f,.99f),Offset=Loose.FRandRange(-.32f,.39f);
            const double Length=Loose.FRandRange(.84f,1.f);
            auto Single=[&](double,double T){
                return Tress(Lane,T*Length)+Pt(Offset,.48+.19*D,Offset*.43)*FMath::Sin(UE_DOUBLE_PI*T);
            };
            Comb(Single,Front,39101+I*32+J*3+Sign,1,27,.01,0,0.,0.,StrandFinish::Edge);
        }
    }
    // Split the narrow lock into loose guard hairs at the screen-left temple.
    // They turn toward the cheek without a common horizontal cut-off.
    for(int I=0;I<(Sign<0?54:15);++I)
    {
        const double U=Loose.FRandRange(.015f,.187f),Phase=I*2.39996;
        const double Reach=Loose.FRandRange(.619f,.925f);
        const double Drag=Loose.FRandRange(.75f,1.34f);
        auto Guard=[&](double,double T){
            const double Q=.27+(Reach-.27)*T;
            const double Wave=FMath::Sin(UE_DOUBLE_PI*T);
            const double Lift=rift::sstep(.29f,.59f,float(Q));
            return Curtain(U,Q)+Pt(-Drag*Lift+.26*FMath::Sin(Phase+7.*T)*Wave,
                -.93+1.32*Wave+.62*Lift,-.17*T+.38*Wave*FMath::Cos(Phase));
        };
        Comb(Guard,Front,39381+I*3+Sign,1,24,.01,0,0.,0.,StrandFinish::Edge);
    }
    // Cover the ear in long layers, then let the outer filaments blow out
    // into the negative space above the shoulder.
    for(int I=0;I<11;++I)
    {
        const double M=(I+.5)/11.,Phase=2.39996*I+Sign*.57;
        const double Rise=FMath::Sin(Phase),Drag=FMath::Cos(Phase);
        auto Wing=[&](double K,double T){
            const double Tip=rift::sstep(.55f,1.f,float(T));
            const double U=M+(K-.5)*.167*(1.-.95*Tip);
            const double Fan=FMath::Sin(UE_DOUBLE_PI*K)*FMath::Sin(UE_DOUBLE_PI*T);
            return PearlPath(T,Pt(3.46+U,6.3-7.*U,7.8+1.8*U),
                Pt(7.7+1.72*U,7.44-10.51*U,5.44+2.38*U),
                Pt(8.42+1.54*U,7.53-12.14*U,.61+1.59*U),
                Pt(9.31+3.41*U,6.43-13.42*U,-4.73+2.19*U+.71*Rise),
                Pt(13.71+6.84*U+.93*Drag,1.98-15.21*U,-9.61+3.16*U+.94*Rise),
                Pt(21.86+8.48*U+2.21*Drag,-5.11-18.34*U,-17.16+7.61*U+1.89*Rise))
                +Pt(.42,.33,.13)*Fan+Pt(.34,.28,.59)*(T*FMath::Sin(8.91*T+Phase));
        };
        auto Side=[&](double,double T){return Pt(.96,.56-M,.46-.41*T);};
        Comb(Wing,Side,39591+I*3+Sign,17,27,.56,11,.59);
    }
    // A continuous course between the cheek and the loose fan hides the
    // underside of the ear. The ends trail below the collar at every turn.
    auto Mantle=[&](double K,double T){
        const double U=K-.5,Drape=FMath::Sin(5.76*K+1.14*Sign);
        return PearlPath(T,
            Pt(4.7+2.3*U,5.91-3.*U,6.17),
            Pt(7.73+2.66*U,7.66-4.48*U,2.1),
            Pt(8.07+3.86*U,5.97-7.11*U,-4.87),
            Pt(9.67+7.31*U,.42-9.27*U,-10.85+.52*Drape),
            Pt(14.03+12.52*U,-12.41-15.81*U,-19.28+1.35*Drape),
            Pt(18.46+16.38*U,-27.18-12.71*U,-34.31+2.43*Drape))
            +Pt(.31,.28,.13)*FMath::Sin(11.31*K+7.46*T);
    };
    Comb(Mantle,Front,39641+Sign,203,28,2.15,12,.57);

    // Two small open arcs interrupt the upper silhouette. Each has
    // progressively shorter side fibres instead of a transverse cut.
    for(int I=0;I<7;++I)
    {
        const double M=(I+.5)/7.,Phase=2.39996*I+.72*Sign;
        const double Drag=FMath::Cos(Phase),Lift=FMath::Sin(Phase);
        auto Wisp=[&](double K,double T){
            const double Width=(K-.5)*(1.02-.91*rift::sstep(.36f,.91f,float(T)));
            const double U=M+Width*.12;
            const double Tip=rift::sstep(.47f,.99f,float(T));
            const double Time=T*(.995-.075*FMath::Abs(K-.5));
            return PearlPath(Time,Pt(.61+U,7.15,7.22+1.84*U),
                Pt(3.47+1.94*U,11.76-4.77*U,7.78+.83*U),
                Pt(6.11+2.76*U,11.72-6.12*U,3.54+.81*U),
                Pt(8.49+2.45*U,10.6-7.26*U,-1.43+.64*Lift),
                Pt(11.5+3.53*U,8.17-8.99*U,-4.31+.85*Lift-1.42*Left),
                Pt(14.26+5.88*U+1.08*Drag,4.91-8.81*U,-7.39+1.46*Lift-2.21*Left))
                +Pt(Width*.54,Width*.31,Width)*FMath::Sin(T*UE_DOUBLE_PI)
                +Pt(.94*Drag,.31,1.26*Lift)*Tip;
        };
        Comb(Wisp,Front,39671+I*3+Sign,7,28,.19,4,.18);
    }
    if(Sign<0)
    {
        for(int I=0;I<26;++I)
        {
            const double U=Loose.FRandRange(-.16f,.34f);
            const double H=Loose.FRandRange(-1.32f,1.31f);
            auto Lash=[&](double,double T){
                return Curve(Pt(2.98+U,7.23,9.12),
                    Pt(3.66+U,13.82,7.48),Pt(4.09+1.04*U,13.93,3.9),
                    Pt(3.67+U,13.81,-1.40+H),T);
            };
            Comb(Lash,Front,39813+I,1,21,.01,0,0.,0.,StrandFinish::Edge);
        }
        // The narrow curl turns back in front of the neck. Bring its tip
        // clear of the collar, keeping the cheek mark visible behind it.
        for(int I=0;I<6;++I)
        {
            const double Lane=I*.136,Angle=I*1.72;
            auto Ringlet=[&](double K,double T){
                const double Width=(K-.5)*(.87-.827*rift::sstep(.46f,.96f,float(T)));
                const double Slim=1.-.86*rift::sstep(.58f,.92f,float(T));
                const double Offset=Width+Lane*Slim;
                return PearlPath(T,Pt(2.91+Offset,8.9,8.71),
                    Pt(4.86+Offset,12.07,3.56),Pt(5.69+Offset,12.51,-3.28),
                    Pt(5.01+Offset,11.50,-8.22),
                    Pt(3.9+Offset,11.18,-11.97+Lane),
                    Pt(5.77+Width+.37*Lane,11.89,-17.73+1.21*FMath::Sin(Angle)))
                    +Pt(.22,.15,.23)*(T*FMath::Sin(8.93*T+Angle));
            };
            Comb(Ringlet,Front,39701+I,15,32,.23,5,.25);
        }
    }
    else
    {
        // A handful of strands leave the faster outside wave at eye level.
        for(int I=0;I<7;++I)
        {
            const double Lane=I*.083,Angle=I*2.39;
            auto Streamer=[&](double K,double T){
                const double Width=(K-.5)*(.8-.77*rift::sstep(.48f,.95f,float(T)))+Lane;
                const double Rise=FMath::Sin(Angle);
                return PearlPath(T,Pt(3.43+Width,8.11,9.23),
                    Pt(4.19+Width,11.99,4.83),Pt(5.63+Width,12.83,.24),
                    Pt(8.47+Width,11.77,-4.37+.59*Rise),
                    Pt(13.94+Width,9.64,-6.84+.81*Rise),
                    Pt(22.7+3.11*FMath::Cos(Angle),2.56,-8.62+1.48*Rise));
            };
            Comb(Streamer,Front,39981+I,10,31,.29,5,.19);
        }
    }
}

void PearlFall(int Sign)
{
    TrainSide=Sign;
    auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
    auto Rear=[&](double U,double T){return Pt(U*.57,-1.,.74-1.11*T);};
    // Broad inner fall behind the neck. The outer third of each side
    // lifts clear of the shoulder before the pull of gravity takes over.
    auto Fall=[&](double U,double T){
        const double S=U*U,W=FMath::Sin(U*6.84+Sign*1.11);
        const double Drift=FMath::Sin(7.43*T+1.91*U);
        return PearlPath(T,
            Pt(6.11*U,-1.16,9.34-4.87*S),
            Pt(9.24*U,-10.65+4.32*S,4.51-4.16*S),
            Pt(12.24*U-.28,-14.53+4.81*S,-7.07+.74*W),
            Pt(22.48*U+1.31,-21.76+7.86*S,-19.77+6.53*S+1.57*W),
            Pt(34.15*U+2.06,-29.42+8.81*S,-37.42+17.27*S+2.39*W),
            Pt(23.41*U+3.46,-42.71+7.37*S,-64.71+23.93*S+3.92*W))
            +V(2.03,-.74,.81)*(Drift*T);
    };
    auto Under=[&](double K,double T){return Fall(1.31*K-.34,T*.88);};
    Comb(Under,Rear,40171+Sign,258,28,2.4,14,.81);
    // Two loosely interleaved layers. Broad curved families carry the
    // highlights through the wave. Give each its own phase and split tips.
    for(int Layer=0;Layer<2;++Layer)for(int I=0;I<14;++I)
    {
        const double M=(I+.5)/14.-.046*Layer;
        const double Phase=2.39996*I+1.94*Layer+.56*Sign;
        const double Bend=FMath::Sin(Phase),Reach=.91+.083*FMath::Cos(Phase);
        auto Lock=[&](double K,double T){
            const double Width=.126-.117*rift::sstep(.51f,1.f,float(T));
            const double U=M+Width*(K-.5);
            const double Roll=FMath::Sin(UE_DOUBLE_PI*K),Arc=FMath::Sin(UE_DOUBLE_PI*T);
            const double Wave=FMath::Sin(10.9*T+Phase);
            const double Turn=rift::sstep(.19f,.56f,float(T));
            const double Split=rift::sstep(.4f,.91f,float(T));
            return Fall(U,T*Reach)+Pt(.54,Layer?-1.:.53,.39)*(Roll*Arc)
                +Pt(.92*Wave,-1.54*Layer+.48*Bend,.47*Bend)*Arc
                +Pt(2.77*Wave,1.58*FMath::Cos(Phase+11.7*T),1.63*Wave)*(Turn*(.3+.7*M))
                +Pt(2.42*Bend,-2.52*Layer,3.55*Bend)*Split;
        };
        auto Axis=[&](double,double T){return Pt(.46+.62*M,Layer?-1.:.67,.68-1.08*T);};
        Comb(Lock,Axis,40241+Layer*97+I*3+Sign,17,29,.56,9,.77);
    }

    // One uninterrupted surface from just behind the part to the trailing
    // ends. The old shorter crown and the denser nape stay inside it.
    auto Over=[&](double U,double T){
        const double S=U*U;
        const double Drift=FMath::Sin(9.82*T+.47*U);
        const V A=Pt(3.64*U,6.36-2.44*S,8.35-3.78*S);
        const double Arc=FMath::Sin(3.51*U);
        const double Fold=FMath::Sin(13.13*U+.71*Sign);
        const V B=Pt(6.42*U,.46-1.11*S,12.41-3.71*S+.93*Arc);
        const V D=Pt(9.05*U,-10.89+3.46*S,10.03-3.91*S+.27*Arc);
        const V E=Pt(10.47*U,-17.71+4.1*S+.54*Fold,.11-1.71*S)+V(-.43,0.,0.);
        const V G=Pt(13.73*U+.39,-24.94+4.78*S+.83*Fold,-10.1+1.32*S)+V(-1.49,.2,-.37)*Drift;
        const V H=Pt(24.11*U+2.01,-32.12+5.33*S,-23.88+6.13*S);
        const V End=Pt(32.76*U+1.26,-41.41+4.21*S,-44.71+17.52*S);
        if(T<.5)return PearlPath(1.2*T,A,B,D,E,G,H);
        return PearlPath(1.2*T-.2,B,D,E,G,H,End);
    };
    auto Surface=[&](double U,double T){
        const double Arc=2.06*rift::sstep(.04f,.59f,float(T));
        return Pt(.57*U,-FMath::Sin(Arc),FMath::Cos(Arc));
    };
    auto Underwaves=[&](double K,double T){
        const double U=1.13*K-.127;
        const double Wave=FMath::Sin(17.7*U+2.44*T+Sign*1.6);
        const double Tip=rift::sstep(.45f,.99f,float(T));
        return Over(U,T)+Surface(U,T)*(.27*Wave-.42)+Pt(.73*Wave,.57*Wave,.36*Wave)*Tip;
    };
    Comb(Underwaves,Surface,40491+Sign,251,34,2.1,17,.41);
    // A larger lock sweeps over the smaller ripples. Its root and top
    // tangent follow the full-length underlayer before it lifts away.
    for(int I=0;I<18;++I)
    {
        const double Phase=2.41*FMath::Sin(6.14*I/18.+.72*Sign)+.34*FMath::Sin(2.39996*I);
        const double M=(I+.44)/18.,Turn=FMath::Sin(Phase);
        const double Length=.95+.043*FMath::Cos(Phase);
        auto Cascade=[&](double K,double T){
            const double U=M+(K-.5)*(.098-.092*rift::sstep(.50f,.99f,float(T)));
            const double Roll=FMath::Sin(UE_DOUBLE_PI*K),Arc=FMath::Sin(UE_DOUBLE_PI*T);
            const double Shoulder=rift::sstep(.39f,.79f,float(T));
            const double Curl=FMath::Sin(13.1*T+Phase);
            return Over(U,T*Length)+Surface(U,T)*((.17+.28*Roll+.19*Turn)*Arc)
                +Pt(1.41*Curl+.55*Turn,-.89+.31*Turn,.82*Curl)*Shoulder
                +V(.48,.03,.16)*(FMath::Sin(8.84*T-.76)*Arc);
        };
        Comb(Cascade,Surface,40501+I*3+Sign,10,36,.29,5,.31);
        for(int J=0;J<6;++J)
        {
            const double Lane=(J+.45)/6.;
            auto Single=[&](double,double T){
                const double Lift=FMath::Sin(UE_DOUBLE_PI*T);
                return Cascade(Lane,T)+Pt(.57*FMath::Cos(J+T*9.3),-.61,.48*Turn)*Lift;
            };
            Comb(Single,Surface,40601+I*32+J*3+Sign,1,35,.01,0,0.,0.,StrandFinish::Edge);
        }
    }
    // Long asymmetric outer waves are independent of the closer nape.
    // Viewed from behind, one lock arcs across the part, while the other
    // drops beside the shoulder before curling back toward the spine.
    for(int I=0;I<12;++I)
    {
        const double Lane=(I+.5)/12.,Phase=2.39996*I+.64*Sign;
        const double StrandWidth=I<4?.094:.163;
        const double Lift=FMath::Sin(Phase),Reach=FMath::Cos(Phase);
        auto Breaker=[&](double K,double T){
            const double Narrow=rift::sstep(.48f,.97f,float(T));
            const double U=Lane+(K-.5)*StrandWidth*(1.-.94*Narrow);
            const double Wave=FMath::Sin(14.1*U);
            const double Roll=FMath::Sin(UE_DOUBLE_PI*T);
            const double Tip=rift::sstep(.59f,.99f,float(T));
            const double Bend=Sign>0?1.:0.;
            const double Start=.05+.49*U;
            const V A=Over(Start,.053);
            const V B=Over(Start,.184)+V(0.,-.23,-.27);
            const V D=Over(Start,.331)+V(0.,-1.13,-.07);
            const V E=Pt(.32+7.76*U-1.78*Bend,-20.47+.96*U,.39+.54*Wave);
            const V G=Pt(3.91+8.97*U+3.73*Bend,-28.26+1.39*U,-10.29+1.59*Wave);
            const V H=Pt(7.84+8.76*U+9.41*Bend,-38.81+1.89*U,-22.57+3.87*Bend+2.09*Wave);
            const V End=Pt(2.18+13.18*U+12.81*Bend,-46.54,-39.77+6.11*Wave);
            const V Main=T<.5?PearlPath(T*1.2,A,B,D,E,G,H):PearlPath(T*1.2-.2,B,D,E,G,H,End);
            return Main+Pt(.31*Lift,-.24*FMath::Sin(UE_DOUBLE_PI*K),.27*Reach)*Roll
                +Pt(1.51*Wave+.68*Lift,1.16*Reach,2.04*Lift)*Tip;
        };
        Comb(Breaker,Surface,41631+I*3+Sign,14,39,.32,6,.35);
    }
    // The top locks separate after the occiput. One folds back across
    // the fall and turns out at the shoulder. Its opposite number spins
    // a tighter S. Only the portion beyond the crown lifts into the wind.
    for(int I=0;I<5;++I)
    {
        const double U=(I+.5)*.2,Offset=U-.5;
        auto Scroll=[&](double K,double T){
            const double Band=(K-.5)*.29+Offset;
            const double Lane=(Sign>0?.51:.19)+.17*Band;
            const double Top=FMath::Sin(UE_DOUBLE_PI*K);
            const double Gap=FMath::Cos(1.42*I+.41*Sign);
            const V A=Over(Lane,.166);
            const V B=Over(Lane,.354)+Pt(.21,-1.0,.38);
            const V D=Pt((Sign>0?5.3:2.9)+Band*2.39,-21.89-.73*Top,-.24-.42*Band);
            const V E=Pt((Sign>0?3.13:10.47)+Band*3.09,-32.12-Top,-10.51+2.31*Band);
            const V G=Pt((Sign>0?14.61:8.04)+Band*4.51,-41.43-1.6*Top,-18.48+3.1*Band);
            const V H=Pt((Sign>0?11.31:21.65)+Band*2.11,-48.52,-32.41+4.93*Band);
            const double Turn=FMath::Sin(UE_DOUBLE_PI*T);
            return PearlPath(T,A,B,D,E,G,H)+Pt(.26*Gap,-1.07*Top+.38*Gap,.37*Gap)*Turn;
        };
        Comb(Scroll,Rear,42121+I*3+Sign,22,40,.43,7,.287);
    }
    // A loose wisp starts at the crown rather than halfway down a wave.
    // Its turnaround sits clear of the main fall, with a split trailing end.
    if(Sign>0)for(int I=0;I<4;++I)
    {
        const double Lane=I*.13;
        auto Loop=[&](double K,double T){
            const double Width=Lane+(K-.5)*(.35-.32*rift::sstep(.51f,.94f,float(T)));
            return PearlPath(T,Pt(.61+Width,-6.84,11.38),
                Pt(1.64+Width,-16.71,7.99),Pt(.09+Width,-21.76,.54),
                Pt(.76+Width,-26.28,-4.58),Pt(9.37+Width,-32.16,-9.17),
                Pt(22.73+Lane*5.61,-41.37,-12.63-5.73*Width));
        };
        Comb(Loop,Rear,41721+I,4,36,.11,3,.12);
    }
    // The thin inner wave behind the ear connects the longer locks even
    // where the wind lifts a shoulder-length layer above the rest.
    auto Slip=[&](double U,double T){
        return PearlPath(T,
            Pt(4.44+3.26*U,2.71-5.45*U,6.42-4.03*U),
            Pt(8.11+1.91*U,.54-8.47*U,-.35-1.12*U),
            Pt(9.32+5.46*U,-4.75-8.21*U,-10.1+4.32*U),
            Pt(13.66+11.17*U,-9.6-9.75*U,-16.17+6.88*U),
            Pt(19.74+14.43*U,-18.68-8.51*U,-24.51+11.43*U),
            Pt(21.33+20.38*U,-28.63-8.96*U,-34.86+15.3*U));
    };
    Comb(Slip,Rear,40811+Sign,155,24,1.73,19,.78);
    // At 78:13.08 the ends are lifted almost horizontally by the wind.
    // Break the upper outline into separate curving locks at the shoulder.
    for(int I=0;I<10;++I)
    {
        const double M=(I+.5)/10.,Phase=2.39996*I+.73*Sign;
        const double Bend=FMath::Sin(Phase),Lift=FMath::Cos(Phase);
        auto Fan=[&](double K,double T){
            const double U=M+(K-.5)*(.19-.184*rift::sstep(.45f,.98f,float(T)));
            const double Arc=FMath::Sin(UE_DOUBLE_PI*T);
            const double Wake=rift::sstep(.21f,.54f,float(T));
            return PearlPath(T,
                Pt(5.12+2.27*U,2.66-6.57*U,8.35-3.74*U),
                Pt(9.71+U,1.42-11.79*U,.78-1.31*U),
                Pt(12.47+2.4*U,-3.15-13.51*U,-7.61+1.26*Bend),
                Pt(19.8+2.8*U,-8.92-14.84*U,-12.71+1.33*Bend),
                Pt(30.16+4.95*U+3.21*Lift,-12.1-16.6*U,-13.21+2.21*Bend),
                Pt(40.9+3.52*U+4.87*Lift,-19.27-14.11*U,-20.71+2.83*Bend))
                +Pt(.31,.43,1.05)*(Arc*FMath::Sin(UE_DOUBLE_PI*K))
                +Pt(.97,1.28,1.64)*(Wake*FMath::Sin(9.2*T+Phase));
        };
        auto Side=[&](double,double T){return Pt(1.1-.73*T,.65-1.3*M,.23+.56*T);};
        Comb(Fan,Side,40841+I*3+Sign,18,28,.54,9,.71);
    }
}

void PearlSection(int Section)
{
    if(!FibresOut||Boss||Section<0||Section>=5)return;
    PearlFibres=true;
    FrameSide=TrainSide=0;
    if(Section==0)
    {
        PearlCrown();
        // Keep the roots on the scalp while the two outer locks swing.
        for(int Sign:{-1,1})PearlTemple(Sign,true);
    }
    else if(Section==1||Section==3)PearlTemple(Section<3?-1:1,false);
    else PearlFall(Section<3?-1:1);
}
