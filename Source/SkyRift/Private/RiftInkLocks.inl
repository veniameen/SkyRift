// Neutral dark form. Reference 69:55.44. The inner locks stop just below
// the outer corners. Longer ones sweep away before reaching the lobes.
void InkFrame(int Sign)
{
    InkOnly=true;
    FrameSide=Sign;
    const double D=Sign<0?1.:0.;
    const double Stagger=Sign*.18;
    auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
    auto Front=[&](double K,double T){return Pt(.09+.46*K,1.,.32-.46*T);};

    // Roots meet across a shallow widow's peak. Comb laterally under the
    // main wave, with a slightly different hairline on the two sides.
    auto Base=[&](double U,double T)
    {
        const double X=-.061+5.33*U;
        const double Z=4.42+1.05*FMath::Sin(3.76*U)+.013*FMath::Sin(41.*U+D);
        const V A=Pt(X,Relief(false,X,Z)+.052,Z);
        const V B=Pt(X+1.34,12.41-1.53*U,6.56-1.16*U);
        const V Q=Pt(4.31+2.17*U,12.21-2.2*U,6.46-2.29*U);
        // Tuck the edge beneath the temple so no horizontal cut is exposed.
        const V E=Pt(5.56+2.18*U,7.77-4.92*U,1.01-1.91*U+.21*FMath::Sin(26.*U));
        return Curve(A,B,Q,E,T);
    };
    Comb(Base,Front,147+Sign,76,18,1.59,40,.118);

    // Narrow, uneven feathering between the roots and the temple. Each
    // short hair leaves the scalp at a different point under the main wave.
    FRandomStream Roots(1181+Sign);
    for(int I=0;I<346;++I)
    {
        const double X=Roots.FRandRange(-.16f,3.98f);
        const double H=Roots.FRandRange(.03f,.211f);
        const double R=Roots.FRandRange(.003f,.0095f);
        const double Z=4.62+1.01*FMath::Sin(.683*FMath::Abs(X))-.061*FMath::Cos(2.17*X+D)-H;
        const double Length=Roots.FRandRange(.47f,1.02f);
        const double Sweep=Roots.FRandRange(.055f,.71f);
        auto RootTip=[&](double K,double T){
            const double W=(2.*K-1.)*R*FMath::Sin(T*3.14159);
            return Pt(X+Sweep*T*T+W+.12*T,11.76+.42*T-.082*X*X,Z+Length*T);
        };
        Comb(RootTip,Front,31107+3*I+Sign,1,6,.009,0,0.,.39);
    }

    FRandomStream Random(4121+Sign);
    for(int I=0;I<134;I++)
    {
        const double U=Random.FRandRange(.015f,.977f);
        const double RootLength=Random.FRandRange(.027f,.18f);
        const double Width=Random.FRandRange(.005f,.017f);
        const double Arch=Random.FRandRange(.03f,.114f);
        auto Baby=[&](double K,double T)
        {
            const double X=5.21*U+T*(1.17+.42*U)+(K-.5)*Width*2.*FMath::Sin(3.14*T);
            const double Z=4.4+.86*FMath::Sin(3.76*U)-RootLength+T*(1.21+RootLength-.89*U);
            return Pt(X,Relief(false,X,Z)+Arch+.77*T,Z);
        };
        Comb(Baby,Front,245+3*I+Sign,1,8,.014,0,0.);
    }

    // A soft transition replaces the two straight edges of the part.
    // These short hairs overlap across the centre and sink under the wave.
    for(int I=0;I<59;I++)
    {
        const double X=Random.FRandRange(-.21f,1.51f);
        const double Height=Random.FRandRange(.04f,.46f);
        const double Width=Random.FRandRange(.006f,.029f);
        auto Part=[&](double K,double T)
        {
            const double W=(K-.5)*Width*2.*FMath::Sin(3.14*T);
            const double Z=4.34+.42*FMath::Abs(X)+.33*Height;
            const V A=Pt(X,Relief(false,X,Z)+.08,Z);
            const V B=Pt(X+.25+W,11.67,4.67+Height+.69*X);
            const V Q=Pt(1.47+.71*X+W,11.13,5.83+Height+W+.6*D);
            const V E=Pt(3.08+X,8.17,6.11+Height);
            return Curve(A,B,Q,E,T);
        };
        Comb(Part,Front,1782+I*3+Sign,1,13,.018,0,0.);
    }

    // Set a recessed lock across the part, behind the interlaced roots.
    // It occludes the sky through the cleft when the head pitches down.
    if(Sign>0)
    {
        auto Nest=[&](double K,double T)
        {
            const double X=(K-.5)*(9.7+1.6*T);
            const double RootZ=4.74+.84*FMath::Sin(.713*FMath::Abs(X))+.026*FMath::Sin(X*36.7);
            const double Depth=11.26-.12*X*X;
            return Curve(V(X,Depth,RootZ),V(X*1.04,Depth+.48,RootZ+1.28),
                         V(X*1.11,10.8-.11*X*X,8.65),V(X*1.27,5.77-.1*X*X,9.94),T);
        };
        Comb(Nest,Front,4938,102,17,1.9,32,.08,.19);
        auto Bed=[&](double K,double T)
        {
            const double Width=(K-.5)*(3.45+2.7*T);
            const double Distance=FMath::Abs(Width);
            const double Centre=1.-rift::sstep(.04f,.55f,float(Distance));
            const double Round=FMath::Sqrt(Width*Width+.015)-.122474487;
            const double Peak=4.745+.47*Distance+Centre*(.47*(Round-Distance)-.12);
            return Curve(V(Width,11.63-.1*Width*Width,Peak),V(Width-.21,11.996,6.49),
                         V(Width+.31,9.4,8.91),V(Width,3.8,10.34),T);
        };
        Comb(Bed,Front,427,24,16,.47,8,.074);
    }

    // Keep the roots continuous where the brow turns into the forelock.
    // The ends go under the next arc instead of cutting across the skin.
    auto ArchRoot=[&](double K,double T)
    {
        const double X=.18+3.99*K;
        const double Z=4.57+.998*FMath::Sin(3.21*K)+.012*FMath::Sin(41.47*K);
        const V A=Pt(X,11.37-.076*X*X,Z);
        const V B=Pt(X+.67,12.21-.033*X*X,Z+.94);
        const V Q=Pt(3.03+2.83*K,11.87-.051*X*X,7.3-.91*K);
        return Curve(A,B,Q,Pt(4.21+2.15*K,8.48,6.7-1.71*K),T);
    };
    Comb(ArchRoot,Front,5177+Sign,62,14,.91,26,.091,.53);

    // The part opens into a low arch, then divides at the brow. The locks
    // close to the nose are fine enough to leave the eye and cheek clear.
    for(int I=0;I<9;I++)
    {
        const double M=(I+.5)/9.,Phase=I*4.76+.74*D;
        const double Wave=FMath::Sin(Phase);
        const double EndZ=I<2?.29+Wave*.73:-1.14+.95*Wave-.23*D;
        const double EndX=I<2?4.62+.26*D+.19*Wave:5.78+1.22*M+.34*Wave;
        auto Bang=[&](double K,double T)
        {
            const double Split=rift::sstep(.315f,1.f,float(T));
            const double Width=(.161-.1598*Split);
            const double U=M+Width*(K-.5);
            const V A=Pt(-.23+.46*U+.21*Wave,9.86-4.33*U,4.88+4.53*U);
            const V B=Pt(1.48+3.33*U,12.94-3.45*U,6.93+4.91*U+Stagger);
            const V Q=Pt(4.44+3.73*U,12.99-4.67*U,6.53+1.21*U);
            const V E=Pt(4.42+2.98*U+.15*Wave,11.31-2.74*U,2.1-.38*U);
            const V G=Pt(5.23+1.87*U+.23*Wave,10.72-3.13*U,.64+.48*Wave);
            const double Trail=FibresOut?(I<2?.53:1.55+.57*Wave+.42*D):0.;
            const V H=Pt(EndX+.013*K-.18*Trail,10.12-2.6*U-.37*Trail,EndZ-Trail);
            const V Line=T<.61?Curve(A,B,Q,E,T/.61):Curve(E,E+(E-Q)*.325,G,H,(T-.61)/.39);
            const double Bend=FMath::Sin(3.14159265*T);
            return Line+Pt(.13,.21,.068)*(Bend*(.63*Wave+.44*FMath::Sin(3.14*K)));
        };
        auto Facing=[&](double,double T){return Front(M,T);};
        Comb(Bang,Facing,712+I*3+Sign,13,28,.38,17,.32);
        // Stray hairs cross the seams between bundles. They bend away from
        // the main surface and rejoin it with individually staggered tips.
        FRandomStream LooseRandom(2247+I*3+Sign);
        for(int J=0;J<17;J++)
        {
            const double Width=LooseRandom.FRandRange(.006f,.018f);
            const double Lane=LooseRandom.FRandRange(.02f,.97f);
            const double End=LooseRandom.FRandRange(.83f,1.f);
            const double Flutter=LooseRandom.FRandRange(-.18f,.15f);
            const double Drift=LooseRandom.FRandRange(.057f,.24f);
            auto Thread=[&](double K,double T)
            {
                const double Fade=FMath::Sin(T*3.14159265);
                const double Radius=(2.*K-1.)*Width*Fade;
                const double Turn=FMath::Min(1.,T*2.1);
                const double Motion=Flutter*FMath::Sin(4.14*T+J*2.75);
                const double Out=Motion*Fade+Radius;
                return Bang(Lane,T*End)+Pt(Out*Turn,Fade*(Drift+.04*Motion),Out*(1.-Turn)+Flutter*T*T);
            };
            Comb(Thread,Facing,2443+I*40+2*J+Sign,1,25,.016,0,0.,J%4==0?2.36:.54);
        }
    }

    // Fine overlaid hairs bridge the separate locks. Their path follows a
    // continuous arc from the part across the brow to the side of the eye.
    for(int I=0;I<92;I++)
    {
        const double U=(I+Random.FRandRange(0.f,1.f))/92.;
        const double R=Random.FRandRange(.005f,.011f);
        const double Lift=Random.FRandRange(-.054f,.055f);
        const double End=Random.FRandRange(.67f,1.f);
        const double Lane=FMath::Sin(17.8*U+Stagger);
        const double Catch=FMath::Pow(.5+.5*FMath::Sin(I*4.394+Sign),3.);
        auto Arc=[&](double K,double T)
        {
            const double W=(2.*K-1.)*R*FMath::Sin(3.14*T);
            const double H=T*(.74+.26*End);
            const V A=Pt(.23+.38*U,11.62+.23*U,4.69+.48*U);
            const V B=Pt(1.56+1.12*U,14.32,6.72+1.58*U);
            const V Q=Pt(3.86+1.42*U,13.96,6.63+1.72*U+.024*Lane);
            const V E=Pt(4.32+1.38*U,12.25,4.08+.41*U);
            const V G=Pt(4.58+1.28*U,11.68,1.03+.23*Lane);
            const V Tip=Pt(4.12+1.69*U+.11*Lane,11.39-.79*U,.19+.45*Lane-.98*U+Lift*6.);
            const V Line=H<.55?Curve(A,B,Q,E,H/.55):Curve(E,E+(E-Q)*.48,G,Tip,(H-.55)/.45);
            const double Roll=rift::sstep(.25f,.54f,float(H));
            return Line+Pt(W*Roll,Lift,W*(1.-Roll)+Lift*.091);
        };
        Comb(Arc,Front,5816+I*3+Sign,1,39,.016,0,0.,.017+.97*Catch,StrandFinish::Part);
    }

    // Let fine hairs describe the full bend of the part, including a few
    // that cross gaps in the heavier locks. Keep each family on a common
    // guide but break the hard edge of the lock with varying length.
    FRandomStream Plies(74335+Sign);
    for(int I=0;I<184;++I)
    {
        const double Bundle=double(I/23)/7.;
        const double Lane=(I%23+Plies.FRand())/23.-.5;
        const double U=Bundle+.16*Lane;
        const double Drift=Plies.FRandRange(-.011f,.013f);
        const double High=Plies.FRandRange(.004f,.0095f);
        const double Wave=FMath::Sin(7.84*Bundle+.81*D);
        const double End=Plies.FRandRange(.7f,1.f);
        auto Filament=[&](double K,double T)
        {
            const double R=T*End;
            const double Y=12.08-1.08*U+Drift;
            const V A=Pt(.28+.88*U,11.87+.28*U,4.78+.49*U);
            const V B=Pt(1.6+1.4*U,13.36,6.18+1.64*U+.15*Stagger);
            const V Q=Pt(4.15+1.43*U,Y+1.14,6.81+1.51*U);
            const V E=Pt(4.59+1.46*U,Y,3.55+.19*Wave);
            const V G=Pt(4.87+1.62*U+.33*Wave,Y-.24,.73+.22*Lane);
            const V H=Pt(4.41+2.18*U+.27*Wave,Y-1.74,.01-1.77*U+Lane*.74);
            const V Line=R<.55?Curve(A,B,Q,E,R/.55):Curve(E,E+(E-Q)*.57,G,H,(R-.55)/.45);
            const double W=FMath::Sin(T*3.14159265)*((2.*K-1.)*High+Drift*FMath::Sin(5.1*R+I));
            const double Turn=rift::sstep(.22f,.48f,float(R));
            return Line+Pt(W*Turn,.035*Wave,W*(1.-Turn));
        };
        Comb(Filament,Front,76217+I*3+Sign,1,34,.018,0,0.,I%13==0?2.45:.74,StrandFinish::Edge);
    }

    // Very few hairs reach the jaw. They separate from the temple at eye
    // level then regroup above the cheekbone.
    for(int I=0;I<38;I++)
    {
        const double U=Random.FRandRange(0.f,1.f);
        const double Reach=Random.FRandRange(.4f,1.f);
        const double Width=I%11==0?.028:Random.FRandRange(.005f,.013f);
        const double Sway=Random.FRandRange(-.32f,.33f);
        auto Fine=[&](double K,double T)
        {
            const V A=Pt(4.19+1.07*U,10.91,4.96);
            const V B=Pt(5.79+1.28*U,12.27,3.98);
            const V Q=Pt(5.73+1.28*U+Sway,10.8,-1.47+.31*D);
            const V E=Pt(6.09+.49*U-.13*D+.21*Sway,9.81,-.74-2.13*Reach+.27*D);
            const double Amplitude=FMath::Sin(3.14159*T);
            return Curve(A,B,Q,E,T)+Pt((K-.5)*Width*2.*Amplitude,.04*Amplitude,0.);
        };
        Comb(Fine,Front,1900+3*I+Sign,1,23,.012,0,0.);
    }

    if(FibresOut)
    {
        // Loose temple strands pass in front of the ear, then curl in
        // towards the cheek. Break up both the tips and the reflected strip.
        FRandomStream Loose(29151+Sign);
        for(int I=0;I<19;++I)
        {
            const double M=(I+.5)/19.;
            const double Var=Loose.FRandRange(-.35f,.35f);
            const double Reach=Loose.FRandRange(2.36f,5.55f);
            const double Rise=Loose.FRandRange(-.23f,.27f);
            const double Wave=Loose.FRandRange(-.71f,.65f);
            auto Drift=[&](double K,double T)
            {
                const double U=M+(K-.5)*.136;
                const V A=Pt(.71+.34*U,11.02-.57*U,5.51+1.74*U);
                const V B=Pt(3.12+1.79*U,13.21,7.53+2.36*U+Rise);
                const V Q=Pt(4.44+2.11*U,12.65-1.42*U,6.31+1.21*U+Wave);
                const V E=Pt(4.89+1.89*U+Var,11.55-1.63*U,2.77+.39*Wave);
                const V G=Pt(4.97+2.61*U+.48*Wave,10.26-2.53*U,-1.23+Rise);
                const V H=Pt(5.23+1.68*M+.81*Wave,8.78-2.13*M,-Reach-.6*M-.45*D);
                const V Line=T<.53?Curve(A,B,Q,E,T/.53):Curve(E,E+(E-Q)*.57,G,H,(T-.53)/.47);
                return Line+Pt(.11,.23,.14)*(FMath::Sin(3.14*T)*FMath::Sin(9.2*T+I*1.72));
            };
            Comb(Drift,Front,51741+Sign+3*I,I%4==0?6:3,33,.087,1,.065);
        }
        // Longer waves backlit along the neck split away from the mass.
        for(int I=0;I<11;I++)
        {
            const double Phase=I*2.39+D;
            const double M=(I+.5)/11.,Bend=FMath::Sin(Phase);
            auto Curl=[&](double K,double T)
            {
                const double U=M+.132*(K-.5);
                const V A=Pt(6.14+.77*U,-2.97-1.51*U,3.55);
                const V B=Pt(7.21+2.9*U,-6.84-.91*U,-2.61);
                const V Q=Pt(7.29+1.97*U,-4.37-1.33*U,-9.87-1.74*Bend);
                const V E=Pt(10.18+2.51*U+1.16*Bend,-1.91-4.9*U,-11.31+1.62*Bend-1.47*U);
                const V G=Pt(12.32+2.84*M,-4.21-6.34*U,-11.28+2.16*Bend);
                const V H=Pt(14.74+1.66*M,-9.41-5.24*U,-15.73+2.41*Bend);
                return (T<.64?Curve(A,B,Q,E,T/.64):Curve(E,E+(E-Q)*.48,G,H,(T-.64)/.36))
                     + Pt(.32,.43,.52)*(FMath::Sin(3.14*T)*FMath::Sin(5.2*T+Phase));
            };
            Comb(Curl,Front,57100+Sign+3*I,5,29,.17,4,.21);
        }
    }

    // A soft wave covers the upper helix and turns away from the face.
    // The loose ends are staggered so the lobes emerge under the wave.
    for(int I=0;I<11;I++)
    {
        const double M=(I+.5)/11.,Angle=I*5.15+1.84*D;
        const double Drift=FMath::Sin(Angle);
        const double Sway=Random.FRandRange(-.47f,.49f);
        const double Helix=rift::sstep(.10f,.22f,float(M))*(1.-rift::sstep(.67f,.81f,float(M)));
        auto Temple=[&](double K,double T)
        {
            const double Narrow=rift::sstep(float(.31+.17*Helix),float(.88+.04*Helix),float(T));
            const double U=M+(K-.5)*(.192-.191*Narrow);
            const V A=Pt(1.48+2.63*U,6.12-3.68*U,7.88+.67*U);
            const V B=Pt(6.7+1.93*U,12.55-3.22*U,7.38+.77*Drift);
            const V Q=Pt(5.96+2.89*U,10.83-3.25*U,2.41+.81*U);
            const V E=Pt(6.21+2.63*U+.15*Drift,9.23-3.03*U,.52+.29*Drift-.46*Helix);
            // A short inner fringe follows the temple. Sweep the outer locks
            // past the helix, so that they don't end in a row at its edge.
            const double Sweep=rift::sstep(.22f,.79f,float(M));
            const double Tuft=FMath::Sin(6.71*K+Angle)*.44+(K-.5)*.81;
            const V G=Pt(6.38+3.02*U+.14*Sway+.42*Sweep,7.33-4.18*U+.45*Helix,
                         -1.13+.31*Drift-.27*Helix+.82*Sweep);
            const V H=Pt(6.31+2.42*M*M+.24*Sway+Sweep*(2.58+.91*Drift+.32*Tuft),
                         6.76-6.09*M-Sweep*(4.17+.54*D),
                         -2.52+.71*Drift-.71*Helix-2.27*Sweep+Tuft);
            const V Line=T<.61?Curve(A,B,Q,E,T/.61):Curve(E,E+(E-Q)*.36,G,H,(T-.61)/.39);
            const double Bend=FMath::Sin(3.14*T);
            return Line+Pt(.11,.38,.16)*(Bend*(FMath::Sin(3.14*K)+.63*Drift));
        };
        Comb(Temple,Front,2406+I*3+Sign,9,28,.32,10,.33);
        for(int J=0;J<10;J++)
        {
            const double Shift=Random.FRandRange(-.31f,.54f);
            const double Length=Random.FRandRange(.67f,1.12f);
            const double Width=Random.FRandRange(.005f,.017f);
            auto Taper=[&](double K,double T)
            {
                const double R=FMath::Sin(3.14*T);
                const double W=2.*(K-.5)*Width*R;
                const double Loosen=rift::sstep(.44f,.98f,float(T));
                return Temple(.23+.063*J,T)+Pt(W+.75*Shift*Loosen,.18*R,
                    -1.86*Loosen*(Length-.51)+.33*Shift*T+.16*FMath::Sin(J*7.1)*R);
            };
            Comb(Taper,Front,2210+I*31+J*2+Sign,1,18,.013,0,0.,J%3==0?1.71:.12);
        }
    }

    // Keep a narrow point in front of each ear. A handful of longer hairs
    // describe its curve. The heavier outer locks rise over the ear and
    // join the receding wave, leaving the lobes and cheek marks visible.
    for(int I=0;I<13;++I)
    {
        const double U=(I+.5)/13.,Phase=2.287*I+.73*D;
        const double Sweep=rift::sstep(.32f,.87f,float(U));
        const double Curl=FMath::Sin(Phase);
        const double Reach=I==1?8.23+.72*D:I==3?7.18-.48*D:I==5?5.39+.32*D:
            3.34+1.17*FMath::Cos(Phase)+.57*D+.85*Sweep;
        auto Loop=[&](double K,double T){
            const double Taper=rift::sstep(.37f,.94f,float(T));
            const double M=U+(K-.5)*.162*(1.-.98*Taper);
            const double Split=.91*(K-.5)+.47*FMath::Sin(Phase+6.28*K);
            const V A=Pt(3.37+1.67*M,8.35-1.42*M,6.11-.86*M);
            const V B=Pt(5.58+1.84*M,11.67-1.46*M,6.31-1.57*M);
            const V C0=Pt(6.32+2.68*M,9.78-2.67*M,2.1+.77*Sweep);
            const V E=Pt(6.16+2.75*M+.14*Curl,8.33-2.92*M,-.48+.85*Sweep);
            const V G=Pt(6.74+1.71*M+.26*Curl+1.41*Sweep,7.34-3.11*M,
                         -Reach*.69+.71*Sweep);
            const V H=Pt(5.94+1.74*U+.36*Curl+Sweep*(3.92+.83*Curl+.47*Split),
                         7.53-2.32*U-6.89*Sweep,-Reach+1.28*Split);
            const V Guide=T<.49?Curve(A,B,C0,E,T/.49):Curve(E,E+(E-C0)*.55,G,H,(T-.49)/.51);
            return Guide+Pt(.11,.18,.13)*(FMath::Sin(T*UE_DOUBLE_PI)*FMath::Sin(Phase+T*5.7));
        };
        Comb(Loop,Front,61981+I*3+Sign,I==1?6:9,30,.23,5,.16);
        if(FibresOut)
        {
            FRandomStream Loose(36191+Sign+I*149);
            for(int J=0;J<17;++J)
            {
                const double Lane=Loose.FRandRange(.04f,.96f);
                const double Drift=Loose.FRandRange(-.21f,.33f);
                const double Fall=Loose.FRandRange(-.26f,1.89f);
                auto Needle=[&](double,double T){
                    const double Free=rift::sstep(.42f,1.f,float(T));
                    const double Lift=FMath::Sin(T*UE_DOUBLE_PI);
                    return Loop(Lane,T)+Pt((Drift+.12*Curl)*Free+.23*Lift*Curl,
                        .24*Lift+.062*Free,-Fall*Free);
                };
                Comb(Needle,Front,80117+3*J+I*71+Sign,1,29,.012,0,0.,.21,StrandFinish::Edge);
            }
        }
    }

    // A continuous curve rolls over the upper helix and bends back into
    // the mane. Shorter accents separate from the wave along its top.
    for(int I=0;I<16;I++)
    {
        const double H=(I+.5)/16.,Phase=I*4.232+1.74*D;
        const double Curl=FMath::Sin(Phase);
        const double Length=Random.FRandRange(.82f,1.06f);
        auto Wing=[&](double K,double T)
        {
            const double U=H+(K-.5)*(.112-.111*rift::sstep(.27f,.92f,float(T)));
            const double Wave=FMath::Sin(3.14159*T);
            const double Flow=FMath::Sin(U*8.6+1.12*D);
            const V A=Pt(1.38+4.77*U,5.63-8.73*U,8.17-2.84*U);
            const V B=Pt(6.86+4.27*U,11.19-6.01*U,9.18-3.44*U+.64*Flow);
            const V Q=Pt(7.29+3.68*U,9.24-8.2*U,4.29+1.27*Flow+.78*U);
            const V E=Pt(7.94+3.47*U,6.75-9.83*U,1.13+.88*Flow+.17*U);
            const V G=Pt(10.94+2.42*U+Curl,-1.13-12.14*U,-5.17+1.67*Flow);
            const V End=Pt(9.14+2.14*U+1.38*Curl,-15.6-13.14*U,-12.65*Length-1.71*U+1.86*Curl);
            const V Line=T<.45?Curve(A,B,Q,E,T/.45):Curve(E,E+(E-Q)*.79,G,End,(T-.45)/.55);
            return Line+Pt(.29,.32,.11)*(Wave*FMath::Sin(3.14159*K))
                       +Pt(.36,.43,.63)*(T*FMath::Sin(7.16*T+Phase))
                       +Pt(.71*Curl,-2.62,-1.34+.87*FMath::Sin(17.92*T+Phase))
                       *((I%4==1?1.:.25)*rift::sstep(.56f,.92f,float(T)));
        };
        auto Facing=[&](double,double T){return Pt(.52+H*.47,.94-H*.73,.35-.74*T);};
        Comb(Wing,Facing,897+I*3+Sign,9,30,.46,13,.47,.74);
    }
    // Each plume separates into three unequal locks. Detached filaments
    // follow their own lock over the ear, then peel off on the return bend.
    for(int I=0;I<9;I++)
    {
        const double Band=double(I/3),Offset=I%3-1.;
        const double Rise=2.19-2.33*Band+.47*Offset+.47*D;
        const double Spread=Random.FRandRange(-.52f,.71f);
        const double Rake=Random.FRandRange(-.92f,1.13f);
        const double Reach=13.13+1.41*Band+Spread-.69*D;
        auto Accent=[&](double K,double T)
        {
            const double Wave=FMath::Sin(3.14159*T);
            const double Fold=FMath::Sin(3.14159*K)*Wave;
            const double W=(K-.5)*(2.06-.63*FMath::Abs(Offset))*(1.-.998*rift::sstep(.56f,1.f,float(T)));
            const V A=Pt(4.01,5.76,8.15-.72*Band);
            const V B=Pt(7.87+.42*W,10.32-1.36*Band,8.63+W);
            const V Q=Pt(8.67+.55*Band+.82*W,6.17-1.32*Band,4.27+.63*Rise+W);
            const V E=Pt(10.49+.43*Band+.83*W,3.54-1.51*Band,1.92+Rise+.94*W);
            const V G=Pt(Reach-.94+W,-2.14-1.31*Band,-1.37+Rise+.71*W+Rake);
            const double Fan=FibresOut?3.14+1.21*Band+Spread+.91*D:0.;
            const V End=Pt(Reach-.64*Offset+Fan,-6.13-1.72*Band+Rake,Rise-7.73+1.77*Rake-1.29*Band+2.73*D+.33*Fan);
            const V Line=T<.49?Curve(A,B,Q,E,T/.49):Curve(E,E+(E-Q)*.91,G,End,(T-.49)/.51);
            return Line+Pt(.11,.29,.12)*Fold+Pt(.18,.37,.31)*(Wave*FMath::Sin(6.4*T+Spread+Band+D))
                +Pt(.36,.091,.09)*(Fan*Wave*T);
        };
        Comb(Accent,Front,21246+3*I+Sign,7,26,.25,10,.31,.71);
        for(int J=0;J<10;J++)
        {
            const double U=Random.FRandRange(.02f,.98f);
            const double Drift=Random.FRandRange(-.77f,.94f);
            const double Radius=Random.FRandRange(.005f,.015f);
            const double Trail=Random.FRandRange(-.91f,1.52f);
            auto Wisp=[&](double K,double T)
            {
                const double W=(K-.5)*2.*Radius*FMath::Sin(3.14159*T);
                const double S=T*FMath::Sin(4.7*T+Drift);
                return Accent(U,T)+Pt(.76*W+.61*Drift*S+Trail*T*T,.43*T,-.51*Trail*T*T+W+Drift*S);
            };
            Comb(Wisp,Front,1759+31*I+J*3+Sign,1,24,.013,0,0.,J%4==0?1.71:.38);
        }
    }

    // The lower locks split just behind the lobe and trace S curves into
    // the train. Leave air between groups and stagger their inflections.
    if(FibresOut)
    {
        // Wind pulls a sparse outer layer away from the back of the ear.
        // Fan the tips laterally, with negative space between the flights.
        FRandomStream Air(12371+Sign);
        for(int I=0;I<22;++I)
        {
            const double Band=(I+.5)/22., Curl=FMath::Sin(9.4*Band+1.4*D);
            const double Angle=Air.FRandRange(-.92f,1.34f);
            const double Exit=Air.FRandRange(15.31f,20.72f);
            auto Feather=[&](double K,double T)
            {
                const double U=Band+.11*(K-.5);
                const V A=Pt(5.23,7.36-3.1*U,6.52+1.81*U);
                const V B=Pt(7.64+2.13*U,10.22-4.08*U,6.96+.93*Angle);
                const V Q=Pt(8.71+3.17*U,8.51-5.17*U,1.11+3.61*U+Angle);
                const V E=Pt(10.6+2.06*U,6.25-5.21*U,-1.28+3.8*U+Angle);
                const V G=Pt(14.57+3.86*U,1.43-6.1*U,-5.31+5.23*U+2.71*Curl);
                const V H=Pt(Exit+1.67*Curl,-6.22-5.51*U,-10.61+6.53*U+2.2*Angle);
                const V Line=T<.47?Curve(A,B,Q,E,T/.47):Curve(E,E+(E-Q)*.78,G,H,(T-.47)/.53);
                return Line+Pt(.42,.23,.49)*(FMath::Sin(T*3.14)*FMath::Sin(5.71*T+I*1.94));
            };
            Comb(Feather,Front,69320+Sign+3*I,I%3==0?9:4,31,.19,4,.34);
        }
    }
    for(int I=0;I<9;++I)
    {
        const double Band=double(I/3),U=Band*.5,Offset=I%3-1.;
        const double Phase=Band*2.39+1.12*D+.33*Offset;
        const double Curl=FMath::Sin(Phase), Drift=FMath::Cos(Phase);
        const double Lift=Random.FRandRange(-1.41f,1.43f);
        auto Curtain=[&](double K,double T)
        {
            const double Width=(K-.5)*(.96-.32*FMath::Abs(Offset))*(1.-.997*rift::sstep(.22f,.95f,float(T)));
            const double M=.45*Offset+Width;
            const V A=Pt(5.96+2.16*U+M,2.01-4.1*U,5.08+.91*Drift);
            const V B=Pt(8.23+4.16*U+M,-3.18-2.52*U,2.49-.74*Curl);
            const V Q=Pt(6.91+4.23*U+M,-5.22-1.21*U,-2.62-.82*Drift);
            const V E=Pt(7.54+3.93*U+M,-4.78-1.21*U,-7.32+.94*Curl+Width);
            const V G=Pt(8.44+4.61*U+M,-2.94-6.1*U,-12.56-.46*D+1.11*Drift+Width);
            const V H=Pt(12.28+1.77*U+1.11*Curl,-12.41-6.62*U+2.31*Lift,-17.35+1.4*Drift-2.44*U+Lift);
            const V Line=T<.48?Curve(A,B,Q,E,T/.48):Curve(E,E+(E-Q)*1.03,G,H,(T-.48)/.52);
            return Line+Pt(.11,.24,.14)*(FMath::Sin(K*3.14159)*FMath::Sin(T*3.14159))
                       +Pt(.56,.31,.51)*(T*FMath::Sin(9.21*T+Phase))
                       +Pt(.59*Drift,-2.34,-1.81+1.07*FMath::Cos(14.55*T+Phase))
                       *((I%3==1?1.:.23)*rift::sstep(.56f,.94f,float(T)));
        };
        auto Look=[&](double,double T){return Pt(.18+.43*U,.91,.32-.63*T);};
        Comb(Curtain,Look,34079+3*I+Sign,8,30,.25,14,.32,I%4==0?1.28:.67);
    }
    // Three staggered lengths emerge under the ear. They pick up the
    // side light along their outer edge and trail rearward independently.
    for(int Layer=0;Layer<3;Layer++)
    {
        // Route the fine underlayer behind the ear, then bring it forward
        // below the lobe. Previously the roots emerged through the skin.
        const double Depth=-4.89-.63*Layer;
        for(int I=0;I<33;I++)
        {
            const double U=Random.FRandRange(-.23f,.22f);
            const double Sweep=Random.FRandRange(-.61f,.93f);
            const double Radius=Random.FRandRange(.005f,.011f);
            const double Wisp=Random.FRandRange(-.41f,.47f);
            auto Neck=[&](double K,double T)
            {
                const double W=(K-.5)*2.*Radius*FMath::Sin(3.14*T);
                const V A=Pt(6.15+.32*Layer+U,Depth,1.64);
                const V B=Pt(6.87+.18*Layer+U+W,Depth-.63,-5.47+.42*Wisp);
                const V Q=Pt(6.99+.54*Layer+U+W,Depth+3.63,-12.88+1.29*Layer+.35*Wisp+W);
                const double Reach=Layer==0?1.79:Layer==1?.09:-.78;
                const V E=Pt(10.43+.75*Layer+.75*Sweep,Depth-1.78,-10.26-Reach+.43*Wisp+.37*D+.4*Sweep);
                const double Curl=rift::sstep(.42f,.93f,float(T));
                return Curve(A,B,Q,E,T)+Pt(.21,.21,.14)*(T*FMath::Sin(T*5.82+U*2.7))
                      +Pt(W,U,.27*Wisp+W)*Curl;
            };
            Comb(Neck,Front,4671+Layer*113+I*3+Sign,1,29,.018,0,0.,I%5==0?2.36:.52,StrandFinish::Edge);
        }
    }
}

// All the ridges of the dark crown start under the forelock, fan over
// the head, then converge below the occiput. There is no separate front cap.
void InkCrown()
{
    InkOnly=true;
    for(int Sign:{-1,1})
    {
        auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
        auto Axis=[&](double U,double T)
        {
            const double Arc=1.48*U;
            return Pt(FMath::Sin(Arc),FMath::Cos(3.38*T)*FMath::Cos(Arc),FMath::Sin(3.38*T)*FMath::Cos(Arc));
        };
        auto Dome=[&](double U,double T)
        {
            const double Arc=1.51*U,S=FMath::Sin(Arc),H=FMath::Cos(Arc);
            const double Sweep=FMath::Sin(3.14159265*T);
            const V A=Pt(4.44*U,9.65-1.6*U,4.73+1.18*S);
            const V B=Pt(8.56*S,13.14-4.11*S*S,6.74+4.92*H);
            const V Q=Pt(11.04*S,6.2-3.55*S,4.03+10.81*H);
            const V E=Pt(10.52*S,-.57-2.41*S,1.84+12.17*H);
            const V G=Pt(11.17*S,-12.81+.54*S,1.41+9.81*H);
            const V L=Pt(8.13*S,-15.86+3.17*S,-3.02+5.33*H);
            const V Main=T<.49?Curve(A,B,Q,E,T/.49):Curve(E,E+(E-Q)*.89,G,L,(T-.49)/.51);
            return Main+V(.32,.08,.19)*(Sweep*FMath::Sin(5.7*T+Arc*.67*Sign));
        };
        // A low continuous layer keeps narrow gaps between the ridges dark.
        auto Lining=[&](double K,double T)
        {
            const double U=K*1.08-.04;
            return Dome(U,T)-Axis(U,T)*.31;
        };
        Comb(Lining,Axis,8457+Sign,64,28,2.71,24,.29,.12);
        if(FibresOut)
        {
            // Stagger the roots behind the widow's peak. A shallow inner arc
            // spans the occiput independently of the lofted waves above it.
            auto Roots=[&](double K,double T)
            {
                const double U=1.09*K-.06, Arc=1.525*U;
                const double S=FMath::Sin(Arc), H=FMath::Cos(Arc);
                const double X=6.43*S;
                const double Rise=1.14*FMath::Sin(3.95*U)-1.12*U*U;
                const V A=Pt(X,10.49-.094*X*X,4.59+Rise+.09*FMath::Sin(87.*K));
                const V B=Pt(8.53*S,11.69-5.31*S*S,4.75+5.25*H);
                const V Q=Pt(9.24*S,6.17-4.81*S,2.81+10.54*H);
                const V E=Pt(9.28*S,.31-2.67*S,2.33+10.78*H);
                const V G=Pt(9.61*S,-10.51+.91*S,1.63+9.91*H);
                const V L=Pt(7.23*S,-13.21+2.7*S,-4.42+6.01*H);
                return T<.5?Curve(A,B,Q,E,2.*T):Curve(E,E+(E-Q)*.91,G,L,2.*T-1.);
            };
            Comb(Roots,Axis,4793+Sign,368,27,2.71,0,.37);

            // Both sides of the nape cross the centre line before they
            // loosen. The inner fibres stay attached to the occiput even
            // when the longer, independently pivoted sections part in wind.
            auto Nape=[&](double K,double T)
            {
                const double U=1.32*K-.32, S=U*(.86+.14*U*U), W=S*S;
                const double Wave=FMath::Sin(18.9*U+1.17*Sign);
                const V A=Pt(6.88*S,-5.86,8.64-4.47*W);
                const V B=Pt(8.29*S,-14.81+3.17*W,8.75-5.03*W);
                const V Q=Pt(8.37*S-.54,-15.71+3.41*W,.42+.53*Wave);
                const V E=Pt(8.24*S-.65,-18.54+2.27*W,-5.84+.37*Wave);
                const V G=Pt(7.35*S+1.54,-23.48+1.61*W,-16.34+1.36*Wave);
                const V L=Pt(7.18*S+1.1,-28.76+1.92*Wave,-20.71+2.26*Wave);
                const V Guide=T<.5?Curve(A,B,Q,E,2.*T):Curve(E,E+(E-Q),G,L,2.*T-1.);
                return Guide+V(.34,.11,.08)*FMath::Sin(7.17*T+2.3*U*Sign)+
                       Pt(.15*Wave,.23*Wave,.0)*FMath::Sin(UE_DOUBLE_PI*T);
            };
            auto Rear=[&](double K,double T){
                return Pt(.71*K,-1.,.51-1.08*T).GetSafeNormal();
            };
            Comb(Nape,Rear,29211+Sign,158,22,1.81,10,.39);
        }
        FRandomStream Random(11846+Sign);
        for(int I=0;I<15;I++)
        {
            const double Centre=(I+.5)/15.,Phase=Random.FRandRange(0.f,6.28f);
            const double Rise=Random.FRandRange(.16f,.53f);
            const double Length=Random.FRandRange(.89f,1.f);
            auto Sweep=[&](double K,double T)
            {
                const double Width=.115-.114*rift::sstep(.62f,1.f,float(T));
                const double U=Centre+Width*(K-.5);
                const double Flow=FMath::Sin(3.14159*T);
                const double Stray=.017*FMath::Sin(6.3*T+Phase)*Flow;
                const double Crest=FMath::Sin(K*3.14159)*Rise+.18*FMath::Sin(Phase+4.7*T);
                return Dome(U+Stray,T*Length)+Axis(U,T)*(Flow*FMath::Max(.01,Crest))
                       +Pt(.53,-.89,-1.03)*(T*T*FMath::Sin(Phase));
            };
            auto Exterior=[&](double,double T){return Axis(Centre,T);};
            Comb(Sweep,Exterior,1271+I*3+Sign,12,31,.49,15,.34,1.07);
        }
        // The side wave crosses the forehead-to-crown transition, curves
        // down over the temple and lifts again on its way behind the ear.
        for(int I=0;I<8;I++)
        {
            const double M=(I+.5)/8.,Jitter=Random.FRandRange(-.35f,.34f);
            auto Crest=[&](double K,double T)
            {
                const double U=M+(K-.5)*(.213-.211*rift::sstep(.58f,1.f,float(T)));
                const double Bounce=FMath::Sin(3.14159265*T)*FMath::Sin(3.14159265*K);
                const V A=Pt(.21+2.01*U,10.12-2.91*U,5.34+2.41*U);
                const V B=Pt(3.28+1.81*U,13.37-3.51*U,9.31+4.37*U);
                const V Q=Pt(7.41+1.39*U,9.82-1.83*U,5.93+4.11*U);
                const V E=Pt(9.98+.31*U,4.8-1.67*U,6.18+2.45*U+Jitter);
                const V G=Pt(11.06-1.36*U,-3.69,7.11+3.29*U+Jitter);
                const V End=Pt(8.83-1.93*M,-10.51,.64+4.68*M+Jitter*4.7);
                const V Line=T<.55?Curve(A,B,Q,E,T/.55):Curve(E,E+(E-Q)*.76,G,End,(T-.55)/.45);
                return Line+Pt(.29,.26,.23)*(Bounce+.75*Jitter);
            };
            auto Side=[&](double,double T){return Pt(.12+1.31*T,1.-1.89*T,.41);};
            Comb(Crest,Side,14317+5*I+Sign,10,27,.51,12,.35,.76);
            // Flyaways break the edges where the wave turns back.
            FRandomStream LooseRandom(8823+5*I+Sign);
            for(int J=0;J<10;J++)
            {
                const double Width=LooseRandom.FRandRange(.009f,.028f);
                const double Shift=LooseRandom.FRandRange(-.61f,.7f);
                const double End=LooseRandom.FRandRange(.64f,.95f);
                auto Strand=[&](double K,double T)
                {
                    const double Lift=FMath::Sin(3.14*T);
                    const double W=2.*(K-.5)*Width*Lift;
                    const double Bend=Lift*Shift*FMath::Sin(T*6.8+J);
                    return Crest(.05+.098*J,T*End)+Pt(Lift*.31+Bend,.37*Lift+W,W+Bend+.16*Lift);
                };
                Comb(Strand,Side,18197+I*32+J*3+Sign,1,21,.012,0,0.,1.15);
            }
        }
    }
}

// One wind-driven half of the mane. A closed cross-section is packed into
// the nape, opens slightly in the middle and separates into tapered tips.
void InkTrain(int Sign)
{
    InkOnly=true;
    auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
    FRandomStream Random(8161+Sign);
    // Continuous guides for the whole train. Starting under the crown
    // removes the diagonal cut formed by overlapping short sections.
    auto MainFlow=[&](double U,double T)
    {
        const double Arc=3.14159265*U+.087*T*FMath::Sin(T*6.8+3.11*U);
        const double S=FMath::Sin(Arc),H=FMath::Cos(Arc);
        const V A=Pt(7.03*S,-3.84-.68*H,3.39+6.53*H);
        const V B=Pt(12.58*S,-12.01-1.87*H,2.77+9.24*H);
        const V Q=Pt(10.24*S,-18.54-3.87*H,-9.17+7.13*H);
        const V E=Pt(11.64*S,-30.33-4.28*H,-14.53+6.61*H);
        const V G=Pt(10.53*S,-51.73-5.31*H,-23.11+5.82*H);
        const V End=Pt(7.9*S,-61.34-4.21*H,-31.12+5.44*H);
        const V Main=T<.47?Curve(A,B,Q,E,T/.47):Curve(E,E+(E-Q)*.91,G,End,(T-.47)/.53);
        return Main+V(2.94,-.83,1.37)*(T*FMath::Sin(7.31*T+1.16));
    };
    auto FlowNormal=[&](double U,double T)
    {
        const double Arc=3.14159265*U;
        return Pt(FMath::Sin(Arc),(-.42+.14*T)*FMath::Cos(Arc),.87*FMath::Cos(Arc));
    };
    auto Undercoat=[&](double K,double T)
    {
        const double U=1.032*K-.016;
        const double S=T*(.76+.06*FMath::Sin(23.17*U));
        return MainFlow(U,S)-FlowNormal(U,S)*(.6+5.61*rift::sstep(.68f,1.f,float(T)));
    };
    Comb(Undercoat,FlowNormal,7262+Sign,56,27,4.19,0,.23,.05);
    for(int I=0;I<18;I++)
    {
        const double Mid=(I+.5)/18.,Theta=3.14159265*Mid;
        const double Phase=Random.FRandRange(0.f,6.283f);
        const double Curl=FMath::Sin(Phase);
        const double Length=Random.FRandRange(.89f,1.04f);
        const double Drift=Random.FRandRange(-1.32f,1.32f);
        auto Tail=[&](double K,double T)
        {
            const double Narrow=rift::sstep(.55f,1.f,float(T));
            const double U=Mid+(.09-.0894*Narrow)*(K-.5);
            const double Stray=.017*FMath::Sin(6.7*T+Phase)*T;
            const V Roll=FlowNormal(U,T);
            const double Arch=.43*FMath::Sin(3.14*K)+.63*FMath::Sin(Phase+7.11*T);
            const V Breeze=Pt(2.13*Curl,1.83*Drift,2.76*Curl+.71*Drift);
            const double Wave=rift::sstep(.27f,.47f,float(T))*rift::sstep(.81f,.53f,float(T));
            const double Lean=(I%5==1?1.:.09)*Wave;
            const V Turn=Pt(2.17*FMath::Sin(Phase+12.07*T),-1.13,1.66*FMath::Cos(Phase+9.87*T));
            return MainFlow(U+Stray,T*Length)+Roll*(Arch*FMath::Sin(3.14*T))+Breeze*(T*T)+Turn*Lean;
        };
        auto Axis=[&](double,double T){return Pt(FMath::Sin(Theta),(-.42+.14*T)*FMath::Cos(Theta),.87*FMath::Cos(Theta));};
        Comb(Tail,Axis,4624+I*3+Sign,11,34,.81,12,.91,.46);
    }
    // Long broken wisps sit just above the train rather than ending
    // abruptly at the junction between crown and shoulders.
    for(int I=0;I<11;I++)
    {
        const double Mid=(I+.5)/16.,Shift=Random.FRandRange(-.011f,.017f);
        const double Phase=Random.FRandRange(0.f,6.28f);
        const double Reach=Random.FRandRange(.47f,.84f);
        auto Nape=[&](double K,double T)
        {
            const double Radius=(K-.5)*(.097-.0967*rift::sstep(.27f,.87f,float(T)));
            const double U=Mid+Radius+Shift*FMath::Sin(4.21*T+Phase);
            const double Lift=FMath::Sin(3.14159*T)*(.51+.31*FMath::Sin(K*3.14)+.54*FMath::Sin(6.21*T+Phase));
            const double S=FMath::Sin(3.14159*U),H=FMath::Cos(3.14159*U);
            const double Rake=1.76*FMath::Sin(Phase)+.54*FMath::Sin(17.42*U);
            const V A=Pt(8.43*S,-3.14+Rake,2.39+9.31*H);
            const V B=Pt(11.08*S,-7.71+Rake,1.94+10.98*H);
            const V Q=Pt(11.44*S,-11.81+.43*Rake,.52+9.67*H);
            const V E=MainFlow(U,.26);
            const V G=MainFlow(U,Reach*.86);
            const V End=MainFlow(U,Reach);
            const V Line=T<.45?Curve(A,B,Q,E,T/.45):Curve(E,E+(E-Q)*.91,G,End,(T-.45)/.55);
            const double Crest=rift::sstep(.11f,.3f,float(T))*rift::sstep(.7f,.36f,float(T));
            const double CombRise=I%3==1?1.31:I%3==0?.79:.34;
            return Line+FlowNormal(U,T)*Lift+Pt(.41*Rake,-CombRise,.4*H)*Crest;
        };
        auto Side=[&](double,double T)
        {
            const V Guide=FlowNormal(Mid,T);
            const double Rear=.86*(1.-rift::sstep(.16f,.48f,float(T)));
            return Guide+V(0.,-Rear,0.);
        };
        Comb(Nape,Side,5112+3*I+Sign,9,28,.32,10,.46,.54);
    }
    // A few shorter locks trail behind the jaw. Their ends turn back into
    // the same current as the long hair rather than landing on the pauldron.
    for(int I=0;I<8;I++)
    {
        const double U=I/7.,Wave=Random.FRandRange(-1.53f,1.61f);
        auto Loose=[&](double K,double T)
        {
            const double Width=(K-.5)*(.69-.688*rift::sstep(.16f,.87f,float(T)));
            const V A=Pt(6.91+Width,-.4-2.7*U,3.42+3.1*U);
            const V B=Pt(9.54+2.72*Width,-4.01-6.11*U,-6.27+5.78*U);
            const V Q=Pt(11.21+2.42*Width,-13.41-4.67*U,-13.41+4.1*U+Wave);
            const V E=Pt(11.16+Wave,-31.42-13.84*U,-15.26-6.18*U+1.28*Wave);
            return Curve(A,B,Q,E,T)+Pt(.66,.34,1.53)*(T*FMath::Sin(7.81*T+Wave));
        };
        auto Side=[&](double,double T){return Pt(.97,.54,.42-T);};
        Comb(Loose,Side,7437+I*3+Sign,8,25,.39,10,.88,.84);
    }
    if(FibresOut)
    {
        // The large guides form a hollow elliptical train. Viewed along
        // its axis, the rear of the head and the neck can show through it.
        // Interleave a second fall of real hairs between the upper and
        // lower arcs. It follows the existing pivot on each side.
        auto InnerFlow=[&](double U,double T)
        {
            const double W=U*U;
            const double Sweep=FMath::Sin(6.7*T+Sign*1.1+U*2.35);
            const double Ripple=FMath::Sin(U*18.63+Sign*.9);
            const V A=Pt(5.32*U,-6.32,8.32-3.68*W);
            const V B=Pt(6.91*U,-15.27+1.6*W,8.06-4.2*W);
            const V Q=Pt(7.31*U-.68,-17.24+2.46*W,-2.05+.71*Ripple);
            const V E=Pt(8.44*U-.39,-25.1+1.7*W,-9.41+.94*Ripple);
            const V G=Pt(9.43*U+2.67,-43.1+2.4*W,-21.45+.84*Ripple);
            const V L=Pt(8.63*U-.48,-56.5+3.2*Ripple,-31.97+2.62*Ripple);
            const V Spine=T<.46?Curve(A,B,Q,E,T/.46):Curve(E,E+(E-Q)*(.54/.46),G,L,(T-.46)/.54);
            return Spine+Pt(.86*Sweep,.59*Ripple,.27*Sweep)*FMath::Sin(UE_DOUBLE_PI*T)
                +V(2.94,-.83,1.37)*(T*FMath::Sin(7.31*T+1.16));
        };
        auto BackNormal=[&](double K,double T){
            return Pt(.57*K,-1.,.53-1.11*T).GetSafeNormal();
        };
        auto Underfall=[&](double K,double T){
            return InnerFlow(1.38*K-.38,T);
        };
        Comb(Underfall,BackNormal,19361+Sign,103,30,1.12,8,.6);

        // Unequal waves peel off the nape, cross the part at staggered
        // heights and settle back into the outer guides. Keep their roots
        // behind the crown, with the old forehead and temple paths intact.
        for(int I=0;I<5;I++)
        {
            const double Centre=-.225+.228*I+.034*Sign;
            const double Phase=2.39996*I+.91*Sign;
            const double Span=.24+.074*FMath::Sin(Phase);
            const double Reach=.82+.17*FMath::Cos(Phase+.35);
            auto Lock=[&](double K,double T)
            {
                const double Roll=FMath::Sin(T*UE_DOUBLE_PI);
                const double Width=Span*(1.-.98*rift::sstep(.43f,1.f,float(T)));
                const double U=Centre+Width*(K-.5)+.182*Roll*FMath::Sin(Phase+7.82*T);
                const double Wave=FMath::Sin(Phase+6.6*T);
                const double Depth=1.23+.72*Wave+.68*FMath::Sin(UE_DOUBLE_PI*K);
                return InnerFlow(U,T*Reach)+Pt(.72*Wave,-Depth,.62*Wave)*Roll;
            };
            Comb(Lock,BackNormal,19591+I*5+Sign,7,30,.19,4,.26);
        }
    }
}
