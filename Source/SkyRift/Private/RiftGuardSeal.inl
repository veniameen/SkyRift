// Bind-space ornament for the guardian only. Include in RiftFiligree after RiftDiadem.
// Both lenses ride the corresponding FACIAL_*_Eye joint. The opaque layer stops
// the underlying brown eye and strip reflection leaking through the dark pupil.
static void GuardIris(Sheet& Disc,Sheet& Fire,int Sign,bool Risen)
{
    const V Origin=Sign>0?V(3.488,10.8078,187.5292):V(-3.517,10.7665,187.5252);
    constexpr int Rays=152, Rings=14;
    constexpr double Radius[]={0.,.70,.985,1.,.04,.105,.23,.36,.53,.72,.84,.91,.965,1.};
    constexpr double Flame[]={0.,0.,0.,.002,.089,.242,.356,.303,.192,.088,.034,.014,.005,0.};
    constexpr double Wine[]={0.,0.,0.,0.,.063,.279,.361,.271,.22,.128,.202,.149,.032,0.};
    for(int I=0;I<=Rays;++I)
    {
        const double A=UE_DOUBLE_TWO_PI*(I%Rays)/Rays;
        const double X=FMath::Cos(A), Z=FMath::Sin(A);
        const double Spike=FMath::Pow(FMath::Abs(FMath::Cos(A*2.)),8.);
        const double Aperture=Risen?.202+Spike*(.089+.105*Z*Z):.414+.018*FMath::Cos(6.*A);
        const double Ray=.5+.5*FMath::Cos(A*51.+1.8*FMath::Sin(17.*A)+.49*Sign);
        for(int J=0;J<Rings;++J)
        {
            const double R=J<4?Aperture*Radius[J]:Aperture+(1.-Aperture)*Radius[J];
            // The outer fibres fade into the dark sclera. Vary their
            // reach along the circumference without moving the pupil.
            const double Fringe=Risen&&J>7?FMath::Square((J-7)/6.):0.;
            const double Span=R*(Risen?.17:.151)*(1.+Fringe*(.113+.097*Ray));
            const double U=Span*X,W=Span*Z;
            const V At=Origin+V(U*3.39-Sign*.52*Span*Span,
                .036-Sign*.20*U+.115*W-8.15*Span*Span,W*3.33+Span*Span*.32);
            const V Normal=V(U*4.68+.053*Sign,1.,W*4.68-.036).GetSafeNormal();
            const double Fibre=.5+.5*FMath::Sin(28.*A+J*.62+FMath::Sin(13.*A));
            const float Heat=float(.29+.45*Ray+.26*Fibre);
            const C Tint=Risen?C(1.f,.021f+.042f*Heat,.087f+.056f*Heat):
                                  C(.899f,.008f+(J<9?.143f:.014f)*Heat,.006f+.009f*Heat);
            const C Inner=Risen?C(.063f,.001f,.007f):C(.004f,.001f,.002f);
            constexpr float Falloff[]={0.f,0.f,0.f,0.f,.132f,.132f,.132f,.131f,.101f,.053f,.028f,.018f,.012f,.009f};
            const double Dye=Risen?Falloff[J]:(J<12?.21:.018);
            const C Pigment=J<4?Inner:Tint*float(Dye*(.35+.65*Heat));
            const int BaseIndex=Disc.Add(At,Normal,Pigment,P(.17,J<4?.53:.36+.23*Fringe),P(.018,1.));
            const double Power=(Risen?Flame[J]:Wine[J])*(.61+.177*Ray+.323*Fibre);
            // The first eye catches a tiny reflection above the iris. The
            // blood-red form has a diffuse annulus without this hard glint.
            const double Catch=Risen?0.:FMath::Exp(
                -FMath::Square((R*X+.365)/.136)-FMath::Square((R*Z-.147)/.107));
            const C Radiance=Tint*float(Power)+C(1.f,.889f,.674f)*float(.579*Catch);
            const double Gain=Power+.579*Catch;
            const int FireIndex=Fire.Add(At+Normal*(.009+.021*Fringe),Normal,
                Radiance*float(1./FMath::Max(.0001,Gain)),P(0,0),P(0,Gain));
            if(I && J){Disc.Join(BaseIndex,Rings);Fire.Join(FireIndex,Rings);}
        }
    }
}

// Heights sampled along +Y at 2.5 mm spacing on the morphed guardian
// head, across both sides of the neutral expression. The brow field
// stops 4 cm below the eyes, above the two lower tips of the ornament.
// X = 2.25 ... 5.50, Z = 181.4 ... 186.4 in centimetres.
static double GuardCheekSurface(double X,double H)
{
    static constexpr double Depth[21][14]={
        {11.86, 11.62, 11.39, 11.17, 10.95, 10.77, 10.58, 10.38, 10.14,  9.80,  9.38,  8.98,  8.55,  8.08},
        {11.82, 11.61, 11.38, 11.17, 10.97, 10.81, 10.65, 10.46, 10.24,  9.95,  9.56,  9.14,  8.71,  8.25},
        {11.74, 11.53, 11.32, 11.14, 10.99, 10.85, 10.71, 10.54, 10.34, 10.08,  9.73,  9.32,  8.88,  8.41},
        {11.61, 11.42, 11.24, 11.10, 11.00, 10.89, 10.76, 10.61, 10.43, 10.20,  9.88,  9.50,  9.06,  8.58},
        {11.49, 11.31, 11.18, 11.09, 11.01, 10.93, 10.82, 10.68, 10.51, 10.30, 10.02,  9.67,  9.26,  8.76},
        {11.38, 11.24, 11.16, 11.10, 11.04, 10.98, 10.88, 10.75, 10.59, 10.38, 10.13,  9.81,  9.44,  8.98},
        {11.31, 11.21, 11.16, 11.13, 11.08, 11.03, 10.93, 10.81, 10.66, 10.47, 10.24,  9.95,  9.60,  9.19},
        {11.27, 11.21, 11.18, 11.15, 11.12, 11.07, 10.98, 10.86, 10.72, 10.54, 10.33, 10.07,  9.74,  9.36},
        {11.26, 11.22, 11.19, 11.17, 11.14, 11.10, 11.01, 10.91, 10.77, 10.61, 10.41, 10.17,  9.87,  9.50},
        {11.27, 11.22, 11.19, 11.18, 11.15, 11.11, 11.04, 10.94, 10.81, 10.67, 10.48, 10.27,  9.99,  9.65},
        {11.28, 11.22, 11.18, 11.16, 11.14, 11.10, 11.04, 10.96, 10.85, 10.72, 10.56, 10.36, 10.10,  9.79},
        {11.27, 11.20, 11.16, 11.13, 11.11, 11.08, 11.03, 10.96, 10.87, 10.77, 10.62, 10.45, 10.23,  9.94},
        {11.22, 11.15, 11.10, 11.07, 11.05, 11.03, 11.00, 10.95, 10.89, 10.80, 10.68, 10.54, 10.34, 10.09},
        {11.14, 11.06, 11.00, 10.97, 10.96, 10.95, 10.94, 10.91, 10.87, 10.81, 10.72, 10.60, 10.43, 10.21},
        {11.01, 10.94, 10.89, 10.85, 10.84, 10.85, 10.85, 10.85, 10.84, 10.80, 10.73, 10.63, 10.48, 10.27},
        {10.86, 10.79, 10.74, 10.72, 10.72, 10.73, 10.74, 10.76, 10.76, 10.74, 10.69, 10.61, 10.46, 10.26},
        {10.71, 10.64, 10.60, 10.60, 10.61, 10.63, 10.65, 10.66, 10.65, 10.63, 10.59, 10.51, 10.39, 10.20},
        {10.58, 10.53, 10.52, 10.53, 10.55, 10.57, 10.58, 10.57, 10.55, 10.51, 10.46, 10.38, 10.26, 10.09},
        {10.50, 10.47, 10.48, 10.50, 10.52, 10.52, 10.51, 10.49, 10.45, 10.39, 10.32, 10.22, 10.10,  9.92},
        {10.46, 10.47, 10.48, 10.49, 10.50, 10.50, 10.48, 10.44, 10.38, 10.29, 10.20, 10.08,  9.93,  9.76},
        {10.46, 10.47, 10.48, 10.49, 10.50, 10.50, 10.48, 10.44, 10.38, 10.29, 10.20, 10.08,  9.93,  9.76},
    };
    const double U=FMath::Clamp((X-2.25)*4.,0.,13.);
    const double W=FMath::Clamp((H+6.)*4.,0.,20.);
    const int I=FMath::Min(int(U),12),K=FMath::Min(int(W),19);
    const auto Row=[&](int R){return FMath::Lerp(Depth[R][I],Depth[R][I+1],U-I);};
    // The upper return rises with the mobile lower lid, away from the
    // relatively rigid cheek. Leave extra room for a frown and a blink.
    const double Lid=FMath::Clamp((H+1.235)/.515,0.,1.)*FMath::Clamp((5.2-X)/1.1,0.,1.);
    return FMath::Lerp(Row(K),Row(K+1),W-K)+.235+.599*Lid;
}

// Reproject every edge of a stroke, including the copper lining, to the
// sampled face. This prevents the wide ends from cutting across the temples.
static void GuardSeal(Sheet& Rest,Sheet& Paint,Sheet& Sparks)
{
    const C Soot(.088f,.014f,.019f),Copper(.876f,.461f,.212f),Lava(1.f,.025f,.058f);
    for(int Side:{-1,1})
    {
        FRandomStream Sand(Side>0?2543:5401);
        auto Trace=[&](P A,P B,P D,P E,double Width,double Light,bool Dormant=false)
        {
            Sheet& Plate=Dormant?Rest:Paint;
            const int Steps=FMath::Clamp(int((A-E).Size()*21.),14,65);
            constexpr double Edge[]={-1.,-.89,-.77,-.684,-.48,-.205,0.,.175,.42,.71,.83,.94,1.};
            constexpr int Stride=13;
            for(int I=0;I<=Steps;++I)
            {
                const double T=double(I)/Steps;
                const P Centre=Curve(A,B,D,E,T);
                const P Dir=(Curve(A,B,D,E,FMath::Min(1.,T+.001))-
                             Curve(A,B,D,E,FMath::Max(0.,T-.001))).GetSafeNormal();
                const P Across(Dir.Y,-Dir.X);
                const double Wave=FMath::Pow(FMath::Max(.0001,FMath::Sin(T*UE_DOUBLE_PI)),.84);
                const double Vein=FMath::Sin(17.*Centre.X+5.9*Centre.Y+.38*Side);
                const double Breadth=Width*Wave*(.99+.045*FMath::Sin(16.*T)+.042*Vein)
                    *(Dormant?1.:1.15);
                for(int J=0;J<Stride;++J)
                {
                    const double U=Edge[J];
                    const P Q=Centre+Across*((Side*U+.041*Vein)*Breadth);
                    const double H=Q.Y+(Dormant?0.:Q.Y<0?.102:-.044);
                    const auto Surface=[](double X,double Z)
                    {
                        return Z<0.?GuardCheekSurface(X,Z):Relief(true,X,Z)+.227;
                    };
                    const double Depth=Surface(Q.X,H);
                    const double DX=(Surface(Q.X+.06,H)-Surface(Q.X-.06,H))/.12;
                    const double DZ=(Surface(Q.X,H+.06)-Surface(Q.X,H-.06))/.12;
                    const bool Line=J==1||J==11;
                    const bool Lip=J==0||J==3||J==10||J==12;
                    const double Grit=Sand.FRand();
                    // Narrow copper returns and flecks of hot mineral
                    // break up a completely uniform line at portrait scale.
                    const double Flake=.5+.5*FMath::Sin(42.*Q.X+22.*Q.Y+7.*U+.88*Vein);
                    const double Gleam=FMath::Pow(Grit,6.)*(.46+.98*Flake);
                    const V Here(Side*Q.X,Depth+Wave*(Line?.008:.002),187.4+H);
                    const V Normal=V(-Side*DX+(Line?.18*U:.025*U),1.,-DZ+.021*Vein).GetSafeNormal();
                    const C Ground=Dormant?C(.305f,.008f,.018f):C(.426f,.014f,.041f);
                    const C Pigment=Ground*float(.52+.26*Grit+.37*Flake)+C(.2f,.09f,.026f)*float(Gleam);
                    const C Base=Line&&!Dormant?Copper*float(.68+.32*Flake):
                        Lip?Soot*float(.74+.31*Flake)+Pigment*.16f:Pigment;
                    const int Index=Plate.Add(Here,Normal,Base,P(Line?.73:.24,Line?.27+.07*Flake:.388+.143*Flake),P(.016,1));
                    if(I&&J) Plate.Join(Index,Stride);
                    if(!Dormant)
                    {
                        const C Heat=Lava+C(.0f,.311f,.061f)*float(Gleam);
                        const double Power=Light*Wave*(.187+Flake*.243+Gleam*6.37)*(.84+.16*FMath::Cos(12.*T))
                            *(Line?.23:Lip?.51:1.);
                        const int Pixel=Sparks.Add(Here+V(0,.012,0),Normal,Heat,P(U,0),P(0,Power));
                        if(I&&J) Sparks.Join(Pixel,Stride);
                    }
                }
            }
        };
        // A slim carmine insignia survives under the crown. Each lower wing
        // folds back on itself, with a triangular opening above the return.
        if(Side>0)
        {
            Trace({0.,4.47},{.17,3.33},{-.59,2.4},{.03,1.81},.094,0.,true);
            Trace({.18,2.85},{.36,2.38},{-.12,2.25},{.09,1.23},.127,0.,true);
            Trace({0.,1.24},{-.04,1.18},{.07,1.02},{.03,.86},.079,0.,true);
        }
        Trace({.28,2.48},{.44,3.12},{.61,3.78},{1.15,4.36},.122,0.,true);
        Trace({.77,3.82},{.57,3.53},{.61,3.22},{.72,2.78},.073,0.,true);
        Trace({.19,2.11},{.52,2.82},{1.29,2.57},{1.98,3.86},.142,0.,true);
        Trace({.33,1.98},{1.07,2.39},{1.02,1.91},{1.81,3.59},.116,0.,true);
        // Lit form. A curled flame with a hot, hollow seed at its centre.
        Trace({0.,1.72},{.28,2.91},{.38,4.28},{1.52,5.17},.112,.41);
        Trace({.17,2.51},{.59,3.39},{.31,3.4},{.09,3.51},.069,.73);
        Trace({.48,3.61},{1.11,4.69},{.39,4.76},{.08,5.56},.081,.63);
        Trace({.81,4.39},{.72,4.72},{1.18,4.97},{1.28,5.54},.062,.53);
        Trace({0.,3.45},{.72,3.47},{.71,4.28},{0.,4.53},.083,.79);
        Trace({0.,3.65},{.33,3.71},{.29,4.17},{0.,4.26},.102,1.12);
        if(Side>0)
        {
            Trace({.006,1.49},{-.008,1.81},{.08,1.92},{-.038,2.46},.043,.23);
            Trace({0.,2.08},{-.24,3.01},{.35,2.91},{-.08,3.42},.123,.65);
            Trace({0.,3.73},{-.091,3.89},{.054,4.02},{0.,4.15},.121,1.64);
            Trace({-.14,4.47},{-.41,5.28},{.35,5.14},{.06,6.42},.136,.53);
        }

        // Two long hooks bend inwards near the roots of the hair. A second
        // network surrounds a cut lozenge above the orbit on either side.
        Trace({.19,1.64},{1.5,2.75},{.38,3.39},{2.04,4.54},.132,.17);
        Trace({1.09,3.59},{1.64,4.53},{2.19,4.09},{2.62,6.39},.165,.135);
        Trace({2.61,6.38},{2.34,5.5},{1.94,5.65},{1.71,4.95},.129,.087);
        Trace({1.71,4.95},{1.89,5.41},{1.24,5.63},{1.53,6.22},.067,.056);
        Trace({1.46,3.2},{2.08,4.02},{2.78,4.04},{3.47,5.95},.051,.18);
        Trace({.86,1.31},{1.79,1.51},{1.08,3.61},{2.43,3.73},.082,.145);
        Trace({1.46,2.62},{1.87,4.15},{2.83,3.18},{4.24,4.94},.13,.16);
        Trace({1.65,3.31},{2.01,2.35},{2.52,2.58},{3.43,3.58},.075,.14);
        Trace({1.63,2.86},{2.13,2.74},{2.25,2.24},{1.32,1.64},.082,.19);
        Trace({1.13,1.25},{1.75,2.14},{2.17,2.04},{2.88,2.11},.072,.152);
        Trace({2.89,2.08},{2.75,2.88},{3.58,3.55},{3.97,4.69},.084,.123);
        Trace({1.92,2.48},{2.19,2.46},{2.35,2.56},{2.86,2.97},.219,.37);
        Trace({2.22,2.74},{2.37,2.45},{2.44,2.32},{2.79,2.13},.153,.29);
        Trace({1.69,1.27},{2.5,1.94},{3.12,1.2},{3.53,2.72},.114,.14);
        Trace({2.66,1.65},{3.7,1.52},{3.31,3.34},{4.74,4.45},.075,.154);
        Trace({3.61,1.86},{3.95,2.56},{4.31,2.87},{4.98,3.22},.12,.126);
        Trace({3.68,1.89},{3.94,2.02},{4.14,2.36},{4.34,2.69},.058,.09);
        Trace({1.49,1.09},{2.32,1.81},{2.91,1.12},{3.62,2.02},.029,.064);

        // Three branches fan out beneath the orbital shadow. Keep the two
        // skin windows between the inner hook and the long outer fall.
        Trace({2.67,-.71},{2.99,-1.78},{3.18,-1.42},{3.85,-1.94},.091,.275);
        Trace({2.68,-1.01},{2.43,-2.14},{3.76,-1.99},{3.47,-3.39},.069,.117);
        Trace({2.99,-2.08},{3.42,-2.65},{3.36,-2.27},{3.71,-2.11},.129,.172);
        Trace({3.69,-2.07},{3.45,-2.48},{3.5,-2.79},{3.47,-3.38},.075,.099);
        Trace({3.11,-.84},{3.53,-1.76},{4.49,-1.22},{4.88,-2.92},.157,.15);
        Trace({3.83,-.76},{4.17,-1.39},{4.59,-1.23},{5.11,-1.78},.046,.18);
        Trace({3.99,-1.87},{4.38,-2.19},{4.19,-3.27},{5.065,-3.63},.087,.077);
        Trace({3.84,-2.03},{4.09,-3.11},{3.48,-2.61},{4.27,-4.71},.133,.118);
        Trace({3.86,-3.11},{4.44,-3.26},{4.19,-4.65},{4.19,-5.63},.115,.064);
    }
}

// Thin, forged branches: a closed cross-section with a dark return, pale
// knife edges and two concave faces on either side of the folded median.
static void GuardCrown(Sheet& Metal,Sheet& Embers)
{
    using Armour::Arch;
    const C Obsidian(.018f,.006f,.009f),Oxblood(.117f,.009f,.019f);
    const C Pale(.963f,.657f,.477f),Bronze(.402f,.157f,.108f);
    const C Ruby(.549f,.006f,.013f),Coal(.21f,.001f,.004f),Gleam(1.f,.012f,.026f);
    for(int Side:{-1,1})
    {
        auto Pin=[&](double X,double Y,double H){return V(Side*X,Y,187.4+H);};
        auto Leaf=[&](const Arch& Line,double Width,double Twist,bool Lacquer=false)
        {
            constexpr int Rows=28,Stride=17;
            constexpr double Cut[]={-1.,-.943,-.86,-.56,-.27,-.08,0.,.059,.234,.64,.83,.936,1.,.76,.0,-.76,-1.};
            constexpr double Hump[]={0.,.19,.25,.192,.34,.68,1.,.865,.37,.11,.21,.174,0.,-.48,-.77,-.48,0.};
            constexpr double Lip[]={-.87,-.61,-.18,.1,-.38,-.72,-.1,.68,.39,.09,-.16,.52,.9,.42,0.,-.42,-.87};
            for(int I=0;I<=Rows;++I)
            {
                const double T=double(I)/Rows;
                const V Dir=(Line(FMath::Min(1.,T+.001))-Line(FMath::Max(0.,T-.001))).GetSafeNormal();
                const V U=V::CrossProduct(V::RightVector,Dir).GetSafeNormal();
                const V N=V::CrossProduct(Dir,U).GetSafeNormal();
                const double Spin=Side*(Twist*(T-.39)+.081*FMath::Sin(7.*T));
                const V Across=U*FMath::Cos(Spin)+N*FMath::Sin(Spin);
                const V Lift=N*FMath::Cos(Spin)-U*FMath::Sin(Spin);
                const double Bulk=Width*(.002+FMath::Pow(1.-T,.88)*(.47+.81*FMath::Sin(UE_DOUBLE_PI*T)));
                const double Shade=.63+.33*FMath::Sin(T*6.23+.6);
                for(int J=0;J<Stride;++J)
                {
                    const bool Back=J>=13 && J<=15;
                    const bool Foil=J==1||J==11||J==6;
                    const bool Fillet=J==2||J==10;
                    const double Grain=.5+.24*FMath::Sin(41.8*T+J*1.29)+.23*FMath::Cos(55.31*T-J*.86);
                    const V Here=Line(T)+(Across*Cut[J]+Lift*(Hump[J]*(.603+.056*Grain)))*Bulk;
                    const V Normal=(Across*Lip[J]+Lift*(Back?-.9:.91-FMath::Abs(Lip[J])*.68)
                                    +Dir*(.071+.214*T+.113*Grain)).GetSafeNormal();
                    const C Base=(Lacquer?Oxblood:Obsidian)*float(Shade*(J<6?.67:1.55));
                    const C Tone=Foil?Pale*float(.52+.65*Grain):Fillet?Bronze:Base;
                    const P Finish(Foil?.986:.89,Foil?.152:Fillet?.189:.189+.106*Grain);
                    const int Index=Metal.Add(Here,Normal,Tone,Finish,P(Foil?.074:.009,1.));
                    if(I&&J) Metal.Join(Index,Stride);
                }
            }
        };
        auto Wire=[&](const Arch& Rail,double Radius,bool Warm=false)
        {
            Armour::Thorn(Metal,Rail,Radius,.67*Radius,Warm?Oxblood:Obsidian,
                          Warm?Bronze:Pale,Side*.69,21);
        };
        // The shank hugs the skull behind the open temple loops. It does
        // not cross the exposed forehead between the two descending tines.
        // A drop on each ear follows the head, not the clavicle. The
        // fastener is set at the exported Ear4 position below the helix.
        const Arch Hook{Pin(8.14,1.54,-4.91),Pin(8.78,1.47,-5.24),
                        Pin(8.47,1.98,-6.14),Pin(8.58,1.96,-6.56)};
        Wire(Hook,.101,true);
        const Arch Chain{Hook(.84),Pin(8.39,1.88,-7.11),Pin(8.54,1.96,-7.44),Pin(8.41,2.08,-8.99)};
        Wire(Chain,.064);
        for(double K:{.16,.33,.51})
            Armour::Cabochon(Metal,Embers,Chain(K),.074,.095,.0,Pale,Coal,Coal);
        Armour::Cabochon(Metal,Embers,Chain(.71),.199,.391,-.23*Side,Pale,Ruby,Gleam);
        Leaf({Chain(.54),Pin(8.4,1.95,-8.47),Pin(8.76,1.92,-8.97),Pin(8.54,2.07,-9.41)},.191,.85,true);
        const Arch Band{Pin(2.69,11.67,8.85),Pin(6.34,9.97,10.45),
                        Pin(9.93,8.77,6.32),Pin(8.13,.77,2.38)};
        Wire(Band,.59,true);
        const Arch Horn{Pin(2.66,11.97,9.38),Pin(1.81,12.76,9.68),
                        Pin(.85,13.07,8.13),Pin(.33,12.62,5.43)};
        Leaf(Horn,.93,-.61);
        Leaf({Horn(.19),Pin(.71,12.59,10.41),Pin(1.34,11.86,12.99),Pin(.49,9.74,14.73)},.76,-.88);
        Leaf({Horn(.35),Pin(1.73,13.13,10.44),Pin(2.42,12.52,10.11),Pin(1.91,12.19,11.91)},.32,.68,true);
        const Arch Root{Pin(3.43,11.74,9.23),Pin(2.48,12.41,7.99),
                        Pin(3.86,12.47,6.11),Pin(1.19,12.94,4.52)};
        Leaf(Root,.86,-.51,true);
        Leaf({Root(.63),Pin(1.69,12.97,7.77),Pin(1.62,13.43,8.73),Pin(2.27,12.57,10.43)},.47,-.37);
        Leaf({Root(.26),Pin(2.49,13.15,7.29),Pin(3.83,12.87,6.69),Pin(3.02,12.67,5.55)},.23,.56,true);
        Wire({Root(.18),Pin(2.61,12.75,8.42),Pin(2.36,13.11,7.88),Pin(2.81,12.95,6.48)},.29);
        Armour::Cabochon(Metal,Embers,Pin(3.,12.79,7.19),.29,.772,-.09*Side,Bronze,Ruby,Gleam);

        // Raised garnet eye in a double volute. Each coil returns to the
        // saddle at a different depth, leaving real openings at the sides.
        const Arch Outer{Root(.41),Pin(4.98,12.33,9.35),Pin(5.96,10.37,11.78),Pin(4.89,8.48,14.76)};
        Leaf(Outer,.71,.67);
        const Arch Inner{Pin(3.56,12.12,8.68),Pin(1.9,13.05,10.47),
                         Pin(5.85,11.67,11.48),Pin(3.16,9.53,14.23)};
        Leaf(Inner,.57,-.72,true);
        Wire({Outer(.44),Pin(4.74,12.19,9.77),Pin(2.61,13.39,10.93),Pin(2.43,12.99,9.65)},.36,true);
        Wire({Pin(2.85,12.76,9.77),Pin(5.49,13.49,9.43),Pin(3.64,13.32,7.11),Pin(3.51,13.21,8.81)},.31);
        Leaf({Outer(.36),Pin(4.54,12.74,10.54),Pin(5.72,12.32,11.24),Pin(4.19,11.98,12.77)},.49,.62);
        Wire({Outer(.5),Pin(4.72,12.89,12.33),Pin(3.74,12.46,12.21),Pin(2.97,12.13,10.48)},.32);
        Armour::Cabochon(Metal,Embers,Pin(4.01,12.89,10.48),.36,.511,-.46*Side,Bronze,Ruby,Gleam);
        Armour::Cabochon(Metal,Embers,Pin(3.91,12.99,8.76),.237,.36,.19*Side,Pale,Coal,Gleam);

        // Outboard open flames. The negative wedge below the upper loop
        // remains visible even when the head is seen from slightly below.
        const Arch High{Band(.22),Pin(6.1,10.85,10.91),Pin(9.5,8.71,7.32),Pin(10.73,4.8,14.46)};
        Leaf(High,.75,-.53);
        Leaf({High(.33),Pin(6.75,11.23,9.47),Pin(7.23,10.42,10.79),Pin(7.35,8.94,11.93)},.52,.46);
        Wire({High(.66),Pin(9.51,8.32,10.04),Pin(8.1,8.81,13.72),Pin(6.93,8.31,13.26)},.36,true);
        const Arch Loop{Pin(2.24,12.38,4.97),Pin(5.92,12.53,6.44),Pin(8.63,9.42,11.02),Pin(7.82,9.81,7.01)};
        Leaf(Loop,.369,.41);
        Leaf({Loop(.26),Pin(6.65,11.31,6.29),Pin(6.83,11.26,7.72),Pin(5.88,11.03,8.19)},.251,-.62);
        Wire({Loop(.41),Pin(5.99,11.92,7.06),Pin(5.15,10.92,7.5),Pin(5.81,10.79,8.39)},.21);
        Wire({Loop(.62),Pin(7.06,10.12,5.41),Pin(2.11,12.48,4.88),Pin(.93,12.55,4.11)},.14);
        const Arch Tine{Pin(6.98,9.94,6.16),Pin(10.56,9.13,9.28),
                         Pin(10.37,7.39,6.12),Pin(13.82,5.61,9.58)};
        Leaf(Tine,.769,.41);
        Leaf({Tine(.39),Pin(10.3,9.53,7.61),Pin(10.21,8.91,8.43),Pin(10.31,8.17,10.56)},.56,.36);
        Leaf({Tine(.39),Pin(9.35,8.77,8.58),Pin(9.09,8.03,8.17),Pin(10.43,7.01,10.23)},.39,-.56);
        const Arch Spur{Pin(5.39,10.21,6.03),Pin(6.82,10.43,3.98),
                        Pin(8.36,9.38,5.33),Pin(10.69,7.58,7.07)};
        Leaf(Spur,.95,-.74);
        Leaf({Spur(.26),Pin(5.21,11.34,5.21),Pin(6.57,11.44,4.14),Pin(6.84,10.59,6.23)},.48,.37,true);
        Leaf({Spur(.26),Pin(6.11,10.44,4.74),Pin(5.37,10.41,4.66),Pin(5.06,9.76,2.18)},.51,-.26);
        Leaf({Spur(.45),Pin(7.25,10.33,5.24),Pin(6.46,10.68,5.89),Pin(6.83,10.34,6.87)},.44,.37);
        Wire({Spur(.24),Pin(5.93,10.87,5.89),Pin(5.28,11.02,6.01),Pin(4.46,11.83,5.26)},.23);
    }
}
