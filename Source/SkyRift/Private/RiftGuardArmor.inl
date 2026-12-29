// v11 only, inside RiftFiligree. Boss/body.fbx, centimetres, +Y forward.
// The two sets share the animated lower panels, never the upper silhouette.
namespace GuardArmor
{
struct Forge
{
    Sheet& Cast;
    Sheet& Arc;
    bool Hot;
    const C Pitch{.021f,.005f,.013f},Steel{.116f,.048f,.061f},Smoke{.106f,.087f,.126f};
    const C Rose{.842f,.394f,.219f},Pale{.992f,.762f,.605f},Ice{.764f,.748f,.927f};
    const C Blood{.666f,.003f,.019f},Ruby{1.f,.011f,.057f};
    const C Gunmetal{.143f,.084f,.126f},Ash{.392f,.331f,.447f},Claret{.101f,.004f,.021f};
    const V Face=V::RightVector;

    // Hammer marks in the local space of the casting. Use the same
    // phase on both sides of each section seam. Reduce it on the foil so
    // long reflected light strips stay legible in a moving shot.
    static double Planish(const V& Q)
    {
        const double D=Q.X*2.7+Q.Z*3.13-Q.Y*1.94;
        return .46*FMath::Sin(D)+.31*FMath::Cos(2.81*D+Q.Y*3.89)
             +.23*FMath::Sin(3.43*Q.X+6.82*Q.Y-8.94*Q.Z);
    }

    template<class TSample> void Surface(int Rows,int Cols,int Winding,TSample Sample)
    {
        const int Base=Cast.Positions.Num(),Step=Cols+1;
        for(int I=0;I<=Rows;++I)for(int J=0;J<=Cols;++J)
        {
            Sample(double(I)/Rows,double(J)/Cols);
            if(I&&J)
            {
                const int K=Base+I*Step+J;
                if(Winding>0)Cast.Join(K,Step);
                else Cast.Faces.Append({K-Step-1,K,K-Step,K-Step-1,K-1,K});
            }
        }
        for(int I=0;I<=Rows;++I)for(int J=0;J<=Cols;++J)
        {
            const int K=Base+I*Step+J;
            const V Along=Cast.Positions[I==Rows?K:K+Step]-Cast.Positions[I?K-Step:K];
            const V Across=Cast.Positions[J==Cols?K:K+1]-Cast.Positions[J?K-1:K];
            Cast.Normals[K]=V::CrossProduct(Along,Across).GetSafeNormal()*Winding;
        }
    }

    // One wide face rolls into two narrow polished cuts. The centre of a
    // pierced rib has a translucent red lining under the dark metal lips.
    template<class TLine> void Chase(TLine Line,double Width,double Depth,C Edge,
                                    double Fire=0.,int Steps=29,V Out=V::RightVector)
    {
        constexpr double Cut[]={-1.,-.92,-.765,-.62,-.51,-.39,-.07,.27,.54,.67,.794,.946,1.};
        constexpr double Camber[]={-.18,.44,.72,.69,.31,.52,.67,.72,.94,1.,.945,.58,-.18};
        constexpr float Shine[]={.03f,.67f,1.f,.13f,.016f,.051f,.115f,.31f,.58f,1.f,.72f,.13f,.025f};
        for(int I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            const V At=Line(T);
            const V D=(Line(FMath::Min(1.,T+.001))-Line(FMath::Max(0.,T-.001))).GetSafeNormal();
            const V U=V::CrossProduct(Out,D).GetSafeNormal(),N=V::CrossProduct(D,U);
            const double Tool=Planish(At);
            const double Twist=.21*FMath::Sin(6.7*T+Width)+.057*FMath::Sin(79.4*T+5.34*Width)+.089*Tool;
            const double Press=.007+FMath::Pow(FMath::Max(.0,FMath::Sin(UE_DOUBLE_PI*T)),.73)*(.69+.56*T);
            for(int J=0;J<13;++J)
            {
                const double Delta=(Camber[FMath::Min(12,J+1)]-Camber[FMath::Max(0,J-1)])/
                    (Cut[FMath::Min(12,J+1)]-Cut[FMath::Max(0,J-1)]);
                const double Slope=Delta*Depth/Width+Twist+.119*Tool*Cut[J];
                const double Glint=.41+.59*FMath::Square(FMath::Cos(6.83*T+1.93*Cut[J]+Depth));
                const bool Lit=J>=5&&J<=7&&Fire>0.;
                const double Mark=.46+.231*FMath::Sin(45.1*T+Cut[J]*3.67)
                    +.17*FMath::Cos(83.3*T-32.4*Cut[J])+.098*FMath::Sin(71.3*T+J*2.39);
                const float Buff=Shine[J]*float(.626+.42*Mark+.138*Tool);
                const float PlateTone=float((.066+.062*Tool+.046*Mark)*(Hot?1.:.56));
                const C Hue=Lit?(J==6?Ruby:Blood)*float(.57+.41*Mark):Pitch*(1.f-Buff)+Edge*(Buff+PlateTone);
                const V Pt=At+U*(Width*Press*Cut[J])+N*(Depth*Press*(Camber[J]*(1.+.081*Tool)+Twist*Cut[J]));
                const V Normal=(N-U*Slope+D*(Depth*.075*(2.*T-1.)+.084*Tool)).GetSafeNormal();
                const int K=Cast.Add(Pt,Normal,Hue,P(Lit?.451:.967,.217-.104*Buff+.095*Mark+.058*Tool),
                    P(Lit?Fire*Glint*(J==6?.69:.29):(.024+.139*Glint)*Buff*Buff,1.+Buff*.06));
                if(I&&J)Cast.Join(K,13);
            }
        }
    }

    // Forged, double-sided spear leaf. A thin raised lip surrounds dark
    // lacquer and a translucent-looking core, with a different cut on the
    // reverse. Spin follows the curved spine of the leaf all the way up.
    void Quill(const Armour::Arch& Rail,double Breadth,double Rise,double Spin,
               C Rim,double Light,int Steps=28)
    {
        constexpr double Cut[]={-1.,-.944,-.871,-.735,-.58,-.34,-.065,.1,.4,.59,.78,.85,.948,1.,.68,.0,-.68,-1.};
        constexpr double Height[]={0.,.39,.31,.056,.16,.41,.536,.581,.39,.14,.45,.78,.71,.0,-.45,-.66,-.41,.0};
        constexpr int Stride=18;
        V N=Face;
        for(int I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            const V D=(Rail(FMath::Min(1.,T+.001))-Rail(FMath::Max(0.,T-.001))).GetSafeNormal();
            const V U=V::CrossProduct(N,D).GetSafeNormal();
            N=V::CrossProduct(D,U);
            const bool Enamel=!Hot&&Light>.0;
            const double A=Spin*(T-.27)+(Enamel?.16*FMath::Sin(10.*T+Spin):.0);
            const V Width=U*FMath::Cos(A)+N*FMath::Sin(A);
            const V Depth=N*FMath::Cos(A)-U*FMath::Sin(A);
            const double Scoops=Enamel?.88+.15*FMath::Cos(13.1*T+Spin)-.19*FMath::Sin(17.2*T+1.31*Spin):1.;
            const double Bulge=.002+FMath::Pow(1.-T,.91)*(.31+1.17*FMath::Sin(UE_DOUBLE_PI*T))*Scoops;
            for(int J=0;J<Stride;++J)
            {
                const int Minus=J?J-1:Stride-2,Plus=J==Stride-1?1:J+1;
                const double Ripple=.091*FMath::Sin(T*25.+J*.92)+.041*FMath::Sin(T*56.-J*.41);
                const V At=Rail(T)+Bulge*(Width*(Breadth*Cut[J])+Depth*(Rise*Height[J]*(1.+Ripple)));
                const double Grain=Planish(At);
                const V Normal=(Depth*((Cut[Plus]-Cut[Minus])*Breadth)
                    -Width*((Height[Plus]-Height[Minus]+Ripple)*Rise)+D*(.026+T*.07+.087*Grain)).GetSafeNormal();
                const bool Lip=J==1||J==11||J==12;
                const double Fill=rift::sstep(.11f,.27f,float(T))*rift::sstep(.76f,.48f,float(T));
                const bool Glass=J>=5&&J<=8&&Light>.0&&Fill>.01;
                const bool Border=J==4||J==9;
                const double Flare=FMath::Square(FMath::Sin(UE_DOUBLE_PI*T));
                const double Vein=.5+.24*FMath::Sin(T*29.+J*.834)+.19*FMath::Sin(T*11.-J*1.63)
                    +.07*FMath::Sin(T*76.+2.71*J);
                const float Flux=Glass?float(Fill*Flare*(1.-FMath::Square(Cut[J]))*(.29+.79*Vein)):.0f;
                const C Field=(Hot?Claret:Gunmetal)*float(.83+.42*Grain)+Ash*float(.061+.046*Grain);
                const C Hue=Lip?Rim*float(.48+.51*Vein):Glass?Claret+(Hot?Ruby:C(.92f,.061f,.123f))*(.63f*Flux):
                    Border?Rim*float(.16+.48*Vein+.113*Grain):
                    J==2||J==10?Pitch:Field*float(.29+.74*Vein);
                const int K=Cast.Add(At,Normal,Hue,P(Glass?.64:.966,Lip||Glass?.164+.036*Grain:.189+.106*Vein+.074*Grain),
                    P(Glass?Light*Flux*.61:Lip?.099+.079*Grain:.021,1.));
                if(I&&J)Cast.Join(K,Stride);
            }
        }
    }

    // Front skin envelope from the Boss body and face exports in the
    // component reference pose. In particular the hollow between the
    // pectorals sits behind the surrounding body by almost two cm.
    static double Front(double X,double Z)
    {
        constexpr double Depth[][6]={
            {17.6,17.4,15.9,13.2,9.7,2.1},{17.5,17.3,15.9,12.5,8.9,2.1},
            {16.9,17.,16.,12.7,8.6,2.6},{15.7,15.9,15.3,14.,11.1,3.8},
            {14.3,15.4,16.,15.7,13.8,9.4},{14.1,15.6,16.,15.4,13.4,10.5},
            {14.2,15.3,15.5,14.7,13.,10.6},{13.9,14.7,14.7,14.,11.9,9.3},
            {12.4,13.,12.7,11.9,10.1,8.},{8.8,9.8,9.,8.1,5.3,4.2}
        };
        const double A=FMath::Clamp(FMath::Abs(X)*.25,0.,5.),B=FMath::Clamp((Z-130.)*.25,0.,9.);
        const int I=FMath::Min(4,int(A)),J=FMath::Min(8,int(B));
        return FMath::Lerp(FMath::Lerp(Depth[J][I],Depth[J][I+1],A-I),
            FMath::Lerp(Depth[J+1][I],Depth[J+1][I+1],A-I),B-J);
    }

    // Continuous leather under the articulated pieces. Stations wrap
    // around the chest, both armpits and the entire back. The rear seam
    // continues to the nape while the front opens around the collarbone.
    static double Profile(int Lane,double T)
    {
        constexpr double Stations[][12]={
            {125.8,131.,139.8,148.,154.8,160.4,164.2,166.8,169.4,171.1,172.5,173.3},
            {20.5,21.5,23.,25.4,28.8,30.5,30.1,27.7,23.,17.9,12.42,9.42},
            {19.5,20.2,20.3,18.3,18.8,18.,17.4,16.3,14.4,11.3,8.52,6.93},
            {20.2,20.82,22.17,23.1,24.3,24.61,23.87,22.8,21.8,20.3,16.88,14.8}
        };
        const double X=FMath::Clamp(T*11.,0.,11.);
        const int J=FMath::Min(10,int(X));
        const double* Row=Stations[Lane];
        const double A=Row[J],B=Row[J+1];
        return Curve(A,A+(B-Row[FMath::Max(J-1,0)])/6.,
                     B-(Row[FMath::Min(J+2,11)]-A)/6.,B,X-J);
    }
    double Opening(double T) const
    {
        return Hot?0.:.208+.271*T+.157*T*T+.735*rift::sstep(.68f,1.f,float(T))
            +.394*rift::sstep(.897f,1.f,float(T));
    }
    V Leather(double T,double A,double Depth) const
    {
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Z=Profile(0,T),RX=Profile(1,T),FrontR=Profile(2,T),RearR=Profile(3,T);
        const double Ease=.5+.5*FMath::Sin(18.*T+1.91*FMath::Cos(6.*A));
        const double Grain=.14*FMath::Cos(A*11.+7.8*T)+.061*FMath::Sin(A*27.+16.84*T);
        const double Ridged=Depth+Ease*.32+Grain;
        // Tuck the return inside the collar instead of exposing the rolled
        // edge as two detached dots next to the neck.
        // Bury the ends of the leather under the curved lapel. A flat
        // end at the last ring otherwise shows as a tab below the jaw.
        const double EdgeFall=rift::sstep(.867f,1.f,float(T));
        const double Tuck=Hot?.0:EdgeFall*(3.92+5.41*rift::sstep(-.73f,.21f,float(Y)));
        const double Crest=FMath::Square(X)*rift::sstep(.43f,.62f,float(T))*rift::sstep(1.f,.72f,float(T));
        return V((RX+Ridged)*X, .5*(FrontR-RearR)+(.5*(FrontR+RearR)+Ridged)*Y,
                 Z+1.47*Crest-.61*FMath::Cos(6.*A)*T*T-Tuck+
                 (Hot?.0:1.04*rift::sstep(.416f,.642f,float(T))*rift::sstep(.911f,.731f,float(T))));
    }
    void Jacket()
    {
        Surface(53,106,1,[&](double T,double U)
        {
            const double Gap=Opening(T),A=Gap+(UE_DOUBLE_TWO_PI-2.*Gap)*U;
            const double Loom=.45+.21*FMath::Sin(16.*A+12.15*T)+.135*FMath::Sin(6.*A-9.17*T)
                +.116*FMath::Cos(41.*A+21.*T);
            const bool Rim=T>.965 || (!Hot&&(U<.015||U>.985));
            const C Hue=Hot?C(.084f,.014f,.021f):C(.091f,.035f,.055f);
            Cast.Add(Leather(T,A,0.),Face,Rim?Steel:Hue*float(.52+.84*Loom),
                P(Rim?.863:Hot?.271:.053,Rim?.196:.42+.11*Loom),P(Hot?.15:.12,1.));
        });
        // The inner return turns the leather down inside the neck.
        Surface(6,76,1,[&](double T,double U){
            const double Gap=Opening(1.),A=Gap+(UE_DOUBLE_TWO_PI-2.*Gap)*U;
            const V At=Leather(1.,A,-T*2.51)-V(0.,0.,T*T*2.72);
            Cast.Add(At,Face,T<.3?Rose:Pitch,P(.813,.226),P(.077,1.));
        });
        for(int S:{-1,1})
        {
            const V Rear=V(S*.45,-1.,.04).GetSafeNormal();
            // The fan is anchored at the centre back. Each outer leaf
            // rises into the cuirass over a narrow red return.
            for(int J=0;J<6;++J)
            {
                auto Line=[&](double T,double Offset){
                    const double K=.056+J*.117+.241*T+.034*FMath::Sin(7.84*T+J*1.22)+Offset;
                    const double A=UE_DOUBLE_PI-.022-(1.4-.087*J)*T;
                    return Leather(K,A*S,.31);
                };
                Chase([&](double T){return Line(T,.0);},Hot?1.52:1.04,.69,Hot?Steel:Rose,Hot?.41:.0,42,Rear);
                Chase([&](double T){return Line(T,.049);},.217,.164,Hot?Ice:Pale,.0,37,Rear);
            }
            for(int J=0;J<3;++J)
            {
                // Three nested edge seams share the outer shoulder roll.
                auto Arch=[&](double T){
                    const double K=.825+.049*J-.074*FMath::Sin(UE_DOUBLE_PI*T);
                    const double A=FMath::Lerp(Opening(K)+.009,UE_DOUBLE_PI,T);
                    return Leather(K,A*S,.23);
                };
                Chase(Arch,J==0?.73:.297,.257,J==0?Steel:Hot?Ice:Rose,J==0&&Hot?.62:0.,39,V(S*.61,.03,.81));
            }
            if(!Hot)
            {
                // First form. Cover the sternum only at its edges and
                // continue the facing up over the summit of the shoulder.
                auto Fold=[&](double T,double U,double D){
                    const double K=.017+.939*T;
                    return Leather(K,S*(Opening(K)+U),
                        D+.76*FMath::Sin(U*7.96)+.135*FMath::Sin(U*45.+3.*T)
                         +.71*rift::sstep(.33f,.49f,float(K))*rift::sstep(.81f,.644f,float(K)));
                };
                Surface(51,26,S,[&](double T,double U){
                    const double Nap=.55+.19*FMath::Cos(U*16.+3.18*T)+.14*FMath::Sin(34.1*U-6.*T);
                    const C Ground=U<.574?C(.036f,.021f,.046f):C(.201f,.117f,.116f);
                    Cast.Add(Fold(T,.519*U,.451),Face,Ground*float(.69+.58*Nap),P(.07,.53+.07*Nap),P(.162,1.));
                });
                for(double U:{.004,.039,.266,.297,.501})
                    Chase([&](double T){return Fold(T,U,.67);},U<.01?.421:.173,.173,U>.49?Pale:Rose,.0,58,V(S*.62,.84,.12));
                for(int I=0;I<6;++I)
                    for(int J=0;J<4;++J)
                        Chase([&](double T){
                            const double Q=.061+.127*I+.124*T+.013*FMath::Sin(7.42*T+J*.32);
                            const double U=.134+.034*J+.092*FMath::Sin(6.14*T-.97+.273*J);
                            return Fold(Q,U,.835);
                        },J?.204:.281,.118,J?Rose:Pale,.0,24,V(S*.56,.88,.17));
                for(int I=0;I<3;++I)
                {
                    const V A=Fold(.431+I*.092,.122,.84);
                    Armour::Thorn(Cast,{A,A+V(-S*2.,1.4,1.1),A+V(-S*4.4,1.6,1.72),
                        A+V(-S*5.38,2.23,3.98)},.652,.447,Steel,Pale,.46*S,19);
                }
            }
        }
        Chase([&](double T){return Leather(T,UE_DOUBLE_PI,.37);},1.06,.639,Hot?Ice:Rose,
              Hot?.32:.0,48,V(0.,-1.,.0));
    }

    void Collar(int S)
    {
        // A rolled crimson collar grows out of the lapel. The forward
        // point peels away from the jaw and the back curves into the nape.
        auto Wing=[&](double T,double U,double Depth)
        {
            const double Fall=FMath::Square(T);
            const double Bend=FMath::Sin(T*UE_DOUBLE_PI);
            const double Curl=FMath::Sin(U*UE_DOUBLE_PI);
            const double X=10.04-1.69*Bend+4.33*Fall+1.43*Curl-4.39*U*U
                +.27*FMath::Sin(12.*U+3.*T)+Depth;
            const double Y=10.54-3.52*Fall-.87*Bend-U*(24.11-1.72*Fall)-2.36*Curl;
            const double Lip=182.72-5.01*U-1.51*FMath::Sin(5.18*U)-2.28*Curl-1.83*rift::sstep(.0f,.19f,float(U));
            const double Z=FMath::Lerp(155.1+3.45*Curl,Lip,T);
            const double Lapel=rift::sstep(.48f,.0f,float(T))*rift::sstep(.51f,.0f,float(U));
            return V(S*(X+5.23*Lapel),Y+6.94*Lapel,Z+.66*Lapel);
        };
        for(int Inside:{0,1})
            Surface(38,26,Inside?-S:S,[&](double T,double U)
            {
                const double Vein=.5+.5*FMath::Cos(20.*U-3.1*T);
                const double Cushion=.129+.59*FMath::Sin(U*UE_DOUBLE_PI)*FMath::Sin(T*UE_DOUBLE_PI);
                const C Hue=Inside?C(.148f,.009f,.019f):C(.193f,.009f,.024f);
                Cast.Add(Wing(T,U,Inside?-Cushion:Cushion),Face,Hue*float(.71+.43*Vein),
                        P(.115,.493+.115*Vein),P(.129,1.));
            });
        for(int End:{0,1})
        {
            Surface(37,6,End?S:-S,[&](double T,double U){
                Cast.Add(Wing(T,double(End),.129-.258*U),Face,U<.35?Rose:Steel,P(.81,.196),P(.13,1.));
            });
            Surface(6,26,End?S:-S,[&](double T,double U){
                Cast.Add(Wing(double(End),U,.129-.258*T),Face,T<.35?Pale:Rose,P(.873,.187),P(.156,1.));
            });
        }
        const V N=V(S*.91,.42,.0).GetSafeNormal();
        for(double K:{.008,.934})
            Chase([&](double T){return Wing(T,K,.28)+Face*.127;},K<.02?.168:.117,.126,K<.02?Pale:Rose,.0,37,N);
        Chase([&](double T){return Wing(.995,T,.206)+V(.0,.0,.118);},.317,.173,Rose,.0,32,N);
        // Gold embroidery runs up the outer face from the lapel to
        // the pointed tip and forks twice towards the nape.
        auto Thread=[&](P A,P B,P D,P E,double Width){
            Chase([&](double T){
                const P Knot=Curve(A,B,D,E,T);
                const double U=Knot.X, K=Knot.Y;
                const double Offset=.234+.59*FMath::Sin(U*UE_DOUBLE_PI)*FMath::Sin(K*UE_DOUBLE_PI);
                return Wing(K,U,Offset);
            },Width,.064,Pale,.0,23,N);
        };
        Thread({.01,.096},{.171,.447},{.006,.733},{.069,.975},.209);
        Thread({.023,.208},{.14,.337},{.063,.521},{.198,.636},.19);
        Thread({.052,.613},{.083,.72},{.196,.744},{.153,.905},.164);
        Thread({.096,.711},{.091,.592},{.22,.537},{.152,.346},.146);
        Thread({.032,.812},{.147,.875},{.109,.961},{.124,.972},.121);
    }
    void Pendant(int S)
    {
        auto Pin=[&](double X,double Z,double H)
        {
            const double High=Z+(4.69+2.06*rift::sstep(165.f,155.f,float(Z)))*rift::sstep(144.f,158.f,float(Z));
            return V(S*X,Front(X,High)+.73+H,High);
        };
        auto Vein=[&](P A,P B,P D,P E,double W,C Rim,double H)
        {
            Chase([&](double T){
                const P Q=Curve(A,B,D,E,T);
                return Pin(Q.X,Q.Y,H);
            },W,.6*W,Rim);
        };
        Vein({.17,160.2},{2.75,162.4},{6.7,161.7},{8.01,165.4},.131,Rose,.34);
        Vein({.0,155.4},{1.47,157.66},{6.3,158.55},{7.11,161.04},.173,Rose,.36);
        Vein({.91,156.37},{2.43,158.52},{4.27,157.18},{4.9,158.64},.134,Ice,.538);
        Vein({1.14,161.2},{.64,163.36},{4.3,162.17},{4.36,165.1},.168,Pale,.501);
        Vein({2.07,161.34},{5.4,164.1},{6.34,163.2},{9.61,166.37},.124,Rose,.43);
        Vein({.02,162.6},{3.92,163.7},{5.4,165.1},{8.9,166.3},.41,Pale,.21);
        Vein({.03,157.8},{1.6,162.7},{6.9,164.4},{6.91,167.1},.623,Rose,.48);
        Vein({.07,156.3},{2.5,160.8},{5.41,156.8},{8.27,164.1},.68,Pale,.43);
        Vein({4.3,159.1},{6.2,163.8},{8.11,161.4},{10.,165.1},.34,Rose,.63);
        Vein({.09,154.6},{.72,158.6},{3.14,158.52},{4.25,156.96},.463,Ice,.592);
        Vein({1.62,160.48},{.91,162.93},{3.82,163.8},{3.36,161.92},.31,Pale,.44);
        Vein({3.37,157.84},{3.05,159.06},{5.,160.16},{4.7,158.08},.27,Rose,.74);
        for(int I=0;I<3;++I)
        {
            auto Chain=[&](double T)
            {
                const double Z=158.21-I*1.41-T*(6.84+I*3.33)+T*T*(6.46+.76*I);
                return Pin(.23+2.21*I+(12.08-2.21*I)*T,Z,.23);
            };
            Chase(Chain,.067,.059,Gunmetal,.0,24);
            for(double T:{.23,.48,.76})
                Armour::Cabochon(Cast,Arc,Chain(T),.216,.267,S*.39,Steel,Pitch,C(.15f,.012f,.02f));
        }
        if(S<0)return;
        for(int Side:{-1,1})
        {
            auto At=[&](double X,double Z,double H){return Pin(X*Side,Z,H);};
            Quill({At(.02,154.84,1.18),At(.51,158.47,1.78),At(1.24,160.,1.61),
                   At(4.48,162.37,1.56)},1.01,.92,.57*Side,Rose,.0,19);
            Quill({At(.02,159.83,1.14),At(.32,161.41,1.36),At(2.34,162.69,1.53),
                   At(3.44,163.01,1.81)},.83,.56,-.52*Side,Pale,.0,18);
        }
        Chase([&](double T){return Pin(0.,162.64-8.15*T,1.36);},.47,.53,Pale,.0);
        Armour::Cabochon(Cast,Arc,Pin(0.,162.13,1.84),.41,.63,0.,Rose,Pitch,Steel);
        auto Tail=[&](double T){return Pin(0.,155.4-T*10.4,.48);};
        Chase(Tail,.097,.083,Rose);
        for(double T:{.22,.31,.76})Armour::Cabochon(Cast,Arc,Tail(T),.193,.226,0.,Steel,Pitch,Steel);
    }

    // Recessed red glass between the black ribs. The front projects
    // further at the sides of the sternum. Carry its rim around the back.
    V Rib(double X,double Z,double H) const
    {
        const double Lift=1.42*FMath::Exp(-FMath::Square((Z-151.)/7.9));
        const double R=24.73+.83*FMath::Sin((Z-143.)*.11);
        const double CurveY=FMath::Sqrt(FMath::Max(.012,1.-X*X/(R*R)));
        return V(X,(21.87+Lift-4.24*rift::sstep(156.f,170.f,float(Z)))*CurveY+H,Z);
    }
    void Plate()
    {
        // Shared rim in component space for both the glass and the
        // return into the throat. Preserve the same facets around the
        // whole circumference to avoid a lit slit on the upper chest.
        constexpr int Rows=63,Sectors=132;
        const int GlassEdge=Cast.Positions.Num()+Rows*(Sectors+1);
        auto Lip=[&](double A){
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const double Z=169.26-4.21*X*X+1.04*FMath::Cos(4.*A+.06)-.73*FMath::Cos(8.*A-.23);
            const double R=24.73+.83*FMath::Sin((Z-143.)*.11);
            return Y>0.?Rib(X*R,Z,.04):V(X*R,21.6*Y,Z);
        };
        Surface(Rows,Sectors,1,[&](double T,double U)
        {
            const double A=UE_DOUBLE_TWO_PI*U,X=FMath::Sin(A),Y=FMath::Cos(A);
            const double Z=FMath::Lerp(131.6-1.83*FMath::Cos(6.*A),Lip(A).Z,T);
            const double R=24.73+.83*FMath::Sin((Z-143.)*.11);
            const double J=FMath::Sin(9.*A+1.81*FMath::Sin(22.*T));
            const double Grain=FMath::Cos(21.*A+9.*T)*FMath::Sin(43.*T-8.2*A);
            const double Dents=Planish(V(X*R,Y*R,Z));
            const double Pore=.13*J+.163*Grain+.119*Dents;
            const V At=T==1.?Lip(A):Y>0.?Rib(X*R,Z,Pore):V(X*R,Y*(21.6+Pore),Z);
            // Broken red light lives between the black ribs rather than on
            // every contour of the metal. Keep the rear in dark embossed steel.
            const double Coal=.45+.21*J+.163*Grain+.09*FMath::Cos(57.*A-54.*T);
            const double Heat=rift::sstep(.04f,.36f,float(T))*rift::sstep(.0f,.65f,float(Y));
            const float Flux=float(Heat*(.221+.678*Coal+.162*Dents));
            Cast.Add(At,Face,Gunmetal*(.35f-.27f*Flux)+Blood*Flux,P(.79-.42*Flux,.279+.049*J+.051*Dents),P(.68*Flux,.91));
        });
        // The folded top slips beneath neck_01 while its lower row
        // follows the exact profile, finish and normals of the glass.
        auto Bridge=[&](double A,double T,double Depth)
        {
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const double Roll=FMath::Sin(T*UE_DOUBLE_PI);
            const V Base=Lip(A);
            const V Top=V(9.71*X,-3.72+Y*12.67,175.13-2.37*Y);
            const double Pitching=.38*FMath::Cos(12.*A+T*2.7)+.094*FMath::Sin(34.*A-9.6*T);
            return FMath::Lerp(Base,Top,T)+V(X,Y,.26)*(Depth+Roll*(Pitching+1.03))
                +V(.0,.0,1.08*Roll);
        };
        const int MetalEdge=Cast.Positions.Num();
        Surface(14,Sectors,1,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            const double Dye=.59+.23*FMath::Sin(A*16.-3.*T)+.13*FMath::Cos(A*27.+6.*T);
            const float Glow=float((1.-T)*FMath::Max(0.,FMath::Cos(A))*(.19+.44*Dye));
            Cast.Add(Bridge(A,T,.0),Face,Gunmetal*float(.47*Dye)+Blood*Glow,P(.72,.249),P(.51*Glow,1.));
        });
        for(int I=0;I<=Sectors;++I)
        {
            const int G=GlassEdge+I,M=MetalEdge+I;
            const V Smooth=(Cast.Normals[G]+Cast.Normals[M]).GetSafeNormal();
            Cast.Normals[G]=Smooth;
            Cast.Normals[M]=Smooth;
            Cast.Finish[M]=Cast.Finish[G];
            Cast.Detail[M]=Cast.Detail[G];
            Cast.Colours[M]=Cast.Colours[G];
        }
        // A fan of fluted ridges bridges the rolled neckline and the
        // first chest rib. The centre tip frames the throat in profile.
        for(int J=-4;J<=4;++J)
        {
            const double A=.239*J;
            const V Out=V(FMath::Sin(A),FMath::Cos(A),.59).GetSafeNormal();
            auto Branch=[&](double T)
            {
                return Bridge(A*(.73+.37*T)+.079*FMath::Sin(8.*T+.69*J),T,.49);
            };
            Chase(Branch,J%2?.57:.83,.41,J%2?Steel:Ash,J%2?.84:.0,19,Out);
            if(J%2)Arc.Brush(Branch,.18,Ruby,1.31,18,Out);
        }
        // The three pairs of ribs follow different paths. The top pair
        // arms the collar and opens outward. The lowest pair curls under
        // the corselet where the little mask picks up the centre keel.
        for(int S:{-1,1})
        {
            const V N=V(S*.32,1.,.17).GetSafeNormal();
            auto RibLine=[&](P A,P B,P D,P E,double W,double H,double Lift,C Tint,double Light){
                Chase([&](double T){
                    const P Q=Curve(A,B,D,E,T);
                    const double Shell=Lift+H*.73*FMath::Sin(UE_DOUBLE_PI*T)+.137*FMath::Cos(29.*T);
                    return Rib(S*Q.X,Q.Y,Shell);
                },W,H*1.19,Tint,Light,37,N);
            };
            RibLine({.26,158.4},{5.87,165.4},{7.6,163.1},{12.7,170.},1.76,1.27,1.29,Ash,.0);
            RibLine({.23,156.3},{2.1,164.4},{10.,161.1},{15.9,165.7},.7,.64,1.61,Gunmetal,.0);
            RibLine({.48,155.8},{6.7,163.2},{17.67,154.6},{19.9,168.83},2.33,1.29,1.39,Gunmetal,.0);
            RibLine({1.,155.1},{8.,161.4},{13.34,157.5},{17.83,161.9},.46,.29,1.47,Ash,.62);
            RibLine({1.26,151.1},{9.,159.1},{15.6,153.51},{20.11,154.98},1.41,.87,1.22,Ash,.0);
            RibLine({2.,152.4},{8.,157.87},{13.1,154.48},{19.1,153.8},.45,.31,1.31,Rose,.83);
            RibLine({2.01,149.11},{9.5,147.44},{11.03,155.22},{18.94,147.1},1.18,.94,1.62,Steel,.0);
            RibLine({2.43,146.48},{7.33,144.1},{15.86,150.76},{20.11,143.6},1.31,1.09,1.44,Ash,.0);
            RibLine({1.4,147.22},{8.9,144.9},{13.83,151.45},{17.7,145.81},.53,.39,1.99,Steel,.76);
            // Inlaid lips trace the edge of each recessed window.
            RibLine({.47,157.41},{3.47,161.28},{10.63,159.69},{13.6,162.78},.67,.33,1.97,Ash,1.09);
            RibLine({1.91,153.06},{5.11,154.84},{12.7,161.57},{17.12,156.71},.71,.42,1.83,Steel,.84);
            RibLine({3.37,150.93},{8.92,153.3},{16.44,158.32},{20.3,149.11},.67,.51,1.75,Steel,1.18);
            RibLine({11.21,156.17},{13.32,157.11},{14.76,156.64},{17.4,159.09},.47,.38,1.94,Ash,.0);
            RibLine({7.44,151.61},{9.72,150.8},{13.24,155.51},{17.66,146.58},.54,.34,1.66,Steel,.71);
            RibLine({.21,143.71},{6.37,150.13},{14.28,137.51},{22.13,148.82},2.52,1.53,1.46,Steel,.0);
            RibLine({.37,143.1},{3.59,149.92},{14.7,137.21},{20.,145.9},.65,.42,2.4,Ash,.0);
            auto Point=[&](double X,double Z,double H){return Rib(X*S,Z,H);};
            // Turn the final leaf into the raised flange below the jaw.
            // This third, small tier interleaves with the mobile gorget.
            const Armour::Arch Throat{Point(.27,160.04,3.98),Point(1.37,164.31,4.27),
                Point(2.84,167.88,1.94),Bridge(S*.196,.756,.64)};
            Quill(Throat,1.62,1.22,.62*S,Ash,.0,22);
            Chase([&](double T){
                return Throat(T)+V(-.17*S,.72*FMath::Sin(UE_DOUBLE_PI*T),.0);
            },.268,.265,Ice,.41,18);
            Quill({Point(.31,157.8,3.),Point(5.,164.2,2.7),Point(5.2,166.,2.1),
                   Point(7.07,174.8,-1.62)},1.73,1.42,.51*S,Ash,.0);
            Quill({Point(6.7,159.,3.),Point(13.2,164.8,3.8),Point(16.,159.4,2.3),
                   Point(17.2,171.9,1.)},2.31,1.51,-.71*S,Ash,.0);
            for(int I=0;I<5;++I)
            {
                const double H=160.41-I*4.11;
                const double W=I==4?5.7:3.71-.37*I;
                Quill({Point(.08,H,4.27),Point(.59,H+3.6,4.8),Point(W,H+3.9,3.72),
                       Point(W+.82,H+7.86,2.23)},1.31,1.45,.38*S,Ice,.0,19);
            }
            // Carved metal curls turn back through the crimson windows.
            // They overlap the edge of the next plate like small claws.
            RibLine({1.6,150.51},{6.,154.47},{11.91,151.6},{14.1,155.48},.51,.34,2.52,Ash,.0);
            RibLine({6.,146.89},{11.84,149.11},{9.72,152.63},{15.43,150.21},.53,.39,2.34,Ash,.0);
            RibLine({8.41,142.79},{14.6,138.16},{19.1,142.71},{21.61,146.8},1.26,.91,2.17,Ash,.0);
            RibLine({.41,142.04},{7.59,141.81},{8.69,145.9},{14.62,142.7},.61,.39,2.16,Gunmetal,.0);
            Quill({Point(12.1,158.21,2.53),Point(17.83,155.1,2.51),Point(15.91,157.41,3.8),
                   Point(20.3,161.87,1.89)},1.73,1.47,.74*S,Ash,.0,18);
            Quill({Point(4.16,139.07,2.71),Point(9.2,143.6,4.87),Point(13.13,136.72,2.7),
                   Point(15.89,141.1,1.93)},1.87,1.43,-.43*S,Gunmetal,.0,16);
            auto Curl=[&](double T){
                const double A=8.24*T-.58,R=5.21*(1.-.93*T);
                return Point(10.43+R*FMath::Cos(A),139.79+R*FMath::Sin(A),2.13+.73*T);
            };
            Chase(Curl,1.71,1.43,Steel,.0,42);
            Quill({Point(.01,137.92,3.61),Point(4.4,141.9,4.96),Point(5.8,137.31,4.),
                   Point(7.5,143.61,3.22)},2.51,1.74,.44*S,Pale,1.43,21);
            RibLine({.04,137.31},{2.85,140.21},{6.21,138.3},{7.89,136.41},.84,.49,3.19,Ash,.0);
        }
        Chase([&](double T){return Rib(0.,165.7-24.62*T,4.54);},.64,.78,Ice,.0,40);
        Armour::Cabochon(Cast,Arc,Rib(0.,143.87,4.38),.58,1.49,.0,Ash,Blood,Ruby);
    }

    // Fit the ribbed guard around the whole throat, including the seam
    // of the head export. The inside wall folds down behind the lip.
    void Gorget()
    {
        auto At=[](double A,double T,double Depth)
        {
            const double Flare=FMath::Square(1.-T);
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const double Ridge=.126*FMath::Cos(12.*A+1.66*T)+.063*FMath::Sin(27.*A);
            // The lip dives behind the pectoral plate. At the facing
            // centre the plate lies at Y=20.33 and the old lip was
            // Y=22.62, so the two surfaces drew a visible horizontal cut.
            const double Tuck=4.31*rift::sstep(.41f,.0f,float(T))*rift::sstep(.0f,.88f,float(Y));
            const double R=14.13+11.79*Flare+Depth+Ridge-Tuck;
            return V((10.69+12.23*Flare+Depth+Ridge)*X,
                -3.42+R*Y,162.15+T*(16.03-3.51*Y+1.19*FMath::Cos(9.*A)));
        };
        Surface(36,94,1,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            const bool Rim=T>.965;
            Cast.Add(At(A,T,.0),Face,Rim?Gunmetal:Pitch+Claret*float(.68+.49*FMath::Sin(A*6.+4.*T)),
                     P(.752,Rim?.184:.268),P(.112,1.));
        });
        Surface(6,94,1,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            Cast.Add(At(A,1.,-T*4.1)-V(0.,0.,T*T*3.82),Face,T<.26?Steel:Pitch,
                     P(.924,.173),P(.102,1.));
        });
        // An openwork gorget around the throat. Each nested pair comes
        // out from the foot of the collar and rolls away from the chin.
        // Narrow sparks run along the high point of each fluted groove.
        for(int S:{-1,1})
        {
            for(int J=0;J<4;++J)
            {
                const double A=(.064+.286*J)*S;
                const V Out=V(FMath::Sin(A),FMath::Cos(A),.18).GetSafeNormal();
                const Armour::Arch Wing{At(A*.56,.116,1.84),At(A*.65-.11*S,.41,4.91),
                    At(A+.22*S,.641,3.26),At(A+.156*S,1.+J*.042,.65)};
                Quill(Wing,1.52+.22*J,1.19,.47*S,Ash,J%2?.69:.0,19);
                auto Ray=[&](double T){
                    return Wing(.08+.89*T)+Out*(.34+.67*FMath::Sin(UE_DOUBLE_PI*T));
                };
                Chase(Ray,.19,.16,Rose,.94,18,Out);
                Arc.Brush(Ray,.17,C(1.f,.066f,.012f),1.37,19,Out);
            }
        }
        for(int J=-8;J<=8;++J)
        {
            const double Angle=J*.341;
            const V Out=V(FMath::Sin(Angle),FMath::Cos(Angle),.12).GetSafeNormal();
            auto Fire=[&](double T)
            {
                const double A=Angle*(.75+.25*T)+.066*FMath::Sin(8.46*T+.97*J);
                return At(A,T,.417);
            };
            Chase(Fire,J%2?.382:.647,.436,J%2?Steel:Ash,.86,23,Out);
            Arc.Brush(Fire,.137,Ruby,.97,19,Out);
            if(J%2==0)Chase([&](double T){
                const double A=Angle*(.79+.18*T)+.138+.103*FMath::Sin(7.46*T+.7*J);
                return At(A,.21+.672*T,.187);
            },.181,.119,Steel,.84,23,Out);
        }
    }

    // Underlapping lames follow the shoulder and elbow pivots. A thick
    // leather return continues under the open rim of each articulated cup.
    void Padding(int S,bool Elbow)
    {
        const V Origin=Elbow?V(S*40.48,-2.61,133.7):V(S*24.81,-3.95,156.1);
        auto At=[&](double T,double A,double Depth)
        {
            const double ArcT=UE_DOUBLE_PI*(.008+.984*T);
            const double Roll=.17*FMath::Sin(33.*T+1.36*FMath::Sin(5.*A));
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const double R=FMath::Sin(ArcT);
            const double W=Elbow?8.27:12.87,H=Elbow?8.51:13.13;
            return Origin+V(S*X*(W+Depth+Roll)*R,Y*(W+Depth+Roll+(Elbow?.14:1.52))*R,
                            -(H+Depth)*FMath::Cos(ArcT));
        };
        Surface(26,52,S,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            const double Loom=.5+.36*FMath::Sin(6.*A+T*12.)+.14*FMath::Cos(31.*T-9.*A);
            const C Tone=Hot?C(.054f,.003f,.009f):C(.034f,.009f,.019f);
            Cast.Add(At(T,A,.0),Face,Tone*float(.65+.61*Loom),P(.579,.321+.076*Loom),P(.062,1.));
        });
        for(int J=0;J<6;++J)
        {
            const double A=J*UE_DOUBLE_PI/3.;
            const V Out=V(S*FMath::Sin(A),FMath::Cos(A),.22).GetSafeNormal();
            for(int I=0;I<2;++I)
                Chase([&](double T){
                    const double K=.161+.72*T;
                    return At(K,A+.21*I+.34*FMath::Sin(T*6.2),.16);
                },I?.264:.897,I?.13:.49,Hot?Steel:Rose,Hot&&!I?.52:.0,23,Out);
        }
    }
    void Waist()
    {
        Surface(23,84,1,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            const double R=.37*FMath::Sin(9.*A+13.*T)+.31*FMath::Sin(25.*T-4.*A);
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const bool Braid=T<.051||T>.966;
            const double Taper=rift::sstep(.69f,1.f,float(T));
            const V Pt=V((22.46+R+1.12*Taper)*X,(20.12+R+.81*Taper)*Y,119.6+T*(Hot?17.2:18.33)-4.*Y*Y*Y);
            Cast.Add(Pt,Face,Braid?(T<.5?Rose:Steel):C(.075f,.013f,.024f)*float(1.+R*.52),
                     P(Braid?.84:.073,Braid?.192:.47),P(.088,1.));
        });
        for(int S:{-1,1})
            for(int J=0;J<3;++J)
                Chase([&](double T){
                    const double A=1.76*T;
                    return V(S*22.96*FMath::Sin(A),21.04*FMath::Cos(A),
                        119.5+4.38*J+6.6*T+.96*FMath::Sin(12.*T+.69*J));
                },1.71,.76,Hot?Steel:Rose,J==1?.17:.0);
        // The central clasp turns into a pair of pierced wings. The lower
        // turn lies over the woven sash, clear of the upper thigh.
        for(int S:{-1,1})
        {
            const C Rim=Hot?Ash:Rose;
            auto Point=[&](double X,double Z,double D){
                return V(X*S,21.14*FMath::Sqrt(1.-X*X/538.)+D,Z);
            };
            Quill({Point(.02,119.,.43),Point(5.45,118.82,1.53),Point(4.8,124.51,1.04),
                   Point(11.9,123.74,.26)},1.98,1.28,.47*S,Rim,.0,19);
            Quill({Point(.12,128.52,.98),Point(2.44,127.71,1.8),Point(6.21,131.31,1.37),
                   Point(10.9,131.81,.21)},2.35,1.31,-.42*S,Rim,Hot?.44:.0,19);
            Chase([&](double T){
                const double Phi=8.61*T+.13,R=3.72-3.41*T;
                return Point(8.06+R*FMath::Cos(Phi),125.38+.69*R*FMath::Sin(Phi),1.31+.46*T);
            },.683,.381,Rim,.0,24);
            Chase([&](double T){
                const double Phi=.087+2.93*T;
                return Point(3.14*FMath::Sin(Phi),125.3+5.42*FMath::Cos(Phi),1.16);
            },.58,.36,Hot?Ice:Pale,.0,21);
        }
        Armour::Cabochon(Cast,Arc,V(0.,22.17,125.3),2.61,4.12,0.,Hot?Ice:Rose,Blood,Ruby);
    }

    // A hollow, double-walled shoulder cup. In the second silhouette the
    // mouth rises into uneven points with deep saddles between them. The
    // engraved tracery below is laid out in the same angular coordinates.
    void Shoulder(int S)
    {
        Padding(S,false);
        auto Notch=[](double A,double At,double R)
        {
            return FMath::Exp(.65-FMath::Sqrt(.4225+FMath::Square(2.*FMath::Sin((A-At)*.5)/R)));
        };
        auto Cup=[&](double A,double T,double Depth)
        {
            const double X=FMath::Sin(A),Y=FMath::Cos(A);
            const double Saddle=6.9*Notch(A,-.23,.174)+7.73*Notch(A,1.42,.246)
                +7.64*Notch(A,2.1,.267)+5.53*Notch(A,-1.34,.227)+4.72*Notch(A,-2.61,.21);
            const double Low=146.62-6.65*Notch(A,.14,.24)-1.4*X;
            // The high rear horns are cut out of a single thin shell.
            // Two concave scoops leave sky between the tips in front view.
            // The rear fan is broad and rolls back towards the neck.
            // Offset the reliefs on the two castings by less than a cm.
            const double Phi=A+(.024*S+.071)*FMath::Sin(2.*A+.48);
            const double Fangs=(5.81+.53*S)*Notch(Phi,-.134,.274)
                +(22.36-.68*S)*Notch(Phi,1.64,.289)
                +11.47*Notch(Phi,2.18,.217)
                +(17.76+.49*S)*Notch(Phi,3.116,.214)
                +5.67*Notch(Phi,-2.12,.166);
            // Open the inner side of the flare from the ear down to
            // the gorget. The rim now turns out instead of into the hair.
            const double Ear=FMath::Square(FMath::Max(.0,-X));
            const double High=Hot?168.78+Fangs-5.86*Ear:164.41+Saddle*(.69+.043*FMath::Sin(4.*A+.41*S));
            const double Rise=FMath::Sin(T*UE_DOUBLE_PI);
            const double Fold=.519*FMath::Cos(6.*A+2.17*FMath::Sin(4.6*T))+.25*FMath::Sin(11.*A-7.*T)
                +.116*FMath::Sin(21.*A-17.*T)*FMath::Cos(15.*T+9.*A);
            const double Tip=T*T*T*FMath::Square(FMath::Max(.0,X));
            const double Hammer=.062*FMath::Cos(36.*A-15.*T)*FMath::Cos(48.*T-6.*A)
                    +.031*FMath::Sin(67.*A+88.*T);
            const double R=Depth+Fold+Hammer+2.49*Rise+(Hot?5.91:2.79)*T*T;
            // Roll the back tooth away from the head, keeping the
            // inside of the casting clear of the ear at full elevation.
            const double Sweep=Hot?T*T*(3.19*Notch(Phi,3.116,.284)
                +2.21*Notch(Phi,3.116,.104)*T*T-1.12*Tip):0.;
            const double Outward=Hot?3.58*Tip+Sweep+4.62*Ear*T*T+(1.97+.39*S)*T*T*FMath::Sin(3.*A+.7*T):
                                      1.04*Tip+T*T*.54*FMath::Sin(4.3*X+.32*S);
            return V(S*(30.71-3.98*T+Outward+X*(9.16+R)+1.62*Rise+(Hot?4.26*Tip-1.11*T*T:0.)),(12.79+R)*Y-4.18,Low+(High-Low)*T);
        };
        // Concentrate samples on the rear fang. The plates and
        // their narrow end cap must use identical angular spacing.
        auto ArcAt=[&](double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            return Hot?A-.052-.007*S-.178*FMath::Sin(4.*A):A;
        };
        for(int Inside:{0,1})
            Surface(41,144,Inside?-S:S,[&](double T,double U){
                const double A=ArcAt(U);
                const double Hue=.5+.25*FMath::Sin(A*12.+T*12.)+.25*FMath::Sin(7.*A-15.*T);
                const bool Rim=T>(Hot?.981:.96)||T<.02;
                const double Fire=Hot?.096:.047;
                const C BodyTone=Inside?(Hot?Claret:Pitch)*float(.43+.69*Hue):
                    (Hot?Claret:Steel)*float(.32+.48*Hue)+Blood*float(Fire*Hue);
                const V Here=Cup(A,T,Inside?-.72:.0);
                const double Tool=Planish(Here);
                const double Torch=FMath::Square(.5+.5*FMath::Sin(18.*A+7.*T+1.3*Tool));
                const C Patina=BodyTone*float(.87+.22*Tool)+Steel*float(.104+.091*Tool)
                    +Claret*float(Hot?.162+.47*Torch:.025+.107*Torch);
                Cast.Add(Here,Face,Rim?(Hot?Gunmetal:Rose)*float(.64+.31*Tool):Patina,
                         P(Hot?.902:.94,Rim?.147+.041*Tool:.174+.098*Hue+.061*Tool),P(Rim?.123:Fire*(.5+.24*Torch),1.));
            });
        for(int End:{0,1})
            Surface(4,144,End?S:-S,[&](double T,double U){
                const double A=ArcAt(U);
                Cast.Add(Cup(A,double(End),-.72*T),Face,T<.3?(Hot?Ash:Rose):Steel,P(.965,.156),P(.067,1.));
            });
        // Conceal the skin below the open horns, looking down from above.
        Surface(13,78,-S,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            const V At=Cup(A,Hot?.474:.741,-.39);
            const double Rib=.5+.5*FMath::Cos(12.*A+5.*T);
            const double Curl=FMath::Sin(T*UE_DOUBLE_PI);
            const V Base=FMath::Lerp(V(S*26.8,-3.,Hot?160.2:165.1),At,T);
            const V Here=Base+V(.0,.0,Curl*(Rib*.69+.151*Planish(Base)-1.12));
            Cast.Add(Here,Face,Pitch+(Hot?Claret:Steel)*float(Curl*.66*Rib),P(.811,.328+.09*Rib),P(.046,1.));
        });
        auto Leaf=[&](P A,P B,P D,P E,double W,double H,C Tint,double Fire,int Steps=28)
        {
            auto Line=[&](double T){
                const P Q=Curve(A,B,D,E,T);
                return Cup(Q.X,Q.Y,.47+H*.36);
            };
            const double Phi=(A.X+E.X)*.5;
            Chase(Line,W,H*1.17,Tint,Fire,Steps,V(S*FMath::Sin(Phi),FMath::Cos(Phi),.06).GetSafeNormal());
        };
        const C Rim=Hot?Ash:Pale;
        // A rolled rim follows the saddles on both sides, including the
        // inside edge visible above the rear of the shoulder.
        for(int J=0;J<6;++J)
        {
            if(Hot&&J==3)continue;
            const double A=J*UE_DOUBLE_PI/3.;
            const V Out=V(S*FMath::Sin(A),FMath::Cos(A),.35).GetSafeNormal();
            for(int I=0;I<2;++I)
            {
                auto Seam=[&](double T)
                {
                    const double Phi=A+(.5-T)*1.21;
                    return Cup(Phi,.958-.067*I,.21);
                };
                Chase(Seam,I?.161:.381,I?.111:.287,Hot?(I?Steel:Ash):(I?Rose:Pale),Hot&&I?.094:.0,29,Out);
            }
            if(J>=2&&J<=4)
                for(int I=0;I<3;++I)
                    Chase([&](double T){
                        const double Phi=A-.32+I*.28+.164*FMath::Sin(7.21*T+.68*I);
                        return Cup(Phi,.269+.586*T,.23);
                    },I==1?1.13:.397,I==1?.637:.227,I?Rim:Rose,I==1?.31:.0,28,Out);
        }
        // Inside bevels catch a glancing light from the camera side.
        // On the reverse shoulder these become sweeping pierced ribs
        // above the inset cup, leaving the deep cut next to the jaw clear.
        if(Hot)
        {
            for(int I=0;I<3;++I)
            {
                const double Start=1.39+.44*I;
                const V Away=V(-S*FMath::Sin(Start),-FMath::Cos(Start),.18).GetSafeNormal();
                auto FoldLine=[&](double T){
                    const double A=Start+.38*FMath::Sin(4.32*T+.49*I);
                    return Cup(A,.475+.502*T,-.86-.48*FMath::Sin(T*UE_DOUBLE_PI));
                };
                Chase(FoldLine,I%2?.69:.948,.58,I%2?Gunmetal:Steel,.0,31,Away);
                Chase([&](double T){return FoldLine(T)+Away*.39+V(.0,.0,.23);},.147,.143,Ash,.0,22,Away);
            }
            for(int I=0;I<3;++I)
            {
                const double A=1.78+.49*I;
                const V Away=V(-S*FMath::Sin(A),-FMath::Cos(A),.22).GetSafeNormal();
                Chase([&](double T){return Cup(A+.35-.93*T,.977-.07*FMath::Sin(T*UE_DOUBLE_PI),-.82);},
                    .36,.31,Ash,.0,26,Away);
            }
        }
        // Two forked brows and an undercut jaw wrap the central garnet.
        // Smaller nested scrolls disappear under the garnet's setting,
        // with asymmetric scallops breaking up the long plain shoulder wall.
        for(int I=0;I<4;++I)
        {
            const double Phi=-.83+.411*I;
            const V Out=V(S*FMath::Sin(Phi),FMath::Cos(Phi),.17).GetSafeNormal();
            auto Scroll=[&](double T)
            {
                const double A=Phi+.154*FMath::Sin(T*6.66-.3+I*.67);
                const double H=.27+.61*T+.032*FMath::Sin(8.81*T-.74*I);
                return Cup(A,H,.243);
            };
            Chase(Scroll,.32,.178,Hot?Steel:I%2?Pale:Rose,.0,23,Out);
            Chase([&](double T){return Scroll(T)+Out*.045+V(.0,.0,.61);},.094,.071,Hot?Ash:Ice,.034,22,Out);
        }
        Leaf({-.97,.79},{-.48,.41},{-.26,.84},{.63,.697},1.39,1.18,Rim,.0,34);
        Leaf({-.84,.46},{-.35,.66},{-.48,.05},{.22,.19},1.29,.89,Hot?Steel:Rose,.0,34);
        Leaf({-.69,.31},{-.43,.55},{.17,.063},{.69,.548},1.34,.96,Rim,.0,41);
        Leaf({.03,.187},{.17,.58},{.78,.42},{1.07,.88},1.28,.93,Hot?Steel:Pale,Hot?.0:.26,33);
        Leaf({-.46,.69},{-.19,.49},{.24,.82},{.86,.64},.71,.68,Hot?Steel:Rose,Hot?.0:.18,25);
        Leaf({-.61,.73},{-.08,.68},{.22,.22},{.68,.22},.78,.64,Rim,.02,36);
        Leaf({.23,.38},{.52,.38},{.16,.71},{.57,.79},.67,.51,Pale,.0,26);
        for(int I=0;I<3;++I)
        {
            const double D=.21*I;
            Leaf({.36+D,.14},{.47+D,.57},{1.16+D,.51},{1.34+D,.9},
                 1.11-.11*I,.85,Hot?Steel:Rose,Hot?.0:I==0?.58:.1,28);
            Leaf({1.16+D,.69},{1.64+D,.27},{2.09+D,.62},{2.62+D,.27},
                 .95,.62,Rim,.06);
        }
        for(int J=0;J<2;++J)
        {
            // The dark curl comes back up around the eye. A finer rim
            // catches light on the outside of the returning spiral.
            auto Coil=[&](double T)
            {
                const double Phi=8.61*T+J*.25;
                const double R=(.399+.064*J)*(1.-.86*T);
                return Cup(-.19+R*FMath::Cos(Phi),.457+.57*R*FMath::Sin(Phi),1.26-.2*J);
            };
            Chase(Coil,J?.19:.74,J?.16:.58,J?Rose:Rim,.027,48);
        }
        // The eye of the beast sits between two hooked shells. The
        // brow sweeps above the stone, the cheek turns under the socket.
        auto Pin=[&](double X,double Y,double Z){return V(S*X,Y,Z);};
        auto Hook=[&](P Root,V Knee,V Neck,V Tip,double Breadth,double Rise,double Spin,double Light){
            Quill({Cup(Root.X,Root.Y,.31),Knee,Neck,Tip},Breadth,Rise,S*Spin,Hot?Ash:Pale,Light,23);
        };
        // The setting is on the raised mask rather than buried inside
        // the undercut of its brow. A dark vermilion stone in the hot
        // form, a recessed onyx-and-gold lid in the first form.
        const V Eye=Cup(Hot?.227:-.327,Hot?.679:.811,Hot?4.87:5.47)+Face*(Hot?0.:1.91);
        Armour::Cabochon(Cast,Arc,Eye,Hot?2.96:2.29,Hot?1.82:1.06,-.13*S,Steel,Hot?Ruby:Pitch,Hot?Ruby:Steel);
        for(int I=0;I<2;++I)
        {
            auto Orbit=[&](double T)
            {
                const double Phi=8.96*T-1.42+.18*I;
                const double Reach=((Hot?4.79:4.09)+.68*I)*(1.-.39*T);
                const double X=Reach*FMath::Cos(Phi),Z=.59*Reach*FMath::Sin(Phi);
                return Eye+Pin(X,.74-1.12*FMath::Cos(UE_DOUBLE_PI*T),Z-.13*X);
            };
            Chase(Orbit,I?.139:.78,I?.093:.58,I?(Hot?Ice:Pale):(Hot?Gunmetal:Rose),.0,33);
        }
        for(int I=0;I<3;++I)
        {
            const V Peak=Eye+Pin(3.04+.63*I,.46,1.32-1.96*I);
            Quill({Peak,Peak+Pin(3.1,1.16,.92),Peak+Pin(3.31,-.71,2.07),
                   Peak+Pin(3.94+I*.71,-2.04,2.94-.94*I)},1.51,.97,.54*S,Hot?Ash:Pale,.0,14);
        }
        Hook({-.45,.497},Eye+Pin(-1.3,1.54,4.7),Eye+Pin(4.6,1.1,1.6),Pin(34.36,9.3,167.92),2.04,1.71,.56,.0);
        Hook({-.54,.41},Eye+Pin(-1.17,2.6,-4.14),Eye+Pin(4.2,1.16,-2.51),Pin(31.57,9.42,144.91),2.13,1.54,-.58,.0);
        Hook({.436,.54},Eye+Pin(6.11,2.1,2.14),Eye+Pin(2.56,1.27,-.78),Pin(36.43,9.92,145.21),1.79,1.27,.41,.0);
        auto Spike=[&](P Foot,V B,V D,V E,double W,double H,C Tint,double Twist)
        {
            auto Turn=[&](V K){return V(S*K.X,K.Y,K.Z);};
            Armour::Thorn(Cast,{Cup(Foot.X,Foot.Y,-.42),Turn(B),Turn(D),Turn(E)},
                          W,H,Pitch,Tint,Twist*S,24);
        };
        // A forged web is bounded by two independent curves. The
        // inside edge can turn back under a hook while the outside bows
        // towards the light. The closed return is visible from behind.
        auto Web=[&](Armour::Arch In,Armour::Arch Out,double Relief,double Lacquer)
        {
            constexpr double Cut[]={0.,.037,.091,.143,.21,.33,.51,.685,.767,.83,.872,.94,.984,1.,.79,.49,.21,.0};
            constexpr double Crown[]={0.,.46,.39,.17,.095,.34,.51,.424,.13,.29,.51,.76,.53,.0,-.377,-.51,-.362,.0};
            Surface(32,17,S,[&](double T,double U){
                const int J=int(U*17.+.5);
                const double A=Cut[J];
                const double Bell=FMath::Pow(FMath::Max(.0,FMath::Sin(UE_DOUBLE_PI*T)),.72);
                const double Fold=.094*FMath::Cos(12.4*T+5.6*A)+.059*FMath::Sin(14.1*A+9.3*T);
                const V Base=FMath::Lerp(In(T),Out(T),A);
                const double Hammer=Planish(Base);
                const V Here=Base+Face*(Relief*(.015+.98*Bell)*(Crown[J]+Fold+.061*Hammer));
                const bool Lip=J==1||J==11||J==12;
                const double Vein=.87+.13*FMath::Cos(13.3*T+2.7*A)+.11*Hammer;
                const double Vitreous=(J>=5&&J<=7)?Lacquer*Bell*Bell*Vein:0.;
                const double Curl=.48+.31*FMath::Sin(T*11.3+4.18*A)+.16*FMath::Sin(T*36.7-8.*A)+.14*Hammer;
                const C Body=(Hot?Claret:Steel)*float(.41+.74*Curl)+Ash*float(.035+.048*Hammer);
                const C Edge=(Hot?Ash:Pale)*float(.41+.47*Curl+.14*Hammer);
                const C Stone=C(.82f,.022f,.071f)*float(Vitreous*(.54+.52*Curl));
                const C Hue=(Lip?Edge:J==2||J==9?Edge*.37f:J==4||J==8?Pitch:Body)+Stone;
                Cast.Add(Here,Face,Hue,P(.961-.39*Vitreous,Lip?.12+.037*Hammer:.181+.121*Curl+.06*Hammer-.08*Vitreous),
                    P(Lip?.064+.088*Curl:.019+Vitreous*(.26+.37*Curl),1.));
            });
        };
        if(Hot)
        {
            // Chase the shoulder itself. A separate fin beside the
            // swept cup would turn into a second silhouette in profile.
            auto Edge=[&](double T){
                const double A=ArcAt(.391+.159*T);
                return Cup(A,.988,-.71);
            };
            Chase(Edge,.247,.211,Ash,.0,66,V(0.,1.,.28));
            const Armour::Arch Hollow{Cup(2.42,.651,-.91),Cup(2.71,.754,-1.23),
                Cup(2.89,.861,-.98),Cup(ArcAt(.482),.924,-.79)};
            Chase(Hollow,.48,.373,Gunmetal,.0,23);
            // One low shoulder mask and an open bat-wing saddle. The
            // high rear crest stays in silhouette between the front tips.
            const V Fang=Pin(29.26+.54*S,13.8,179.73+.32*S);
            const V Wing=Pin(45.93-.38*S,3.8,187.31-.57*S);
            const V HookTip=Pin(17.69,11.46,169.52);
            Web({Pin(21.3,13.31,155.81),Pin(21.6,17.41,168.2),Pin(24.46,16.9,170.11),Fang},
                {Pin(29.72,13.27,156.96),Pin(33.83,16.61,163.5),Pin(26.38,16.12,171.37),Fang+Pin(.057,0.,0.)},3.51,.036);
            Web({Pin(19.43,11.78,156.4),Pin(19.23,14.61,161.63),Pin(17.33,13.88,160.41),HookTip},
                {Pin(25.46,14.89,161.1),Pin(23.64,16.91,167.82),Pin(18.56,13.11,161.7),HookTip+Pin(.071,0.,0.)},2.89,.0);
            Web({Pin(27.58,14.02,171.43),Pin(29.12,15.46,167.48),Pin(42.97,10.48,177.62),Wing},
                {Pin(29.81,13.31,161.23),Pin(36.48,14.83,162.78),Pin(46.8,7.19,175.38),Wing+Pin(.051,0.,0.)},2.67,.022);
            // Return cuts in the claw follow its concave outside rim.
            // These are chased separately, so only a thin streak reflects
            // when the shoulder turns towards the lens.
            const Armour::Arch Sickle{Pin(22.84,16.3,159.38),Pin(27.73,19.41,163.17),
                Pin(24.47,17.92,168.84),Fang+Pin(.0,.034,-.14)};
            Quill(Sickle,.93,.81,.31*S,Gunmetal,.0,23);
            Chase([&](double T){return Sickle(T)+Pin(-.26,.41,.13);},.129,.116,Ash,.0,26);
            const Armour::Arch Scarp{Pin(18.07,12.41,167.82),Pin(19.09,15.62,160.07),
                Pin(24.11,18.3,163.57),Sickle(.51)};
            Quill(Scarp,1.08,.87,-.19*S,Steel,.0,19);
            Chase([&](double T){return Scarp(T)+Pin(.06,.48,.16);},.193,.145,Ash,.0,23);
            // Pierced counter-edge follows the outer scoop briefly
            // before breaking free into a second, slightly shorter point.
            Web({Pin(36.2,11.14,165.41),Pin(39.66,13.51,169.56),Pin(46.2,7.71,172.94),Pin(47.41,4.91,185.32)},
                {Pin(37.4,11.38,161.1),Pin(39.1,13.23,167.07),Pin(48.62,6.17,171.71),Pin(47.51,4.91,185.32)},1.44,.0);
            Quill({Pin(27.27,14.57,167.44),Pin(32.4,17.03,164.31),Pin(34.1,16.14,166.97),
                   Pin(34.18,13.8,169.61)},1.37,1.24,.57*S,Gunmetal,.0,18);
            Hook({.163,.42},Pin(38.26,16.1,151.64),Pin(32.42,14.8,146.98),Pin(37.24,7.14,139.26),4.12,2.81,-.57,.12);
            Hook({-.52,.46},Pin(21.6,16.72,157.41),Pin(24.06,17.49,157.02),Pin(25.11,15.27,163.11),2.51,1.89,.29,.0);
            Hook({.23,.43},Pin(30.43,16.42,149.41),Pin(36.46,15.81,155.31),Pin(36.71,13.71,158.83),2.53,1.87,-.41,.0);
            Hook({.821,.54},Pin(44.34,8.52,159.42),Pin(35.41,11.32,165.61),Pin(42.16,7.23,171.94),2.63,1.59,.41,.13);
            Hook({.624,.47},Pin(41.8,11.38,154.84),Pin(43.2,12.76,161.84),Pin(39.81,10.61,165.12),2.42,1.64,-.24,.0);
            // Repousse relief around the lower jaw of the mask.
            for(int I=0;I<3;++I)
            {
                const double Z=156.72-1.79*I;
                const Armour::Arch Jaw{Pin(28.7+.61*I,14.74,Z),Pin(35.6,18.3,Z-3.63),
                    Pin(37.27,13.3,Z+.91),Pin(41.23-.45*I,8.41,Z+1.23)};
                Quill(Jaw,1.46,.92,.34*S,Ash,.0,17);
                Chase([&](double T){return Jaw(T)+Pin(-.26,.32,.88);},.217,.14,Ice,.0,15);
            }
            Leaf({-.34,.28},{-.07,.136},{.01,.36},{.21,.17},.79,.673,Ash,.0);
        }
        else
        {
            // Turn the lip into the cheek under the setting. The split
            // bottom ends join back onto the raised body of the mask.
            const Armour::Arch Cheek{Eye+Pin(-3.23,.21,-.19),Eye+Pin(-4.91,.73,-3.12),
                Eye+Pin(1.71,1.31,-2.16),Cup(.173,.399,.36)};
            Quill(Cheek,1.31,.86,.27*S,Rose,.0,23);
            Chase([&](double T){return Cheek(T)+Pin(-.27,.41,.18);},.203,.13,Pale,.0,21);
            Quill({Eye+Pin(3.1,.07,-.52),Eye+Pin(4.34,.83,-3.18),
                   Eye+Pin(-1.3,1.33,-2.93),Cup(-.22,.37,.31)},1.12,.73,-.22*S,Pale,.0,18);
            // Keep the eye and root close against the articulation.
            // Raise only the freestanding cascade above its attachment.
            auto Plume=[&](double X,double Y,double Z){
                const double Lift=rift::sstep(146.f,171.f,float(Z));
                // Sweep the free end out and aft. Keep the heel fixed
                // on the decorated shell even on the shorter left side.
                const double Cant=rift::sstep(166.f,186.f,float(Z));
                const double Short=S<0?.46*FMath::Max(.0,Z-169.):0.;
                return Pin(X+Cant*(S<0?6.81:4.22),Y-4.11*Cant,Z+5.72*Lift-Short);
            };
            // Offset twin flame openwork. The inner leaf turns over
            // the mask, the outer reed returns past it and curls away.
            const double Lean=.47*S;
            const V Inner=Plume(22.27+Lean,16.9,173.08+.31*S);
            const V Beak=Plume(29.6+Lean,15.8,170.1);
            const V High=Plume(41.47+Lean,6.43,192.81-.53*S);
            Web({Plume(15.96,12.81,155.8),Plume(16.66,17.92,163.63),Plume(14.46,16.5,167.52),Inner},
                {Plume(17.24,13.21,155.81),Plume(17.81,19.36,166.4),Plume(23.51,16.94,166.91),Inner+Plume(.041,0.,0.)},2.16,.94);
            Web({Plume(17.1,13.74,157.83),Plume(18.47,18.43,163.9),Plume(26.74,16.93,165.47),Beak},
                {Plume(23.11,14.61,156.71),Plume(21.79,18.26,164.31),Plume(30.91,17.21,161.81),Beak+Plume(.074,0.,0.)},2.17,.69);
            Quill({Plume(19.2,16.21,162.36),Plume(20.3,18.52,170.62),Plume(26.14,16.22,163.41),
                   Plume(25.71,14.24,171.57)},1.67,1.19,.43*S,Pale,.0,18);
            // Enamel shoes overlap on a bent spine. Offset their
            // inner and outer arcs to leave a hole right through the
            // lower setting and another under the two top hooks.
            const V Joint=Plume(31.62,13.43,172.27);
            const V Seat=Plume(36.53,10.96,177.41);
            Web({Plume(24.11,14.32,165.09),Plume(22.84,15.3,170.17),Plume(27.1,14.66,168.23),Joint},
                {Plume(24.37,14.31,165.04),Plume(26.63,15.67,168.71),Plume(30.87,14.89,167.97),Joint+Plume(.066,0.,0.)},1.6,.89);
            Web({Plume(24.21,14.5,165.77),Plume(19.81,15.81,171.26),Plume(28.24,14.61,172.92),Plume(28.47,13.53,174.41)},
                {Plume(24.31,14.49,165.66),Plume(23.01,15.44,170.83),Plume(29.72,14.67,170.41),Plume(28.52,13.54,174.41)},1.01,.07);
            Web({Plume(28.28,13.91,169.98),Plume(29.16,15.62,175.08),Plume(36.83,12.41,171.42),Seat},
                {Plume(28.62,14.06,169.62),Plume(32.11,15.52,172.89),Plume(37.31,12.54,170.63),Seat+Plume(.078,0.,0.)},1.51,.49);
            // The outside plate doubles back around two openwork
            // windows. A tall cutting edge and a shorter opposing tongue
            // overlap at the ankle, with daylight between their blades.
            const V Rib=Plume(38.37,8.73,182.73);
            const V Return=Plume(38.56+Lean,8.46,189.11+.17*S);
            Web({Plume(33.84,11.86,172.91),Plume(34.91,12.81,178.32),Plume(38.26,9.58,177.03),Rib},
                {Plume(34.31,11.94,172.61),Plume(36.57,12.21,175.82),Plume(42.31,8.87,176.63),Rib+Plume(.071,0.,0.)},1.61,.14);
            Web({Plume(36.19,10.22,176.74),Plume(39.81,10.63,181.09),Plume(35.03,9.71,183.72),Return},
                {Plume(36.43,10.26,176.71),Plume(43.83,10.54,182.73),Plume(37.88,9.11,185.64),Return+Plume(.067,0.,0.)},1.31,.69);
            Web({Plume(37.11,9.04,178.75),Plume(41.38,8.57,184.84),Plume(38.36,8.17,186.32),High},
                {Plume(37.49,9.12,178.57),Plume(44.23,9.73,182.21),Plume(40.61,8.43,187.54),High+Plume(.068,0.,0.)},1.39,.31);
            // A small leaf returns towards the socket under the elbow
            // of the casting. Its tip falls behind the bridge.
            const Armour::Arch Spurlet{Seat,Plume(32.69,11.27,176.38),
                Plume(31.87,12.41,174.59),Plume(33.34,12.71,173.21)};
            Quill(Spurlet,.82,.59,-.34*S,Pale,.14,18);
            const Armour::Arch CrownBridge{Joint,Plume(29.27,13.43,176.29),
                Plume(38.32,11.41,174.17),Rib};
            Quill(CrownBridge,.83,.62,.18*S,Pale,.0,23);
            Chase([&](double T){return CrownBridge(T)+Pin(-.23,.29,.12);},.17,.094,Rose,.0,22);
            const Armour::Arch Barb{Plume(37.84,9.52,181.11),Plume(43.12,8.62,182.37),
                Plume(41.47,7.77,179.43),Plume(43.71,7.11,182.61)};
            Quill(Barb,1.08,.76,.14*S,Pale,.17,16);
            const Armour::Arch Dorsal{Plume(39.43,8.41,182.91),Plume(41.91,9.24,185.76),
                Plume(39.47,8.83,187.93),High};
            Chase(Dorsal,.37,.31,Pale,.0,24);
            Quill({Dorsal(.29),Plume(41.14,9.71,184.34),Plume(43.04,8.71,184.91),
                   Plume(42.53,7.26,186.83)},.72,.47,.29*S,Rose,.0,16);
            Quill({Return,Plume(36.75,9.71,185.42),Plume(40.63,8.16,184.69),
                   Plume(40.37,8.33,187.33)},.57,.41,-.61*S,Pale,.0,21);
            const Armour::Arch Flute{Rib,Plume(41.47,11.14,182.61),
                 Plume(36.28,10.06,185.34),Return};
            Chase(Flute,.27,.189,Pale,.0,27);
            Quill({Flute(.33),Plume(35.17,11.81,183.31),Plume(39.93,10.71,179.91),
                   CrownBridge(.68)},.56,.39,.42*S,Rose,.19,21);
            Quill({Joint,Plume(36.28,14.13,171.07),Plume(31.91,13.3,175.89),
                   Seat},.46,.38,.34*S,Pale,.06,21);
            // The lower heel locks into the cup under the rising blade.
            // An incised hook links it to the paired red enamel leaves.
            const Armour::Arch Spur{Plume(29.71,13.56,161.81),Plume(29.27,15.92,168.12),
                Plume(35.14,12.81,169.34),Seat};
            Quill(Spur,1.51,1.11,-.31*S,Pale,.0,24);
            Quill({Spur(.26),Plume(30.63,16.56,168.62),Plume(37.67,13.49,165.97),
                   Plume(35.81,13.37,170.01)},.94,.76,.21*S,Rose,.13,18);
            Quill({Joint,Plume(32.26,14.03,174.78),Plume(31.29,13.76,175.19),Plume(29.14,12.76,175.62)},
                   1.08,.93,.14*S,Pale,.0,18);
            Quill({Seat,Plume(38.42,10.82,173.49),Plume(41.51,9.19,177.83),Plume(39.74,9.46,172.63)},
                   1.18,.79,-.26*S,Pale,.16,18);
            Quill({Plume(25.13,15.57,167.63),Plume(26.52,17.04,166.03),Plume(29.06,15.92,168.22),
                   Plume(28.41,15.31,165.78)},.82,.74,.34*S,Pale,.0,17);
            // Pierced foils and engraved rims set into the inner leaves.
            const Armour::Arch Bezel{Plume(17.18,16.91,158.9),Plume(14.67,19.01,166.92),
                 Plume(21.86,18.43,164.19),Plume(22.19,16.9,172.79)};
            Quill(Bezel,1.04,.82,-.37*S,Pale,.0,28);
            Chase([&](double T){return Bezel(T)+Plume(-.37,.53,-.043);},.167,.148,Rose,.0,24);
            Quill({Bezel(.51),Plume(17.12,19.04,166.14),Plume(13.68,16.67,165.09),Plume(15.83,16.76,162.64)},
                  .98,.74,.37*S,Pale,.0,17);
            Quill({Bezel(.69),Plume(21.92,18.62,166.74),Plume(22.36,18.76,163.32),Plume(20.17,18.23,164.08)},
                  .97,.86,.27*S,Rose,.0,17);
            for(int I=0;I<3;++I)
            {
                const double Z=.38*I;
                const Armour::Arch Graver{Plume(24.63,15.04,166.47+Z),Plume(27.68,17.07,170.51+Z),
                    Plume(30.71,14.63,168.47+Z),Plume(31.42,13.54,172.14)};
                Chase(Graver,I==1?.25:.117,I==1?.191:.09,I==1?Steel:Pale,.0,22);
            }
            // The broad splash sweeps over the outer shoulder. The
            // enamel is thickest near the hook, recessed at its heel.
            const Armour::Arch Inlay{Plume(31.73,15.,155.66),Plume(34.84,16.83,161.38),
                Plume(38.91,17.41,156.4),Plume(40.03,16.24,165.82)};
            Quill(Inlay,.94,.71,-.26*S,Pale,.0,21);
            Chase([&](double T){return Inlay(T)+Pin(.031,.28,-.38);},.133,.096,Rose,.0,19);
            Quill({Inlay(.49),Plume(38.53,17.12,160.41),Plume(37.72,16.74,164.22),
                   Plume(36.17,16.84,162.17)},.86,.68,.19*S,Rose,.0,16);
            const V Tip=Plume(43.14-.84*S,11.43,177.51+.31*S);
            Web({Plume(30.48,14.46,153.91),Plume(33.14,15.61,163.62),Plume(41.8,15.66,161.83),Tip},
                {Plume(31.16,14.32,153.77),Plume(36.13,16.64,163.36),Plume(48.65,14.91,156.04),Tip+Plume(.058,0.,0.)},3.12,.97);
            Web({Plume(32.71,14.63,159.62),Plume(31.83,18.16,168.42),Plume(39.14,15.54,165.31),Plume(36.36,14.53,171.61)},
                {Plume(32.82,14.31,159.61),Plume(36.74,17.82,166.9),Plume(42.38,16.17,163.21),Plume(36.42,14.53,171.61)},2.16,.89);
            Hook({.92,.47},Plume(48.37,15.14,165.31),Plume(40.61,5.48,172.38),Plume(50.26,-1.23,181.77),3.49,2.77,.57,.34);
            Hook({1.07,.612},Plume(42.23,12.42,167.24),Plume(50.43,8.94,169.21),Plume(47.2,6.34,177.43),2.02,1.64,-.91,.0);
            Hook({.48,.67},Plume(32.66,14.93,163.73),Plume(29.92,15.73,166.92),Plume(31.74,13.17,169.94),1.37,1.29,-.47,.0);
            for(int I=0;I<3;++I)
            {
                const double Lift=.81*I;
                const Armour::Arch Fin{Plume(28.7+Lift,13.12,158.+Lift),Plume(35.21+Lift,17.23,165.91+Lift),
                    Plume(38.08+Lift,12.34,154.7+Lift),Plume(42.81+Lift,11.97,153.1-1.42*I)};
                Quill(Fin,1.63,.98,-.28*S,Pale,.0,19);
                Chase([&](double T){return Fin(T)+Plume(.011,.38,-.46);},.183,.162,Rose,.0,18);
            }
            Spike({2.,.57},{41.,-15.,161.},{34.,-16.,168.},{35.,-13.,177.},3.11,2.81,Rose,.49);
            Spike({.41,.16},{33.7,14.,154.},{36.1,12.,147.},{39.,8.,140.},1.62,1.5,Ice,-.63);
            Quill({Plume(31.8,14.,157.88),Plume(36.71,15.,163.4),Plume(40.32,14.3,159.11),
                   Plume(38.04,12.2,166.13)},2.52,1.61,-.57*S,Rose,.0,21);
        }
    }

    void Vambrace(int S)
    {
        Padding(S,true);
        const V Elbow(S*41.11,-3.0,133.6),Hand(S*56.62,15.49,115.49);
        const V Span=Hand-Elbow;
        const V Out=V::CrossProduct(Span,Face).GetSafeNormal()*S;
        const V Ahead=V::CrossProduct(Out,Span).GetSafeNormal()*S;
        auto Rim=[&](double T,double A,double Depth)
        {
            const double R=8.02-3.37*T+.76*FMath::Sin(UE_DOUBLE_PI*T)+Depth+1.07*rift::sstep(.27f,.0f,float(T));
            const double Cusp=.5+.5*FMath::Cos(3.*A+1.57*T);
            const double Fold=.021*FMath::Sin(21.*T+2.*A);
            const double Y=.018+.934*T-.176*FMath::Pow(Cusp,7.)*(1.-T)*(1.-T)+Fold;
            return Elbow+Span*Y+(Out*FMath::Sin(A)+Ahead*FMath::Cos(A))*(R+.427*Cusp);
        };
        Surface(28,57,-S,[&](double T,double U)
        {
            const double A=U*UE_DOUBLE_TWO_PI;
            const bool Lip=T<.039||T>.947;
            const C Cloth=Hot?Steel:C(.074f,.013f,.024f);
            Cast.Add(Rim(T,A,0.),Face,Lip?(Hot?Ice:Rose):Cloth,
                     P(Hot||Lip?.88:.15,Hot||Lip?.21:.434),P(.136,1.));
        });
        Surface(6,57,-S,[&](double T,double U){
            const double A=U*UE_DOUBLE_TWO_PI;
            const V At=Rim(1.,A,-1.41*T)-Span*(T*T*.104);
            Cast.Add(At,Face,T<.25?Pale:Steel,P(.918,.17),P(.127,1.));
        });
        for(int J=0;J<6;++J)
        {
            const double A=UE_DOUBLE_TWO_PI*J/6.;
            const V Axis=Out*FMath::Sin(A)+Ahead*FMath::Cos(A);
            for(int I=0;I<2;++I)
            {
                auto Line=[&](double T)
                {
                    const double Turn=.34*FMath::Sin(6.1*T+J*.43)+I*.34;
                    return Rim(T,A+Turn,.24);
                };
                Chase(Line,I?.37:Hot?1.57:.84,I?.26:.67,Hot?Ice:Rose,I?0.:.25,28,Axis);
            }
        }
    }

    void Sleeve(int S)
    {
        const V Top(S*23.76,-4.2,158.9),End(S*41.11,-3.0,133.6);
        const V Span=End-Top;
        const V Out=V::CrossProduct(Span,Face).GetSafeNormal()*S;
        const V Ahead=V::CrossProduct(Out,Span).GetSafeNormal()*S;
        auto Skin=[&](double T,double A,double H)
        {
            const double Cloth=Hot?.07:.32;
            const double R=10.16-2.27*T+.63*FMath::Sin(3.21*T)+Cloth*FMath::Sin(8.*A+7.*T)-.58*rift::sstep(.81f,1.f,float(T));
            const double Tuck=FMath::Sin(UE_DOUBLE_PI*T);
            const V Bias=V(-S*2.14*Tuck,-.27+.54*T,-1.47*Tuck);
            return Top+Span*T+Bias+(Out*FMath::Sin(A)+Ahead*FMath::Cos(A))*(R+H);
        };
        Surface(27,48,-S,[&](double T,double U){
            const double A=UE_DOUBLE_TWO_PI*U;
            const double Dye=.51+.29*FMath::Sin(7.*A+T*13.)+.19*FMath::Cos(17.*A-5.3*T);
            const bool Edge=T>.94;
            const double Branch=FMath::Sin(4.*A+1.6*FMath::Cos(6.*T)+T*9.);
            const double Tip=.3+.7*FMath::Square(FMath::Square(Branch));
            const C Tint=Hot?C(.294f,.007f,.031f)*float(.62+.52*Tip):Smoke;
            Cast.Add(Skin(T,A,0.),Face,Edge?Steel:Tint*float(.67+.55*Dye),
                     P(Edge?.887:.105,Edge?.19:Hot?.337:.55),P(Hot?.36*Tip:.104,1.));
        });
        for(int J=0;J<6;++J)
        {
            const double A=.93*J-2.37;
            auto Path=[&](double T){return Skin(.106+.862*T,A+.27*FMath::Cos(7.*T+J*.51),.152);};
            const V Axis=Out*FMath::Sin(A)+Ahead*FMath::Cos(A);
            Chase(Path,Hot?.398:.247,.192,Hot?Blood:Rose,Hot?.98:.04,27,Axis);
            if(Hot)
            {
                Arc.Brush(Path,.17,Ruby,.43,20,Axis);
                auto Fork=[&](double T){
                    const double M=.273+.39*T;
                    return Skin(M,A+.27*FMath::Cos(7.*M+J*.51)+.61*(1.-T),.14);
                };
                Chase(Fork,.29,.12,Blood,.63,14,Axis);
            }
        }
    }
};

#include "RiftGuardHem.inl"

template<class TInverse,class TMount,class TMake,class TCloset>
static void Fit(ASkyRiftFighter* Actor,USkeletalMeshComponent* Body,TInverse& Inverse,
                TMount& Mount,TMake& Make,TCloset& Closet)
{
    Body->SetVisibility(true,false);
    for(USkeletalMeshComponent* Suit:Actor->Clothing)
        if(Suit && Cast<URiftFighterChains>(Suit->GetAnimInstance()) && Suit->DoesSocketExist("spine_02"))
            Suit->HideBoneByName(TEXT("spine_02"),PBO_None);
    auto* Pulse=Make();
    Pulse->SetScalarParameterValue(TEXT("Energy"),1.f);
    for(int Form=0;Form<2;++Form)
    {
        const bool Hot=Form==1;
        auto Wear=[&](FName Joint,auto Sculpt)
        {
            if(!Body->DoesSocketExist(Joint))return;
            Sheet Metal,Fire;
            Forge F{Metal,Fire,Hot};
            Sculpt(F);
            auto* Item=Mount(Body,Joint,Inverse(Body,Joint),&Metal,Fire.Faces.IsEmpty()?nullptr:&Fire,Pulse);
            Item->SetLightingChannels(true,false,true);
            Item->SetVisibility(!Hot);
            Closet[Form].Add(Item);
        };
        Wear("spine_05",[Hot](Forge& F){
            F.Jacket();
            if(Hot)F.Plate();
            else for(int Side:{-1,1})F.Pendant(Side);
        });
        Wear("spine_02",[](Forge& F){F.Waist();});
        GuardHem(Wear);
        if(Hot)Wear("neck_01",[](Forge& F){F.Gorget();});
        for(int Side:{-1,1})
        {
            Wear(Side>0?"clavicle_l":"clavicle_r",[Side,Hot](Forge& F){
                F.Shoulder(Side);
                if(!Hot)F.Collar(Side);
            });
            Wear(Side>0?"lowerarm_l":"lowerarm_r",[Side](Forge& F){F.Vambrace(Side);});
            Wear(Side>0?"upperarm_l":"upperarm_r",[Side](Forge& F){F.Sleeve(Side);});
        }
    }
}
}
