// Footwork of the dark costume, two sockets per leg. The high point
// of the greave ends below the knee. Nothing bridges the ankle joint.
static void InkGreave(Sheet& Plate,Sheet& Lights,int Sign)
{
    using namespace InkCarving;
    const C Base(.119f,.043f,.025f),Gold(.993f,.597f,.15f),Sun(1.f,.767f,.32f);
    const V Forward=V::RightVector;
    auto Surface=[&](double A,double Z,double D)
    {
        const double T=FMath::Clamp((Z-13.)/29.,0.,1.);
        const double Width=5.28+2.86*FMath::SmoothStep(.04,.79,T);
        const double Toe=1.98*FMath::Square(FMath::Max(0.,1.-T*3.1));
        const double Front=4.26+2.18*T*T+Toe;
        return V(Sign*(12.42-.63*T+(Width+D)*FMath::Sin(A)),
            Front-(Width+.29)*(1.-FMath::Cos(A))+D*FMath::Cos(A),Z);
    };
    for(int H:{-1,1})
    {
        for(int I=0;I<3;++I)
        {
            auto Feather=[&](double T)
            {
                const double Z=14.32+I*3.51+T*(26.34-I*2.15);
                const double Angle=.098+.197*I+(.67+.08*I)*T+.17*FMath::Sin(7.*T+.45*I);
                return Surface(H*Angle,Z,.7+.18*I);
            };
            Chase(Plate,Feather,Forward,I==0?.79:.54,.47,Base,I==1?Bronze:Gold,29,.91,.29);
            Wire(Plate,[&](double T){return Feather(T)+V(0,.39,.11);},Forward,.128,Sun,24,.46);
        }
        auto Curl=[&](double T)
        {
            const double Phi=8.18*T, R=1.-.94*T;
            return Surface(H*(.339+.31*FMath::Cos(Phi)*R),37.3+4.25*FMath::Sin(Phi)*R,1.21);
        };
        Chase(Plate,Curl,Forward,.476,.34,Base,Gold,31,.38,.26);
        Lights.Brush([&](double T){return Curl(T)+V(0,.34,0);},.114,Sun,.86,25);
    }
    for(int I=0;I<2;++I)
    {
        auto Band=[&](double T)
        {
            const double A=(T-.5)*3.79;
            return Surface(A,(I?39.12:13.33)+(I?3.5:1.75)*FMath::Cos(1.46*A),1.01);
        };
        Chase(Plate,Band,Forward,I?1.12:.69,.6,Base,Gold,32,.34,.29);
    }
    Plate.Blade([&](double T){return Surface(.045*FMath::Sin(8.*T),41.8-16.9*T,1.22);},
        2.37,1.02,Gold,Base,.31,Forward,27);
    Wire(Plate,[&](double T){return Surface(0,43.72-10.2*T,2.13);},Forward,.42,Sun,27,.56);
}

static void InkToe(Sheet& Plate,Sheet& Lights,int Sign)
{
    using namespace InkCarving;
    const C Gold(.951f,.534f,.147f),Dark(.177f,.061f,.023f),Foil(1.f,.806f,.392f);
    const V Axis=V(0,.38,1.).GetSafeNormal();
    // The old rolled sole leaves a gap at the turned-up point. Continue
    // the toe shell down to the welt before engraving its upper surface.
    auto Cap=[&](double A,double H)
    {
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Depth=13.7+(11.86-.48*H)*Y;
        const double Z=.20+H*(5.07+3.46*FMath::Pow(FMath::Max(Y,0.),6.)-1.08*X*X);
        return V(Sign*(12.67+.157*Depth+X*(6.38-.63*H)),Depth,Z);
    };
    for(int I=0;I<=32;++I)for(int J=0;J<=8;++J)
    {
        const double A=(I/32.-.5)*3.94,T=J/8.;
        const V N=V(Sign*FMath::Sin(A),FMath::Cos(A),.11+.54*T*T).GetSafeNormal();
        const bool Rim=J==1||J==7;
        const int K=Plate.Add(Cap(A,T),N,Rim?Gold:J==0?Jet:Dark,
            P(Rim?.89:.62,Rim?.226:.312),P(Rim?.233:.055,1));
        if(I&&J)
        {
            if(Sign>0)Plate.Join(K,9);
            else Plate.Faces.Append({K-10,K,K-9,K-10,K-1,K});
        }
    }
    for(int H:{-1,1})
    {
        auto Arc=[&](double T)
        {
            return Cap(H*(.03+T*1.6),.84-.38*FMath::Sin(4.2*T+.26))+V(0,.16,.0);
        };
        Chase(Plate,Arc,V::RightVector,.51,.28,Dark,Gold,20,.43,.45);
        Lights.Brush(Arc,.156,Foil,1.28,23);
    }
    auto Foot=[&](double U,double T)
    {
        const double Width=5.35+1.23*FMath::Sin(UE_DOUBLE_PI*T)-3.36*T*T*T;
        const double Y=5.35+17.71*T-.85*U*U;
        const double Z=7.21+4.57*FMath::Pow(1.-T,4.)+2.44*FMath::Pow(T,5.)-1.91*U*U;
        return V(Sign*(12.71+Y*.157+U*Width),Y,Z);
    };
    for(int I=-3;I<=3;++I)
    {
        const double K=I/3.;
        auto Leaf=[&](double T)
        {
            const double U=K*(.75+.28*FMath::Sin(UE_DOUBLE_PI*T))+.07*FMath::Sin(T*11.+K);
            return Foot(U,T*(1.-.102*FMath::Abs(K)));
        };
        Chase(Plate,Leaf,Axis,I?.92:1.47,I?.43:.77,Dark,I%2?Bronze:Gold,19,.61,.28);
        Wire(Plate,[&](double T){return Leaf(T)+Axis*(I?.43:.71);},Axis,.137,Foil,21,.51);
    }
    for(int I=0;I<2;++I)
    {
        auto Lip=[&](double T)
        {
            const double U=T*2.-1.;
            return Foot(U,(I?.91:.21)+.051*FMath::Cos(4.*U))+Axis*.48;
        };
        Chase(Plate,Lip,Axis,.51,.38,Dark,Gold,26,.42,.49);
        Lights.Brush([&](double T){return Lip(T)+Axis*.38;},.142,Foil,1.38,22,Axis);
    }
}

// One articulated upper arm piece under the larger beast head.
static void InkSleeve(Sheet& Plate,Sheet& Lights)
{
    using namespace InkCarving;
    const V Arm=RiftUpperBack::Tailor(V(-19.6664,-4.1355,146.1251)),Elbow(-37.3162,-3.3507,123.0001);
    const V Dir=(Elbow-Arm).GetSafeNormal();
    const V Across=V::CrossProduct(V::RightVector,Dir).GetSafeNormal();
    const V Front=V::CrossProduct(Dir,Across).GetSafeNormal();
    for(int R=0;R<5;++R)
    {
        const double Ring=R/4.;
        auto Curl=[&](double T)
        {
            const double A=(T-.5)*4.37;
            const double D=.26+.555*Ring+.094*FMath::Sin(2.2*A+1.23*Ring)-.104*FMath::Cos(A);
            return Arm+(Elbow-Arm)*D+(Front*FMath::Cos(A)+Across*FMath::Sin(A))*
                    (7.29+1.14*FMath::Sin(D*4.)+.29*FMath::Sin(5.*A));
        };
        const bool Rim=R==4||R==0;
        Chase(Plate,Curl,Front,2.1,.69,Umber,Rim?Gilt:Bronze,38,.51,Rim?.223:.085);
        Wire(Plate,[&](double T){return Curl(T)+Front*.73;},Front,.33,Gilt,34,.48);
        Lights.Brush([&](double T){return Curl(T)+Front*.84;},.157,C(1.f,.635f,.157f),Rim?1.67:.66,33,Front);
    }
    for(int K=-2;K<=2;K++)
    {
        auto Leaf=[&](double T){
            const double A=K*.425+.34*FMath::Sin(5.3*T+.39*K);
            const double D=.14+.67*T;
            return Arm+(Elbow-Arm)*D+(Front*FMath::Cos(A)+Across*FMath::Sin(A))*
                (7.76+1.14*FMath::Sin(D*4.));
        };
        Chase(Plate,Leaf,Front,1.38,.67,Umber,Gilt,28,.92,.21);
        Wire(Plate,[&](double T){return Leaf(T)+Front*.62;},Front,.18,Pearl,25,.39);
    }
}
