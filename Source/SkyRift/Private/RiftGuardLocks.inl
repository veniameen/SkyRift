// In FSilk, origin at the Guardian's eye line. The four moving locks
// overlap a stationary scalp. No two sides share a wind phase or end point.
void GuardSection(int Section,bool Ascending)
{
    if(!Boss||!FibresOut||Section<0||Section>=5)return;
    Blaze=Ascending;
    PearlFibres=true;
    // Break the shared insertion line of a comb at the exposed temples.
    // Each root moves along its own initial tangent. The displacement dies
    // out before the free lock, while an independent taper keeps the outer
    // fibres fine where they pass in front of skin.
    auto Filaments=[&](int First,int Seed,double Shift,double Base){
        auto& Samples=FibresOut->StrandsPoints;
        const auto& Counts=FibresOut->StrandsCurves.CurvesCount;
        FRandomStream Streaks(Seed);
        int End=Samples.PointsPosition.Num();
        for(int I=Counts.Num()-1;I>=First;--I)
        {
            const int Begin=End-int(Counts[I]);
            const double Coarse=Streaks.FRand();
            const double Width=Base*(.56+.61*Coarse+.09*FMath::Sin(2.17*I));
            const double Start=Shift*Streaks.FRandRange(-.49f,.81f);
            const float StartFade=Streaks.FRandRange(.11f,.29f);
            const float EndFade=Streaks.FRandRange(.58f,.95f);
            const FVector3f Direction=(Samples.PointsPosition[Begin+2]-Samples.PointsPosition[Begin]).GetSafeNormal();
            for(int J=Begin;J<End;++J)
            {
                const float T=float(J-Begin)/float(End-Begin-1);
                const float Fade=rift::sstep(0.f,StartFade,T);
                Samples.PointsPosition[J]+=Direction*float(Start*(1.-rift::sstep(0.f,.44f,T)));
                Samples.PointsRadius[J]*=float(Width*(.26+.74*Fade)*(1.-.52*rift::sstep(EndFade,1.f,T)));
            }
            End=Begin;
        }
    };
    if(Section==0)
    {
        // The conventional root guide turns down at the occiput. In
        // wildfire the entire rear course instead has to sweep upward.
        if(!Blaze)Root();
        for(int Sign:{-1,1})
        {
            auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
            // Continuous, swept-back centre and nape. The upper course
            // crosses the side fans, while the shorter course emerges
            // behind the ears and turns up into the flame.
            auto Headward=[&](double K,double T){
                const double U=1.19*K-.161,S=U*U;
                const double Wave=FMath::Sin(18.*U+T*4.23);
                // Stagger the turn of the fibres around the occiput. A
                // common turning plane catches the rim as a single stripe.
                const double Ripple=FMath::Sin(11.62*U+.94*Sign+3.46*T);
                const double Curl=FMath::Cos(6.41*U-1.11*Sign+3.73*T);
                return PearlPath(T,
                    Pt(5.52*U,7.27-2.36*S,8.48-2.1*S),
                    Pt(7.43*U,.51-1.42*S,14.61-5.01*S+.26*Wave),
                    Pt(8.67*U,-8.92+3.74*S+.31*Ripple,10.64-5.12*S+.23*Wave+.34*Curl),
                    Pt(10.49*U+.29*Curl,-14.92+5.41*S+.78*Ripple,4.38-3.41*S+.71*Curl),
                    Pt(11.13*U+.51*Curl,-17.63+5.53*S+.84*Ripple-.41*Curl,-5.61+S+.95*Wave),
                    Pt(12.37*U+.91*Curl,-18.68+4.62*S+.81*Ripple,-14.73-1.75*Wave+1.23*Curl));
            };
            auto AxisBack=[&](double U,double T){return Pt(U*.54,-FMath::Sin(2.81*T),FMath::Cos(2.81*T));};
            if(!Blaze)
            {
                const int BackStart=FibresOut->StrandsCurves.CurvesCount.Num();
                Comb(Headward,AxisBack,46113+Sign,198,31,2.1,17,.47);
                Filaments(BackStart,46471+Sign,.16,1.08);
                // Behind the ear a separate lower sweep overlaps the rear
                // curtain and rolls outward again at the high collar.
                for(int I=0;I<8;++I)
                {
                    const double M=(I+.5)*.125,Phi=2.39996*I+.65*Sign;
                    auto Lower=[&](double K,double T){
                        const double U=M+.19*(K-.5),B=FMath::Cos(Phi),A=FMath::Sin(Phi);
                        return PearlPath(T,
                            Pt(6.01+.41*U,.78-1.42*U,3.8-4.77*U),
                            Pt(8.61+1.17*U,-2.62-.94*U,3.66-5.03*U),
                            Pt(10.24+.92*U,-6.61-1.13*U,1.96-5.63*U),
                            Pt(10.68+1.71*U+.4*B,-12.56,-1.15-4.02*U+.44*B),
                            Pt(11.57+3.44*U+A,-17.67,-4.72-3.21*U+1.21*B),
                            Pt(13.71+3.82*U+2.01*B,-26.44,-9.41-5.74*U+2.41*A))+
                            Pt(.34*FMath::Sin(UE_DOUBLE_PI*K),.27*A,.27*B)*FMath::Sin(UE_DOUBLE_PI*T);
                    };
                    Comb(Lower,AxisBack,49411+3*I+Sign,8,30,.32,4,.28);
                }
                // Behind the ear, the underside of the mantle turns into
                // the nape before joining the train. Leave a clean, curved
                // lower boundary clear of the moving collar.
                const int NapeStart=FibresOut->StrandsCurves.CurvesCount.Num();
                for(int I=0;I<12;++I)
                {
                    const double M=(I+.5)/12.,Phi=I*2.39996+.61*Sign;
                    const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                    auto LowRoll=[&](double K,double T){
                        const double U=M+.127*(K-.5)*(1.-T*T);
                        const double F=FMath::Sin(UE_DOUBLE_PI*T);
                        return PearlPath(T,
                            Pt(5.43+.64*U,-1.92-.36*U,-4.76+6.84*U+.14*B),
                            Pt(8.29+.91*U,-3.18-1.42*U,-5.27+7.86*U+.22*A),
                            Pt(8.36+1.39*U,-6.76-1.63*U,-7.01+7.31*U+.42*A),
                            Pt(8.72+1.83*U,-10.51-2.23*U,-8.71+6.41*U+.36*B),
                            Pt(9.43+3.46*U+.51*B,-16.76-2.39*U,-10.84+5.25*U+.61*A),
                            Pt(10.49+5.71*U+1.41*A,-23.41-4.39*U,-16.79+5.41*U+2.25*B))+
                            Pt(.44*FMath::Sin(UE_DOUBLE_PI*K),.24*B,.27*FMath::Sin(7.46*T+Phi))*F;
                    };
                    auto Outer=[&](double,double T){return Pt(1.,-.66*T,-.33);};
                    Comb(LowRoll,Outer,87203+3*I+Sign,8+(3*I%5),29,.37,4,.22);
                }
                Filaments(NapeStart,87413+Sign,.41,1.04);
            }
            auto Neck=[&](double K,double T){
                const double U=1.18*K-.148,S=U*U;
                const double Roll=FMath::Sin(12.73*U+4.19*T+Sign);
                return PearlPath(T,
                    Pt(5.41*U,-4.06+1.62*S,-8.74+3.76*S+.87*FMath::Sin(19.*U+Sign)),
                    Pt(7.86*U,-10.48+3.16*S,-6.23+2.42*S),
                    Pt(9.26*U,-14.53+4.31*S+.40*Roll,.64+1.01*S),
                    Pt(9.87*U+.32*Roll,-16.93+4.62*S+.87*Roll,6.43-1.75*S),
                    Pt(11.02*U+.82*FMath::Sin(10.*U),-18.36+3.88*S+.65*Roll,12.42-2.92*S+.82*Roll),
                    Pt(15.71*U+1.6*FMath::Cos(12.*U),-14.72+3.32*S,24.42-3.15*S+5.12*FMath::Sin(14.*U+Sign)));
            };
            if(Blaze)
            {
                Comb(Neck,AxisBack,46213+Sign,184,34,2.51,29,.63);
                // Behind each ear the roots start inside the head and
                // sweep up into the nape, filling the profile all the way
                // to the upper rim without covering the ear itself.
                const int EarStart=FibresOut->StrandsCurves.CurvesCount.Num();
                for(int I=0;I<9;++I)
                {
                    const double Phi=2.39996*I+.72*Sign;
                    auto Ear=[&](double K,double T){
                        const double U=(I+.5+2.35*(K-.5))/9.;
                        const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                        const double Scatter=.26*FMath::Sin(28.31*K+Phi)+.18*FMath::Cos(56.7*K-Phi);
                        const double Edge=-2.51-.69*FMath::Sin(UE_DOUBLE_PI*U)+.31*A+Scatter;
                        return PearlPath(T,
                            Pt(5.41,Edge+1.45,-5.58+8.43*U+.28*B),
                            Pt(8.22+.77*U,Edge,-5.28+8.61*U+.19*B),
                            Pt(9.71+1.14*U,-6.55-1.04*U,-3.18+8.44*U+.25*B),
                            Pt(10.47+2.01*U,-10.65,1.02+6.84*U+.88*A),
                            Pt(13.45+1.21*U+1.14*B,-14.71,6.24+5.33*U+A),
                            Pt(14.86+1.61*U+1.97*A,-17.84,14.16+4.41*U+2.93*B))+
                            Pt(.38*FMath::Sin(UE_DOUBLE_PI*K),.27*B,.27*A)*FMath::Sin(UE_DOUBLE_PI*T);
                    };
                    auto Side=[&](double,double T){return Pt(1.,-.12-.44*T,.14);};
                    Comb(Ear,Side,49601+3*I+Sign,6+(I*7%5),28,.33,4,.24);
                }
                // Short hairs follow the curved rear margin of the pinna.
                // Sample their origins independently of the long sections so
                // their root line cannot coincide with the cut of a bank.
                FRandomStream Down(60843+Sign);
                for(int I=0;I<344;++I)
                {
                    const double U=(I+Down.FRand())/344.,F=FMath::Sin(UE_DOUBLE_PI*U);
                    const double Z=-6.17+9.32*U+Down.FRandRange(-.21f,.21f);
                    const double Y=-1.41-1.46*F+Down.FRandRange(-.67f,.57f);
                    const double Reach=Down.FRandRange(.52f,.99f);
                    const double H=Down.FRandRange(.44f,2.38f);
                    auto EdgeHair=[&](double,double T){
                        return Curve(Pt(5.86,Y+.5,Z),Pt(8.52+.59*F,Y-.27,Z+.33),
                                     Pt(9.55,Y-2.31,Z+H),Pt(9.26+U,Y-5.67,Z+2.86+H),T*Reach);
                    };
                    auto Outer=[&](double,double T){return Pt(1.,-.24,.16*T);};
                    Comb(EdgeHair,Outer,60571+3*I+Sign,1,14,.01,0,.03,0.,StrandFinish::Edge);
                }
                Filaments(EarStart,81611+Sign,.48,1.08);
                // Smaller overlapping tufts start below the large fan.
                // Roll the outer ends behind the ears, then into the updraft.
                for(int I=0;I<19;++I)
                {
                    const double M=(I+.5)/19.,Phi=2.39996*I+.7*Sign;
                    auto Roll=[&](double K,double T){
                        const double U=M+.143*(K-.5);
                        const double S=U*U,F=FMath::Sin(T*UE_DOUBLE_PI);
                        const double A=FMath::Sin(Phi+8.13*T),B=FMath::Cos(Phi);
                        return PearlPath(T,
                            Pt(4.84*U,-3.18+S*1.88,-9.52+S*4.41+B*1.12),
                            Pt(7.88*U,-12.33+S*4.14,-7.01+S*3.86+B),
                            Pt(9.42*U,-17.54+S*3.77+1.21*B,-1.42+S*2.83+1.31*B),
                            Pt(12.04*U+1.33*B,-20.71+S*3.32+1.31*B,5.51+S*2.47+2.18*B),
                            Pt(13.71*U+2.61*B,-20.04+S*4.91+2.17*A,13.37+4.33*B),
                            Pt(16.34*U+3.74*A,-15.88+S*6.46,23.75+6.78*B))
                            +Pt(.84*A,-.61*FMath::Sin(UE_DOUBLE_PI*K),.57*B)*F;
                    };
                    Comb(Roll,AxisBack,48194+Sign+I*3,26,35,.76,9,.49);
                }
                // The long outer ends overlap the separate short locks.
                // Vary their departure from the nape as well as tip height
                // so no common line remains when looking down from behind.
                for(int I=0;I<11;++I)
                {
                    const double M=(I+.5)/11.,Phase=2.39996*I+.93*Sign;
                    const double Turn=FMath::Cos(Phase),Hook=FMath::Sin(Phase);
                    auto Ripple=[&](double K,double T){
                        const double U=M+.185*(K-.5)*(1.-T*T),S=U*U;
                        const double Pile=FMath::Sin(UE_DOUBLE_PI*K),Lift=FMath::Sin(UE_DOUBLE_PI*T);
                        return PearlPath(T,
                            Pt(4.41*U,-3.66+S,-9.24+S*4.05+Hook),
                            Pt(7.46*U,-12.84+3.42*S,-6.61+S*3.13+1.18*Hook),
                            Pt(10.49*U+.71*Turn,-19.58+3.94*S,-.34+2.55*S+1.44*Hook),
                            Pt(13.71*U-1.42*Turn,-22.67+4.72*S,6.59+2.46*S+2.21*Hook),
                            Pt(16.92*U+2.12*Turn,-21.65+3.71*S+2.07*Hook,16.56+2.58*Turn),
                            Pt(15.71*U-3.63*Turn,-11.91+2.99*S+3.31*Hook,26.42+5.73*Turn))+
                            Pt(.58*FMath::Sin(9.44*T+Phase),-.71*Pile,.32*Turn)*Lift;
                    };
                    Comb(Ripple,AxisBack,49311+3*I+Sign,9,36,.49,5,.39);
                }
            }
            for(int I=0;I<19;++I)
            {
                const double Mid=(I+.5)/19.,Phi=I*2.39996+.81*Sign;
                auto Lift=[&](double K,double T){
                    const double U=Mid+.115*(K-.5);
                    const V Pn=Blaze?Neck(U,T):Headward(U,T);
                    const double F=FMath::Sin(T*UE_DOUBLE_PI);
                    return Pn+Pt(.48*FMath::Sin(Phi+T*6.21),-.87*FMath::Sin(K*UE_DOUBLE_PI),.64*FMath::Cos(Phi))*F;
                };
                Comb(Lift,AxisBack,46331+3*I+Sign,16,36,.62,8,.58);
            }
            // Rooted centre under the two moving banks. Curl the first
            // fibres back through the part so it cannot open to bare skin
            // when the moving temple locks separate in a gust.
            if(Blaze)
            {
                for(int I=0;I<8;++I)
                {
                    const double M=(I+.5)*.125,Phi=2.39996*I+.41*Sign;
                    auto Part=[&](double K,double T){
                        const double U=M+.211*(K-.5);
                        const double X=2.88*U-.68;
                        const double Z=4.94+.34*FMath::Abs(X)+.07*FMath::Sin(17.3*U);
                        const double F=FMath::Sin(UE_DOUBLE_PI*T);
                        return PearlPath(T,
                            Pt(X,Relief(true,X,Z)-.27,Z),
                            Pt(3.21*U-.65,12.41-.42*U,7.23+.62*U),
                            Pt(4.21*U-.72,11.31-.38*U,10.19+.45*U),
                            Pt(5.83*U-.61,8.41-1.6*U,13.23+.84*U),
                            Pt(4.56*U+.91,3.54-1.27*U,16.33+1.65*U),
                            Pt(4.26*U+3.46,-3.72,21.11+2.42*FMath::Sin(Phi)))+
                            Pt(.36*FMath::Cos(Phi+6.48*T),.31*FMath::Sin(UE_DOUBLE_PI*K),.16*FMath::Cos(Phi))*F;
                    };
                    auto Normal=[&](double,double T){return Pt(M*.42,1.-1.14*T,T);};
                    Comb(Part,Normal,49001+3*I+Sign,10,26,.36,5,.25);
                }
            }
            // Receding corners with a low central peak. Fine short hairs
            // turn under the rim, so the part survives the removal of metal.
            const int CrownStart=FibresOut->StrandsCurves.CurvesCount.Num();
            for(int I=0;I<16;++I)
            {
                const double M=(I+.5)/16.,Phi=I*2.39996+.87*Sign;
                const double Curl=Blaze?0.:FMath::Cos(Phi);
                const double Rise=Blaze?0.:FMath::Sin(Phi);
                auto Sweep=[&](double K,double T){
                    const double U=M+.108*(K-.5);
                    const double X=7.95*U-.28;
                    const double Z=4.94+1.52*FMath::Sin(3.84*U)-1.77*U*U+
                        .086*FMath::Sin(38.*U+Phi);
                    const double Arch=FMath::Sin(T*UE_DOUBLE_PI);
                    const double R=FMath::Sin(K*UE_DOUBLE_PI);
                    return PearlPath(T,
                        Pt(X,Relief(true,X,Z)-.32-3.92*FMath::Max(0.,X-5.73),Z),
                        Pt(1.46+7.61*U+.24*Rise,11.86-5.31*U*U+.46*Curl,9.64-5.57*U*U+.64*Rise),
                        Pt(1.18+9.34*U+.31*Curl,6.51-5.42*U+.64*Rise,13.69-7.35*U*U+.49*Curl),
                        Pt(.31+11.41*U,-4.41,(Blaze?15.73:12.07)-9.16*U*U),
                        Pt(1.87+9.52*U,-11.95,(Blaze?19.14:6.34)-6.82*U*U),
                        Pt(2.61+8.99*U,-16.46,(Blaze?23.26+2.72*FMath::Cos(Phi):-6.27)-3.25*U))
                        +Pt(.28*FMath::Sin(Phi+T*9.),.44*R,.49*R)*Arch;
                };
                auto Axis=[&](double,double T){return Pt(M,FMath::Cos(4.21*T),FMath::Sin(4.21*T));};
                Comb(Sweep,Axis,43221+I*3+Sign,Blaze?22:14+I%10,32,.48,6,.35);
            }
            if(!Blaze)Filaments(CrownStart,87721+Sign,.17,1.08);
        }
        return;
    }
    const int Sign=Section<3?-1:1;
    auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
    auto Front=[&](double K,double T){return Pt(.34+.68*K,1.-.86*T,.37-.61*T);};
    if(Section%2)
    {
        FrameSide=Sign;
        const int SideStart=FibresOut->StrandsCurves.CurvesCount.Num();
        // The narrow locks fall as a bundle in front of the ear. They
        // must not run diagonally across the eye when the head turns.
        if(!Blaze)
        {
            for(int I=0;I<12;++I)
            {
                const double Mid=(I+.5)/12.,Phi=I*2.39996+.61*Sign;
                auto Spiral=[&](double K,double T){
                    const double U=Mid+(.119+.039*FMath::Cos(Phi))*(K-.5)*(1.-T*T);
                    const double F=FMath::Sin(UE_DOUBLE_PI*T),R=FMath::Sin(K*UE_DOUBLE_PI);
                    const double Bend=FMath::Cos(Phi),Wave=FMath::Sin(7.43*T+Phi);
                    return PearlPath(T,
                        Pt(4.41+1.31*U,9.83-1.42*U,6.43-1.1*U),
                        Pt(5.84+2.04*U,10.66-2.31*U+.21*Bend,5.22-1.16*U),
                        Pt(6.78+2.72*U,8.48-4.23*U+.36*Bend,1.81+1.04*U+.16*Bend),
                        Pt(7.86+3.46*U,4.86-5.91*U,-.64+1.39*U+.45*Bend),
                        Pt(8.77+4.47*U,1.44-8.75*U,-2.61+2.08*U+1.06*Bend),
                        Pt(10.83+5.47*U+2.03*Bend,-8.11-11.31*U,-7.41+4.84*U+2.52*Bend))
                        +Pt(.41*Wave,.64*R,.19*Wave)*F;
                };
                Comb(Spiral,Front,47621+I*3+Sign,7+((I*7+Sign+1)%14),34,.421,7,.295);
            }
            // The profile exposes a small crescent between the metal rim
            // and the swept lock. Cover it with fibres rooted under the
            // arch and combed in the direction of the much longer mantle.
            for(int I=0;I<9;++I)
            {
                const double Phi=2.39996*I+.61*Sign;
                auto Bridge=[&](double K,double T){
                    const double U=(I+.5+1.54*(K-.5))/9.;
                    const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                    return PearlPath(T,
                        Pt(4.44+.93*U,9.23-2.27*U,5.73-1.69*U),
                        Pt(6.32+1.37*U,9.92-2.11*U,6.52-2.69*U),
                        Pt(8.33+1.69*U,6.74-1.89*U,6.82-3.86*U+.41*A),
                        Pt(9.54+2.55*U,1.77-3.03*U,5.67-4.47*U+.72*A),
                        Pt(10.43+3.45*U+.72*A,-6.27-2.21*U,4.51-5.73*U+1.13*B),
                        Pt(13.71+3.45*U+1.88*A,-15.86-6.49*U,2.44-6.41*U+2.14*B))+
                        Pt(.41*FMath::Sin(UE_DOUBLE_PI*K),.27*B,.25*FMath::Sin(T*6.11+Phi))*FMath::Sin(UE_DOUBLE_PI*T);
                };
                Comb(Bridge,Front,49511+3*I+Sign,7,26,.42,4,.21);
            }
            // A thin lower course covers just the opening in front of the
            // ear. The outer strands lift from the mantle as they turn.
            for(int I=0;I<7;++I)
            {
                const double Phi=2.39996*I+.63*Sign;
                auto Under=[&](double K,double T){
                    const double U=(I+K)/7.,A=FMath::Sin(Phi),B=FMath::Cos(Phi);
                    return PearlPath(T,
                        Pt(4.54+1.17*U,9.82-1.43*U,5.45-.93*U),
                        Pt(6.12+1.93*U,10.72-1.08*U,3.67+.51*U),
                        Pt(6.77+3.12*U,8.54-2.36*U,.59+1.08*U+.18*B),
                        Pt(7.45+4.21*U,5.61-4.11*U,-1.96+1.07*U+.46*B),
                        Pt(8.47+4.84*U+.75*B,1.97-7.97*U,-4.21+1.19*U+A),
                        Pt(10.83+7.82*U+1.44*A,-3.96-11.52*U,-9.68+4.*U+2.62*B))+
                        Pt(.21*FMath::Sin(8.54*T+Phi),.36*FMath::Sin(UE_DOUBLE_PI*K),.19*B)*FMath::Sin(UE_DOUBLE_PI*T);
                };
                Comb(Under,Front,49101+I*3+Sign,5+(I*5%9),30,.4,5,.19);
            }
            Filaments(SideStart,81731+Sign,.31,1.07);
            // The dark side of the mantle stays behind the ear. In front
            // of it the lighter locks curl down over the shell of the ear
            // and back out over the collar. Vary their returns independently
            // so the temple shadow and the two free ends separate in profile.
            const int CoilStart=FibresOut->StrandsCurves.CurvesCount.Num();
            for(int I=0;I<9;++I)
            {
                const double Mid=(I+.5)/9.,Phi=I*2.39996+.94*Sign;
                const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                const double Width=.119+.064*B;
                auto Coil=[&](double K,double T){
                    const double U=Mid+Width*(K-.5)*(1.-.86*T*T);
                    const double F=FMath::Sin(UE_DOUBLE_PI*T);
                    const double Crest=FMath::Sin(UE_DOUBLE_PI*K);
                    const double Twist=FMath::Sin(Phi+8.83*T);
                    return PearlPath(T,
                        Pt(4.32+1.53*U,9.64-1.59*U,6.51-1.25*U),
                        Pt(5.36+1.58*U,10.94-2.23*U+.57*B,4.36+.92*A),
                        Pt(6.37+3.46*U+.35*B,9.64-3.85*U+.71*A,1.15+.93*A),
                        Pt(7.49+3.61*U+.43*A,8.35-4.13*U+.58*B,-2.61+.84*B),
                        Pt(7.18+4.12*U+.61*A,7.69-5.54*U,-6.27+.94*A+1.23*U),
                        Pt(8.41+4.57*U+2.01*B,3.91-6.69*U,-12.63+2.92*A+3.39*U))+
                        Pt(.34*Twist,.55*Crest+.21*Twist,.41*Crest*B)*F;
                };
                Comb(Coil,Front,81291+3*I+Sign,6+((I*5+Sign+1)%9),32,.33,4,.23);
            }
            // A pair of narrow, divided locks overlaps the lower ear.
            // Their convex surfaces face different directions so the
            // rim breaks into separate streaks beneath the diadem.
            for(int I=0;I<8;++I)
            {
                const double Phi=2.39996*I+.72*Sign;
                const double Bend=FMath::Cos(Phi),Arc=FMath::Sin(Phi);
                auto Inner=[&](double K,double T){
                    const double U=(I+.5+1.67*(K-.5)*(1.-T*T))/8.;
                    const double Turn=FMath::Sin(7.9*T+Phi);
                    const double Arch=FMath::Sin(UE_DOUBLE_PI*T);
                    return PearlPath(T,
                        Pt(4.09+1.11*U,9.37-1.16*U,6.71+.53*Bend),
                        Pt(5.66+.86*U,11.31-.91*U+.51*Arc,4.51+.64*Bend),
                        Pt(6.43+1.21*U+.11*Bend,9.86-1.32*U,.16+.52*Arc),
                        Pt(6.71+1.74*U+.16*Arc,9.19-2.33*U,-3.58+.76*Bend),
                        Pt(6.83+2.08*U+.23*Bend,8.47-3.06*U,-7.16+1.27*Arc),
                        Pt(9.11+1.67*U+1.62*Arc,4.36-5.79*U,-13.82+2.68*Bend))+
                        Pt(.17*Turn,.43*FMath::Sin(UE_DOUBLE_PI*K)+.21*Turn,.21*Arc)*Arch;
                };
                Comb(Inner,Front,87681+3*I+Sign,7+I%4,34,.24,5,.19);
            }
            // Small backlit offshoots break the outer contour at different
            // heights. The lower tips return inward instead of ending in a
            // continuous triangle over the shoulder.
            for(int I=0;I<6;++I)
            {
                const double Phi=I*2.39996+Sign*.83;
                const double Curl=FMath::Cos(Phi),Drift=FMath::Sin(Phi);
                auto Spray=[&](double K,double T){
                    const double U=(I+.5+1.47*(K-.5))/6.;
                    const double H=FMath::Sin(UE_DOUBLE_PI*T);
                    return PearlPath(T,
                        Pt(5.64+.81*U,7.21-1.04*U,5.21+.53*Drift),
                        Pt(7.61+1.33*U,9.01-2.31*U,5.42+1.06*Curl),
                        Pt(10.21+1.82*U,6.72-3.66*U,2.38+1.01*Drift),
                        Pt(11.41+2.91*U+1.06*Drift,3.51-3.13*U,-1.62+1.83*Curl),
                        Pt(11.67+2.11*U+.95*Drift,1.07-4.36*U,-5.27+2.06*Curl),
                        Pt(10.41+3.44*U+2.02*Curl,-2.97-7.94*U,-9.41+3.67*Drift))+
                        Pt(.46*FMath::Sin(T*11.3+Phi),.36*FMath::Sin(UE_DOUBLE_PI*K),.27*Drift)*H;
                };
                Comb(Spray,Front,81551+3*I+Sign,3+(I*7%5),29,.28,4,.17);
            }
            Filaments(CoilStart,81213+Sign,.26,.88);
            // Fine stray hairs beneath the inner edge of the crown.
            for(int I=0;I<32;++I)
            {
                const double U=(I+.5)/32.,A=FMath::Cos(2.39996*I+.73*Sign);
                auto BrowWisp=[&](double,double T){
                    return Curve(Pt(4.49+.87*U,9.35,6.15),Pt(4.75+.62*U,11.76,4.71),
                                 Pt(4.22+.61*U,12.42,3.56),Pt(3.43+1.11*U,12.65,1.81+.34*A),T);
                };
                Comb(BrowWisp,Front,85231+3*I+Sign,1,16,.01,0,.03,0.,StrandFinish::Edge);
            }
        }
        if(Blaze)
        {
            // The hairline is a continuous arc. Sample individual insertion
            // points on it, then draw the tips into loosely shared locks
            // behind the temple. No regularly spaced, parallel root bands.
            FRandomStream Fuzz(61073+Sign);
            for(int I=0;I<521;++I)
            {
                const double U=(I+Fuzz.FRand())/521.;
                const double Phi=12.12*U+.71*Sign+Fuzz.FRandRange(-.74f,.74f);
                const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                const double RootZ=4.38-5.31*U-.51*FMath::Sin(U*UE_DOUBLE_PI)+.34*B+
                    Fuzz.FRandRange(-.38f,.51f);
                const double RootY=8.84-5.26*U+.31*A+Fuzz.FRandRange(-.46f,.46f);
                const double RootX=5.28+1.12*U+Fuzz.FRandRange(-.28f,.38f);
                const double Shore=Fuzz.FRandRange(-.34f,.45f);
                const double Reach=Fuzz.FRandRange(.76f,1.f);
                auto Temple=[&](double,double T){
                    const double Arch=FMath::Sin(UE_DOUBLE_PI*T);
                    return PearlPath(T*Reach,
                        Pt(RootX,RootY,RootZ),
                        Pt(7.42+.88*U+Shore,RootY-.17,RootZ+.41+.26*A),
                        Pt(9.21+.39*U,6.41-4.51*U,5.48-4.74*U+.41*A+Shore),
                        Pt(11.13+.73*U,1.81-6.04*U,7.04-4.31*U+.79*A),
                        Pt(14.16+1.06*U+1.31*B,-3.23-5.01*U,9.12-4.02*U+1.31*A),
                        Pt(16.44+1.23*U+1.95*B,-9.08-6.46*U,14.33-4.87*U+2.2*A))+
                        Pt(Shore,.24*B,.27*FMath::Sin(Phi+8.1*T))*Arch;
                };
                Comb(Temple,Front,71321+3*I+Sign,1,29,.03,0,.03,0.,StrandFinish::Edge);
            }
            for(int I=0;I<368;++I)
            {
                const double U=(I+Fuzz.FRand())/368.;
                const double X=5.73+1.62*U,Y=9.04-5.54*U+Fuzz.FRandRange(-.54f,.39f);
                const double Z=4.03-5.34*U+Fuzz.FRandRange(-.85f,.62f);
                const double H=Fuzz.FRandRange(.39f,2.57f);
                const double End=Fuzz.FRandRange(.5f,.98f);
                auto SideHair=[&](double,double T){
                    return Curve(Pt(X-.68,Y,Z),Pt(X+1.47,Y+.11,Z+.08),
                                 Pt(8.94+.41*U,Y-1.53,Z+H),Pt(10.73,Y-4.91,Z+3.26+H),T*End);
                };
                Comb(SideHair,Front,61891+3*I+Sign,1,14,.01,0,.03,0.,StrandFinish::Edge);
            }
            Filaments(SideStart,81731+Sign,.41,1.31);
            // The centre splits at the hairline, bows over the forehead
            // and then drops freely. Keep the low points just outside the
            // collar, even with alternating roll at the temple pivots.
            const int FallStart=FibresOut->StrandsCurves.CurvesCount.Num();
            for(int I=0;I<10;++I)
            {
                const double Mid=(I+.5)*.1,Phi=2.39996*I+.64*Sign;
                const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                const double Roll=.54+.41*B;
                auto Forelock=[&](double K,double T){
                    const double U=Mid+(.065+.074*Roll)*(K-.5)*(1.-.89*T*T);
                    const double F=FMath::Sin(UE_DOUBLE_PI*T),R=FMath::Sin(UE_DOUBLE_PI*K);
                    const double X=.13+2.17*U;
                    return PearlPath(T,
                        Pt(X,Relief(true,X,5.33)-.43,5.14+.92*U),
                        Pt(2.42+1.23*U,11.94-.73*U+.34*B,6.97+1.45*U+.28*A),
                        Pt(5.43+1.84*U,11.67-1.82*U+.27*B,4.84+.81*U+.12*A),
                        Pt(5.89+2.13*U+.32*A,10.81-2.24*U+.27*B,-.85+.43*A),
                        Pt(6.19+2.69*U+.94*B,10.31-2.14*U+.43*A,-8.12+.92*A),
                        Pt(8.28+3.44*U+1.69*B-.82*Sign,12.91-2.71*U,-18.31+4.42*A-2.6*U))+
                        Pt(.22*FMath::Sin(Phi+T*9.24),.36*R+.25*B,.14*A)*F;
                };
                Comb(Forelock,Front,48673+Sign+I*3,4+int(Roll*8.),34,.33,5,.14);
            }
            Filaments(FallStart,81871+Sign,.17,.91);
            // Separate pairs of filaments follow the same lock only as
            // far as the brow. At cheek level they lift clear of the main
            // fall, leaving a narrow gap and a second, much finer edge.
            for(int I=0;I<25;++I)
            {
                const double Phi=2.39996*I+.86*Sign;
                const double A=FMath::Cos(Phi),B=FMath::Sin(Phi);
                const double Lane=I<12?1.:0.;
                auto Thread=[&](double,double T){
                    const double H=FMath::Sin(UE_DOUBLE_PI*T);
                    return PearlPath(T,
                        Pt(2.17+.54*Lane,10.77,6.11),
                        Pt(3.41+.84*Lane,11.87-.42*Lane,7.23+.46*B),
                        Pt(5.36+1.49*Lane,11.91-1.08*Lane,4.89+.44*A),
                        Pt(5.77+2.18*Lane+.27*A,11.23-1.92*Lane,-.91),
                        Pt(5.64+3.89*Lane+.36*A,11.33-2.06*Lane,-7.11+.87*B),
                        Pt(6.52+3.18*Lane+1.61*A,12.42-2.11*Lane,-15.86+3.02*B))+
                        Pt(.21*FMath::Sin(Phi+T*9.18),.25*B,.14*A)*H;
                };
                Comb(Thread,Front,86703+I*3+Sign,1,29,.01,0,.03,0.,StrandFinish::Edge);
            }
        }
        auto Wing=[&](double U,double T){
            const double R=U*U;
            return PearlPath(T,
                Pt(4.61+2.06*U,8.15-4.44*U,5.75-5.03*R),
                Pt(7.91+1.55*U,8.56-3.96*U,8.2-6.81*R),
                Pt(9.74+.53*U,1.22-3.72*U,8.07-7.91*R),
                Pt(10.43+1.31*U,-7.4,6.44-7.93*R),
                Pt(11.57+3.13*U,-15.08,Blaze?10.24-9.12*U:2.61-6.07*U),
                Pt(13.71+6.32*U,-24.17+2.35*U,Blaze?14.71-13.53*U:-2.3-9.21*U));
        };
        auto Axis=[&](double,double T){return Pt(1.,.51-1.44*T,.26);};
        Comb(Wing,Axis,43321+Sign,Blaze?89:62,28,1.98,22,.44);
        for(int I=0;I<12;++I)
        {
            const double Mid=(I+.5)/12.,Phi=I*2.39996+Sign*.82;
            auto Feather=[&](double K,double T){
                const double F=FMath::Sin(T*UE_DOUBLE_PI);
                const double U=Mid+.165*(K-.5);
                return Wing(U,T)+Pt(.93*FMath::Sin(K*UE_DOUBLE_PI),.17,.54*FMath::Cos(Phi))*F
                    +Pt(2.47*FMath::Cos(Phi),-.92,2.52*FMath::Sin(Phi))*T*T;
            };
            Comb(Feather,Axis,43841+I*3+Sign,14,29,.46,5,.36);
        }
        const int LooseStart=FibresOut->StrandsCurves.CurvesCount.Num();
        for(int I=0;I<9;++I)
        {
            const double Phase=2.39996*I+.41*Sign,Swing=FMath::Sin(Phase);
            const double Mid=(I+.5)/9.,Offset=Sign<0?.21:-.16;
            auto Tendril=[&](double K,double T){
                const double U=Mid+.14*(K-.5);
                const double F=FMath::Sin(T*UE_DOUBLE_PI);
                const double Hang=Blaze?1.:0.;
                const double Sweep=Blaze?.128+.095*U:.659+.26*U;
                const double Turn=FMath::Cos(Phase+7.11*T);
                return PearlPath(T,
                    Pt(3.66+1.39*U+1.03*Sweep,8.94-1.89*U-2.67*Sweep,7.09-.92*U),
                    Pt(5.35+1.74*U+.91*Sweep,11.63-1.63*U-2.67*Sweep+.36*Swing,5.33-1.47*U),
                    Pt(5.81+1.97*U+Offset+2.482*Sweep,11.41-2.46*U-7.91*Sweep,.12+.57*U+1.54*Sweep),
                    Pt(6.01+2.64*U+Offset+3.89*Sweep,10.36-2.74*U-10.61*Sweep,-5.81+1.04*U+5.25*Sweep),
                    Pt(6.39+3.53*U-.87*Hang+5.03*Sweep,10.84-5.81*U-14.04*Sweep,-11.76+2.42*Swing+1.35*U+5.78*Sweep),
                    Pt(9.61+7.13*U-3.47*Hang+4.26*Sweep,8.54-14.47*U-18.66*Sweep,-20.54+5.7*Swing+6.22*U+7.14*Sweep))
                    +Pt(.48*Turn,.41*FMath::Sin(K*UE_DOUBLE_PI)+.43*Swing,.28*Swing)*F;
            };
            Comb(Tendril,Front,43701+I*3+Sign,Blaze?2+(I*3%5):8+(I*7%15),34,.37,5,.213);
            for(int J=0;J<(Blaze?13:15);++J)
            {
                auto Loose=[&](double,double T){
                    const double R=J*.618;
                    return Tendril(.5+.71*FMath::Sin(R*4.77),T)
                        +Pt(.68*FMath::Cos(R),.62,.29*Swing)*FMath::Sin(UE_DOUBLE_PI*T);
                };
                Comb(Loose,Front,45123+I*47+J*2+Sign,1,29,.02,0,.03,0.,StrandFinish::Edge);
            }
        }
        Filaments(LooseStart,81937+Sign,.21,Blaze?.84:1.04);
        return;
    }
    TrainSide=Sign;
    const int TrainStart=FibresOut->StrandsCurves.CurvesCount.Num();
    if(!Blaze)
    {
        // The red train trails behind the shoulders. Avoid a wall of
        // opaque hair intersecting the throat when the neck turns.
        auto Rear=[&](double U,double T){return Pt(U*.66,-1.,.84-1.11*T);};
        auto Drape=[&](double U,double T){
            const double S=U*U;
            return PearlPath(T,Pt(6.73*U,.86,10.52-5.06*S),
                Pt(9.54*U,-10.51+4.91*S,6.66-5.14*S),
                Pt(12.58*U,-15.46+5.57*S,-4.41-1.07*S),
                Pt(17.91*U,-22.87+8.66*S,-15.74-2.51*S),
                Pt(22.31*U,-31.25+8.61*S,-29.65+9.53*S),
                Pt(19.17*U,-40.57+9.75*S,-59.68+18.38*S));
        };
        auto Fill=[&](double K,double T){return Drape(1.19*K-.23,T);};
        Comb(Fill,Rear,44021+Sign,214,31,2.45,17,.63);
        for(int I=0;I<24;++I)
        {
            const double Mid=(I+.5)/24.,Phi=2.39996*I+.91*Sign;
            auto Wave=[&](double K,double T){
                const double U=Mid+(.09+.028*FMath::Cos(Phi))*(K-.5);
                const double F=FMath::Sin(T*UE_DOUBLE_PI);
                const double J=FMath::Sin(11.*T+Phi);
                return Drape(U,T*(.929+.069*FMath::Cos(Phi)))+
                    Pt(1.34+3.06*J*T,-2.44+2.13*J,-1.76*J)*F+
                    Pt(.87*FMath::Sin(K*UE_DOUBLE_PI),-.53,.31)*F+
                    Pt(3.41*FMath::Cos(Phi),3.08*J,1.76*J)*T*T;
            };
            Comb(Wave,Rear,44111+I*3+Sign,17+(I*13%19),34,.64,9,.62);
        }
        Filaments(TrainStart,82341+Sign,.12,1.08);
        return;
    }
    // Follow the separate S-curves of the rising hair. Each station stores
    // lateral distance from the part, height above the eyes and HALF width.
    // Width follows the normal of the bend, including around the hooked tips.
    // Leaving windows between the outer loops matters most in silhouette.
    struct FFireLock { double X[6], Z[6], Width[6]; };
    const FFireLock Locks[]={
        {{.64,1.08,2.72,1.51,3.67,1.1},{6.8,12.4,18.3,25.8,31.9,39.6},{.72,2.5,2.9,2.49,1.36,.04}},
        {{1.75,4.23,6.25,4.96,9.12,8.74},{5.9,11.3,15.2,21.1,27.7,34.1},{1.6,2.71,2.8,2.62,1.65,.06}},
        {{3.25,6.41,10.34,9.43,13.07,15.64},{5.03,9.17,13.5,20.13,23.91,30.85},{1.9,2.84,2.41,1.95,1.18,.05}},
        {{4.73,9.26,13.57,15.62,13.83,17.92},{4.24,8.35,11.2,16.28,21.95,25.61},{1.8,2.52,2.46,1.71,1.18,.05}},
        {{6.22,10.83,15.23,17.29,21.51,19.5},{3.47,6.14,9.89,15.44,19.26,22.72},{1.33,2.1,1.72,1.54,.96,.03}},
        {{6.07,10.72,15.68,18.66,17.86,20.61},{1.44,4.07,5.98,9.53,14.4,18.53},{1.51,1.42,1.29,1.16,.77,.05}},
        {{6.65,10.35,14.71,17.13,19.64,18.22},{-.29,1.61,3.02,5.41,8.63,13.43},{1.02,1.06,1.02,.92,.78,.04}}
    };
    for(int I=0;I<7;++I)for(int Layer=0;Layer<4;++Layer)
    {
        const auto& Lock=Locks[I];
        const double Phi=2.39996*I+1.41*Sign+1.23*Layer;
        const double Bend=FMath::Cos(Phi),Arc=FMath::Sin(Phi);
        // Layer 0 and 1 form the lit crest, 2 fills the back and 3 splits
        // away early, keeping both a loose end and a contrasting edge.
        const bool Edge=Layer==3;
        const double Bank=I/6.;
        const double Offset=Layer==0?-.24:Layer==1?.39:Layer==2?.09:.91;
        const double Back=Layer==2?-6.65:Layer==0?5.76:Layer==1?3.29:5.09;
        V Centre[6],Across[6];
        for(int J=0;J<6;++J)
        {
            const int A=FMath::Max(0,J-1),B=FMath::Min(5,J+1);
            const double R=J*.2,F=FMath::Sin(UE_DOUBLE_PI*R);
            const double Tip=R*R;
            const double Twist=FMath::Sin(Phi+1.58*J);
            // Keep the emerging roots inside the scalp. At the top, the
            // two banks curl away in different directions and lengths.
            // A common updraft veers to one side rather than parting in
            // two. Higher locks turn later, breaking the mirrored outline.
            const double Drift=Sign*(5.64-5.27*Bank);
            const double Out=F*(.67*Bend+.56*Twist)+Tip*(1.67*Arc+Drift+1.76*Twist);
            const double Lift=Tip*(1.81*Sign+3.66*Bend+2.81*Twist);
            Centre[J]=J==0 ? Pt(Lock.X[J]*.82,Back*.76-1.13*Bank,Lock.Z[J]) :
                Pt(Lock.X[J]*(1.+F*.097)+Out,Back-3.05*Bank+F*(3.81+Arc)-Tip*(7.54+2.96*Bend),
                   Lock.Z[J]+Lift+F*(.85*Arc+.82));
            const V Side=Pt(Lock.Z[B]-Lock.Z[A],0.,Lock.X[A]-Lock.X[B]).GetSafeNormal();
            Across[J]=Side*(Lock.Width[J]*(J==0?.46:I>=4?.79:1.04));
        }
        auto Flame=[&](double K,double T){
            const double U=Offset+(K-.5)*(Edge?.31:Layer==2?1.79:1.39);
            const double S=T*(1.24-.24*T),F=FMath::Sin(UE_DOUBLE_PI*S);
            const double Path=U+.136*F*FMath::Sin(9.*S+Phi);
            const double Roll=FMath::Sin(UE_DOUBLE_PI*K);
            const V Centreline=PearlPath(S,Centre[0],Centre[1],Centre[2],Centre[3],Centre[4],Centre[5]);
            const V Spread=PearlPath(S,Across[0],Across[1],Across[2],Across[3],Across[4],Across[5]);
            return Centreline+Spread*Path+
                Pt(.23*Roll*Arc,Roll*1.13+.44*FMath::Sin(7.21*S+Phi),.32*Bend*Roll)*F;
        };
        auto Outside=[&](double,double T){return Pt(.12+.47*Bank,Layer==2?-1.:1.,.34-.72*T);};
        Comb(Flame,Outside,44311+I*3+Sign+99*Layer,Edge?5+(I*3%6):23+((I*7+Layer*5)%21),
             39,Edge?.31:1.,Edge?3:9,Edge?.27:.86);
    }

    // Surface locks start in the actual hairline rather than behind the
    // crown. Their entire length belongs to one moving bank. Stagger the
    // crests in both depth and height to avoid a band of matching tangents.
    for(int I=0;I<16;++I)
    {
        const double Mid=(I+.5)/16.,Phi=I*2.39996+Sign*1.17;
        const double Bend=FMath::Cos(Phi),Turn=FMath::Sin(Phi);
        const double Lift=3.15*Bend+1.27*Sign+2.44*FMath::Sin(12.73*Mid);
        const double Slope=Sign*(1.-Mid*Mid);
        auto Plume=[&](double K,double T){
            const double U=Mid+(.117+.034*Turn)*(K-.5)*(1.-.91*T*T),S=U*U;
            const double F=FMath::Sin(T*UE_DOUBLE_PI);
            const double X=6.14*U-.28;
            const double Z=4.96+1.36*FMath::Sin(3.84*U)-1.75*S;
            const double Arch=FMath::Sin(K*UE_DOUBLE_PI);
            const double Ripple=FMath::Sin(T*9.72+Phi);
            const double Side=FMath::Sin(6.43*Mid+.71*Sign);
            return PearlPath(T,
                Pt(X,Relief(true,X,Z)-.39-.66*S,Z),
                Pt(.42+8.54*U+.24*Turn,12.67-4.34*S+.45*Bend,9.74-2.17*S+.89*Turn),
                Pt(10.98*U+1.12*Side+.74*Bend,12.51-5.37*S+.78*Turn,14.86-4.24*S+1.27*Turn),
                Pt(14.03*U+.97*Slope-1.97*Side+.83*Turn,9.04-6.31*S+1.67*Bend,21.08-6.76*S+.5*Lift),
                Pt(16.81*U+2.08*Slope+1.96*Side+1.31*Bend,2.68-5.36*S+2.11*Turn,28.66-9.14*S+.84*Lift),
                Pt(16.39*U+4.38*Slope+2.27*Turn-1.95*Side,-6.35-4.01*S+2.32*Bend,34.57-11.46*S+Lift))+
                Pt(.42*Ripple+.39*Arch*Bend,.63*Arch+.49*Ripple,.47*Bend*Arch)*F;
        };
        auto Surface=[&](double,double T){return Pt(.19+.57*Mid,1.-.46*T,.14+.72*T);};
        Comb(Plume,Surface,49811+3*I+Sign,11+((I*11+Sign+1)%15),40,.44,6,.45);
    }
    Filaments(TrainStart,82421+Sign,.14,1.04);
}
