// Included inside RiftFiligree. The thorn has a complete cross section, so
// the camera sees the same forged edge in profile, in front and from behind.
namespace Armour
{
struct Arch
{
    V Root, Knee, Neck, Tip;
    V operator()(double T) const { return Curve(Root,Knee,Neck,Tip,T); }
};

static void Thorn(Sheet& Plate,const Arch& Rail,double Radius,double Depth,
                  C Oil,C Edge,double Spin,int Length=14)
{
    // Narrow, paired silver lips on a recessed bronze ground. Consecutive
    // rows bend together, including the incised line between each pair.
    constexpr int Flutes=24;
    constexpr double Angle[]={0.,.044,.138,.246,.61,.831};
    constexpr double Bevel[]={1.13,1.083,.81,.94,.778,.93};
    constexpr double Slope[]={-.39,.58,.21,.03,.0,-.31};
    constexpr float Polish[]={.98f,.95f,.016f,.48f,.012f,.20f};
    V F=V::RightVector;
    for(int I=0;I<=Length;++I)
    {
        const double T=double(I)/Length;
        const V Tangent=(Rail(FMath::Min(1.,T+.001))-Rail(FMath::Max(0.,T-.001))).GetSafeNormal();
        const V A=V::CrossProduct(F,Tangent).GetSafeNormal();
        F=V::CrossProduct(Tangent,A).GetSafeNormal();
        const double Twist=T*Spin;
        const V U=A*FMath::Cos(Twist)+F*FMath::Sin(Twist);
        const V N=F*FMath::Cos(Twist)-A*FMath::Sin(Twist);
        const double Q=.002+FMath::Pow(1.-T,.94)*(.71+.31*FMath::Sin(T*6.4+.12));
        for(int J=0;J<=Flutes;++J)
        {
            const int Band=J%6;
            const double Phi=UE_DOUBLE_TWO_PI*(J/6+Angle[Band])*.25;
            const double X=FMath::Cos(Phi),Y=FMath::Sin(Phi);
            const double Ripple=.026*FMath::Sin(T*21.+J/6);
            const V Position=Rail(T)+(U*(X*Radius)+N*(Y*Depth))*(Q*(Bevel[Band]+Ripple));
            const double Bias=Slope[Band]+.085*FMath::Sin(T*21.);
            const V Normal=(U*((X-Y*Bias)*Depth)+N*((Y+X*Bias)*Radius)+Tangent*(.28+T*.48)).GetSafeNormal();
            const float Shine=Polish[Band];
            const int K=Plate.Add(Position,Normal,Oil*(1.f-Shine)+Edge*Shine,
                                  P(.62+Shine*.21,.34-.16*Shine),P(.018+.21*Shine,1));
            // Match Blade's clockwise triangle order in the Unreal frame.
            if(I && J)
            {
                constexpr int Stride=Flutes+1;
                Plate.Faces.Append({K-Stride-1,K,K-Stride,K-Stride-1,K-1,K});
            }
        }
    }
}

// Low-set jewel with a stepped bezel, a recessed girdle and a flat table.
// The facet normals are independent at every edge, including the back rim.
static void Cabochon(Sheet& Plate,Sheet& Lights,V At,double Width,double Height,
                     double Rake,C Rim,C Stone,C Hot)
{
    const V Across(FMath::Cos(Rake),0,FMath::Sin(Rake));
    const V Rise(-FMath::Sin(Rake),0,FMath::Cos(Rake));
    constexpr int N=10;
    constexpr double Size[]={1.,.945,.84,.784,.57,.235,.0};
    constexpr double Recede[]={-.42,.058,.14,.037,.395,.59,.63};
    auto Pin=[&](int Row,int Column)
    {
        const double T=Column*UE_DOUBLE_TWO_PI/N;
        return At+(Across*(FMath::Cos(T)*Width)+Rise*(FMath::Sin(T)*Height))*Size[Row]
            +V::RightVector*(Recede[Row]*Width);
    };
    for(int Row=0;Row<6;++Row)for(int J=0;J<N;++J)
    {
        const V A=Pin(Row,J), B=Pin(Row,J+1), D=Pin(Row+1,J), E=Pin(Row+1,J+1);
        const V Normal=V::CrossProduct(D-A,B-A).GetSafeNormal();
        const float Shade=Row<3?1.f:float(.73+.23*FMath::Cos(2.4*J+Row));
        const C Tint=Row<3?Rim:Stone*Shade;
        const P Finish(Row<3?.82:.31,Row<3?.245:.145), Light(Row<3?.032:.26,1.);
        const int Base=Plate.Add(A,Normal,Tint,Finish,Light);
        Plate.Add(D,Normal,Tint,Finish,Light);
        Plate.Add(B,Normal,Tint,Finish,Light);
        Plate.Faces.Append({Base,Base+2,Base+1});
        if(Row!=5)
        {
            Plate.Add(E,Normal,Tint,Finish,Light);
            Plate.Faces.Append({Base+1,Base+2,Base+3});
        }
    }
    Lights.Brush([&](double T)
    {
        return At+Rise*((2.*T-1.)*Height*.56)+V::RightVector*(Width*.645);
    },Width*.49,Hot,.49,9);
}
}

// One clavicle per side. The two profiles share no mirrored fan of leaves.
static inline void Cuirass(Sheet& Metal,Sheet& Ember,bool Boss,int Sign)
{
    using namespace Armour;
    const double Z=Boss?167.2:153.4;
    auto Pt=[&](double X,double Y,double H){return V(Sign*X,Y,Z+H);};
    const V Out=V(0.,1.,.48).GetSafeNormal();
    const C Edge=Boss?C(.747f,.52f,.45f):C(.993f,.613f,.165f);
    const C Return=Boss?C(.694f,.273f,.138f):C(1.f,.909f,.616f);
    const C Dark=Boss?C(.086f,.021f,.037f):C(.149f,.056f,.015f);
    const C Heat=Boss?C(1.f,.012f,.056f):C(1.f,.664f,.16f);
    if(Boss)
    {
        // Twin recurved spurs, with a separate rear sweep and a negative
        // space below each hooked tip. The cap descends over the old eave.
        const Arch Fork{Pt(19.,-2.,1.),Pt(24.,-5.8,11.),Pt(32.4,-8.,1.7),Pt(40.9,-11.2,21.1)};
        Thorn(Metal,Fork,5.86,5.99,Dark,Edge,1.31*Sign,17);
        Thorn(Metal,{Pt(21.,1.,1.4),Pt(27.5,2.1,8.4),Pt(23.8,-1.7,8.5),Pt(27.2,-4.5,14.4)},
              3.93,3.8,Dark,Return,-.77*Sign);
        Thorn(Metal,{Pt(24.,6.1,-3.),Pt(39.,8.4,-6.),Pt(33.7,1.5,6.7),Pt(43.,-4.,16.8)},
              5.3,5.23,Dark,Edge,-.83*Sign);
        const Arch Horn{Pt(22.,11.,-2.),Pt(28.6,16.3,-4.7),Pt(34.,14.4,4.1),Pt(34.1,10.6,9.3)};
        Thorn(Metal,Horn,5.6,3.8,Dark,Return,1.27*Sign);
        const Arch Fang{Pt(24.9,10.8,-1.),Pt(31.3,16.,.7),Pt(35.5,16.,-8.),Pt(32.4,12.2,-17.)};
        Thorn(Metal,Fang,3.52,2.46,Dark,Edge,-.85*Sign,13);
        const Arch Curl{Pt(17.,8.,1.4),Pt(20.,15.4,-6.),Pt(26.,18.7,5.6),Pt(30.,16.5,5.45)};
        Metal.Blade(Curl,2.17,1.02,Edge,Dark,.054,Out,14);
        const Arch Beak{Pt(27.,13.,-4.),Pt(23.1,17.1,-8.7),Pt(21.,15.,-3.1),Pt(17.2,13.6,-7.2)};
        Metal.Blade(Beak,2.4,1.04,Return,Dark,.045,Out,13);
        Cabochon(Metal,Ember,Pt(28.3,17.1,-2.),1.79,3.15,-.66*Sign,Edge,
                 C(.74f,.008f,.025f),Heat);
        // Swept ridge visible behind the shoulder in the low side view.
        const Arch Outer{Pt(17.,-11.,-2.),Pt(29.,-20.,-3.),Pt(37.,-13.,4.7),Pt(39.1,-8.8,17.)};
        Metal.Blade(Outer,3.36,1.31,Edge,Dark,.036,V(0.,-.75,.66),15);
    }
    else
    {
        const bool bMantle=Sign<0;
        const Arch Fastening{Pt(6.7,9.,2.),Pt(12.4,14.4,-2.8),Pt(17.9,11.,1.),Pt(20.,1.,4.3)};
        Metal.Blade(Fastening,1.39,.66,Edge,Dark,.053,Out,15);
        if(!bMantle)return;
        // A single raised wing swept around a jade setting. The opposite
        // side keeps an open neckline and a small gold clasp.
        const Arch Crest{Pt(12.7,8.81,.8),Pt(18.9,6.3,11.3),Pt(25.,-2.2,2.7),Pt(31.,-9.,11.1)};
        Thorn(Metal,Crest,4.65,4.16,Dark,Return,-.92,16);
        const Arch Bill{Pt(11.9,10.6,.4),Pt(18.,14.73,5.2),Pt(21.3,12.3,.4),Pt(28.6,2.,9.74)};
        Thorn(Metal,Bill,3.33,2.53,Dark,Edge,.91);
        for(int J=0;J<3;++J)
        {
            const Arch Wing{Pt(13.+2.*J,10.,-1.-1.1*J),Pt(20.,13.,-3.-3.2*J),
                            Pt(24.6,5.7,5.43-4.*J),Pt(33.8-1.6*J,-7.,7.1-4.8*J)};
            Metal.Blade(Wing,2.3,.96,J==1?Return:Edge,Dark,.065,Out,16);
        }
        Cabochon(Metal,Ember,Pt(19.65,14.45,2.2),1.41,2.36,.71,Edge,
                 C(.013f,.337f,.194f),C(.092f,1.f,.551f));
        const Arch Hook{Pt(14.,9.,-3.),Pt(18.,14.6,-3.6),Pt(27.,11.,-.7),Pt(24.,6.,7.2)};
        Metal.Blade(Hook,1.48,.67,Edge,Return,.041,Out,15);
        const Arch Reverse{Pt(11.,-8.,1.),Pt(18.6,-21.,-4.2),Pt(25.,-18.,.43),Pt(30.9,-12.,12.)};
        Metal.Blade(Reverse,2.7,.84,Edge,Dark,.042,V(0.,-.8,.6),17);
    }
    // Chased scroll, from the jewelled eye through a separating spur.
    // Each end travels back into the fitting to keep the profile clean.
    const double CX=Boss?28.3:19.65,CY=Boss?17.1:14.45,CZ=Boss?-2.:2.2;
    for(int Side:{-1,1})
    {
        const double H=Boss?3.77:2.79;
        const Arch Rim{Pt(CX-4.34,CY-1.6,CZ-1.2*Side),
                       Pt(CX-2.02,CY+1.01,CZ+H*Side),
                       Pt(CX+.46,CY+.47,CZ+H*1.52*Side),
                       Pt(CX+6.6,CY-5.6,CZ+1.23*Side)};
        Metal.Blade(Rim,.76,.35,Edge,Dark,.17,Out,14);
        Metal.Blade([&](double T)
        {
            return Rim(T)+V(0.,-.12,Side*(.8+1.23*T));
        },.244,.12,Return,Dark,.186,Out,12);
    }
    const Arch Curl{Pt(CX-4.61,CY-.84,CZ+2.53),Pt(CX-7.7,CY-1.58,CZ+.22),
                    Pt(CX-4.34,CY-.17,CZ-1.78),Pt(CX-4.4,CY-.16,CZ+.16)};
    Metal.Blade(Curl,.65,.31,Return,Dark,.145,Out,14);
}

// Mount to spine_05, independently of the moving clavicles. Y offsets
// trace the measured front envelope of SK_Boss and SK_Hero in centimetres.
static inline void CuirassChest(Sheet& Metal,Sheet& Ember,bool Boss)
{
    const double Z=Boss?167.2:153.4;
    const C Edge=Boss?C(.42f,.259f,.252f):C(.91f,.593f,.14f);
    const C Oil=Boss?C(.041f,.011f,.025f):C(.16f,.068f,.013f);
    const C Glaze=Boss?C(.372f,.011f,.021f):C(.69f,.466f,.131f);
    const C Glow=Boss?C(.91f,.013f,.063f):C(1.f,.632f,.161f);
    for(int Sign:{-1,1})
    {
        auto On=[&](double X,double H,double Lift)
        {
            const float Load=rift::sstep(2.f,-8.f,float(H));
            const double Depth=Boss?11.2+10.74*Load-.0163*X*X:10.+6.46*Load-.023*X*X;
            return V(Sign*X,Depth+Lift,Z+H);
        };
        const V Plane=V(Sign*.21,1.,.22).GetSafeNormal();
        for(int I=0;I<(Boss?3:2);++I)
        {
            auto Rib=[&](double T)
            {
                const double X=Curve(.14,5.64,13.1,17.66-I*.76,T);
                const double H=Curve(-11.13-I*5.45,-1.-I*6.,-9.-I*5.4,2.-I*6.05,T);
                return On(X,H,Boss?1.41:.93);
            };
            const double R=Boss?2.15:1.55;
            Metal.Blade(Rib,R,Boss?.97:.48,Edge,Oil,.037,Plane,15);
            auto Lit=[&](double T)
            {
                return Rib(.107+T*.823)+V(Sign*.31,Boss?.92:.45,-R*.644);
            };
            Metal.Blade(Lit,.34*R,.19,Glaze,Glaze,.35,Plane,12);
            Ember.Brush([&](double T){return Lit(T)+V(0,.27,0);},R*.19,Glow,.39,11);
            // Recurved flame emerging from each rib and curling back under.
            auto Hook=[&](double T)
            {
                const double Angle=T*UE_DOUBLE_TWO_PI*.864;
                const double Radius=(1.-T*.86)*(Boss?2.51:2.22);
                return Rib(.59)+V(Sign*Radius*FMath::Sin(Angle),.7+.47*T,
                                       Radius*FMath::Cos(Angle)+2.19);
            };
            Metal.Blade(Hook,.42,.226,Edge,Oil,.191,Plane,17);
        }
        auto Collar=[&](double T)
        {
            const double X=Curve(.27,3.16,7.5,10.42,T);
            const double H=Curve(-7.3,-3.84,.85,3.3,T);
            return On(X,H,.98);
        };
        Metal.Blade(Collar,.95,.46,Edge,Oil,.043,Plane,12);
    }
    Armour::Cabochon(Metal,Ember,V(0.,Boss?23.58:17.45,Z-(Boss?15.6:10.91)),
                      Boss?1.68:1.04,Boss?3.29:2.08,0.,Edge,Glaze,Glow);
}
