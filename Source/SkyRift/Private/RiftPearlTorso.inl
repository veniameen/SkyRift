// Included inside RiftFiligree after RiftInkTorso.inl. Share the fitted skin
// surface with the ink costume, but keep the pearl pattern and finish separate.
namespace PearlMantle
{
enum class Mount { Throat, Collarbone, Torso };
enum class Brush { Light, Crest, Fold, Thread };

struct Pen
{
    Sheet& Foil;
    Sheet& Arc;
    Mount Zone;
    double Sign;

    V Surface(P Q) const
    {
        const double X=FMath::Abs(Q.X);
        if(Zone!=Mount::Torso)
        {
#if !UE_BUILD_SHIPPING
            const auto& Stand=RiftFigureStand::Costume();
            if(Stand.Valid())return Stand.Surface(1,Q);
#endif
            V Skin=InkMantle::ThroatProfile(Q,Zone==Mount::Collarbone);
            // ThroatProfile flares the two sternomastoids separately. Across
            // the central V blend that offset through the centreline instead
            // of jumping from -.21 to +.21 cm at the last pair of vertices.
            if(X<.94)
            {
                const double Z=Q.Y+.36*(Skin.Y-4.);
                const double Bend=rift::sstep(152.2f,154.6f,float(Z))*rift::sstep(158.9f,156.3f,float(Z));
                Skin.X-=FMath::Sign(Q.X)*.21*Bend*rift::sstep(.94f,0.f,float(X));
            }
            if(Zone==Mount::Throat)
            {
                // The portrait fit fills the B-row of the upper throat.
                // Rejoin it up to the jaw, then let the stroke narrow to a
                // point before the head takes over the skinning weights.
                const double Jaw=rift::sstep(157.7f,160.4f,float(Q.Y))*rift::sstep(1.3f,2.77f,float(X));
                Skin.Y+=.79*Jaw;
                Skin.Z+=.23*Jaw;
            }
            return Skin;
        }
        // Stretch the two scrolls down the pectorals, keeping the collar fixed.
        // Apply this before the surface lookup, including on the foil edges.
        const double Shoulder=rift::sstep(4.7f,10.6f,float(X))*rift::sstep(149.f,153.3f,float(Q.Y));
        Q.Y-=4.49*rift::sstep(152.f,136.f,float(Q.Y))+.88*Shoulder;
        // Carry the paired ornament over the two differently turned muscles.
        // Distort the whole coordinate field, so adjacent strokes stay joined.
        const double Fold=rift::sstep(.42f,6.f,float(X))*rift::sstep(153.f,148.f,float(Q.Y));
        Q.X+=Fold*(.183*FMath::Sin(.92*Q.Y+.47*Q.X)+.107*FMath::Sin(1.37*Q.X-.31*Q.Y));
        Q.Y+=Fold*(.15*FMath::Sin(.87*Q.X-.38*Q.Y)+.12*FMath::Cos(.49*Q.X+1.02*Q.Y));
#if !UE_BUILD_SHIPPING
        const auto& Stand=RiftFigureStand::Costume();
        if(Stand.Valid())return Stand.Surface(0,Q);
#endif
        return InkMantle::Drape(Q);
    }

    // Knots carry lateral distance, tilted height and pressure. The soft
    // penumbra is part of the same ribbon, so it remains on the skin in
    // profile and is still present when post-process bloom is disabled.
    void Stroke(double Width,double Energy,std::initializer_list<V> Knots,Brush Finish=Brush::Light)
    {
        const V* Pin=Knots.begin();
        const int Count=int(Knots.size());
        const bool Cervical=Zone!=Mount::Torso;
        const bool Gild=Finish!=Brush::Light;
        const bool Flute=Finish==Brush::Fold;
        const bool Wire=Finish==Brush::Thread;
        const C Tint[]={C(1.f,.702f,.069f),C(1.f,.608f,.035f),
                        C(1.f,.482f,.017f),C(1.f,.373f,.008f),C(1.f,.313f,.007f)};
        constexpr double Reach[]={0.,.45,.94,1.84,4.3};
        constexpr double Density[]={1.,.819,.477,.168,.026};
        const double Phase=Pin[0].Y*1.76+Pin[1].X*.93;
        const double Ridge=FMath::Cos(Phase)>.0?1.:-1.;
        int Row=0;
        for(int I=1;I<Count;++I)
        {
            const V A=Pin[I-1],B=Pin[I];
            const V Out=(B-Pin[FMath::Max(I-2,0)])*.157;
            const V In=(Pin[FMath::Min(I+1,Count-1)]-A)*.157;
            const int Steps=FMath::Clamp(FMath::CeilToInt((B-A).Size()*(Cervical?4.1:3.1)),5,24);
            for(int J=I==1?0:1;J<=Steps;++J,++Row)
            {
                const double T=double(J)/Steps;
                const V Key=Curve(A,A+Out,B-In,B,T);
                const V D=Out*((1.-T)*(1.-T))+(B-In-A-Out)*(2.*T*(1.-T))+In*(T*T);
                const P Q(Sign*Key.X,Key.Y);
                const P Across=P(D.Y,-Sign*D.X).GetSafeNormal();
                const V Dx=Surface(Q+P(.25,0))-Surface(Q-P(.25,0));
                const V Dz=Surface(Q+P(0,.25))-Surface(Q-P(0,.25));
                const V N=V::CrossProduct(Dz,Dx).GetSafeNormal();
                const double Neck=Cervical?1.:FMath::Clamp((Q.Y-150.8)*.21,0.,1.);
                const double Clavicle=Cervical?FMath::Clamp(1.-FMath::Abs(Q.Y-152.6)*.53,0.,1.):
                    FMath::Clamp(1.-FMath::Abs(Q.Y-155.4)*.26,0.,1.);
                const double Base=Cervical?.236+.29*Clavicle:.281+.105*Neck+.278*Clavicle;
                const double FoldDepth=Flute?-.085:Wire?.036:.0;
                V Lift=N*(Base+FoldDepth)+V(0.,Cervical?.124+.18*Clavicle:.086*Neck+.19*Clavicle,0.);
#if !UE_BUILD_SHIPPING
                const auto& Stand=RiftFigureStand::Costume();
                if(Stand.Valid())Lift=N*((Cervical?Stand.Param(61).X:Stand.Param(61).Y)+FoldDepth);
#endif
                const double Pressure=FMath::Max(.001,Key.Z);
                const double Along=(I-1.+T)/(Count-1.);
                const double Flow=FMath::Sin(8.13*Along+Phase);
                const double Turn=FMath::Sin(.65*Q.X+.83*Q.Y+Phase);
                const double Flame=FMath::Pow(.5+.5*FMath::Cos(1.11*Q.X-.54*Q.Y+Phase*.41),3.);
                const double Span=Width*Pressure*(Cervical?1.19:Gild?1.08:1.44)*(1.+.086*Flow+.073*Turn);
                const double Power=Energy*FMath::Min(1.,Pressure*1.61)*(.77+.21*Flame+.11*Turn)*(Gild?.79:.97);
                if(!Flute&&!Wire)for(int L=-4;L<=4;++L)
                {
                    const int M=FMath::Abs(L);
                    const double U=L<0?-Reach[M]:Reach[M];
                    const double Beam=Gild?.54+.17*Flame:Cervical?1.07:1.;
                    const V Here=Surface(Q+Across*(Span*U*Beam))+Lift+N*(Gild?.078*Span:0.);
                    const int K=Arc.Add(Here,N,Tint[M],P(M==4?1.:0.,0),P(0,Power*Density[M]));
                    if(Row && L>-4) Arc.Join(K,9);
                }
                // A dark folded return bounds a thin glint and a recessed
                // golden channel. Leave the throat and sternum translucent.
                if(Gild)
                {
                    const V Side=(Dx*Across.X+Dz*Across.Y).GetSafeNormal();
                    // The ridges roll from one side to the other. The broad
                    // chased folds underneath catch a softer return, with a
                    // dark recess along one edge and a brass lip on the other.
                    constexpr double Cut[]={-1.39,-1.23,-1.1,-.97,-.82,-.62,-.36,0.,.39,.62,.78,.91,1.07,1.22,1.39};
                    constexpr double Rise[]={-.21,.06,.22,.33,.23,.09,.04,-.04,.08,.28,.36,.33,.15,-.02,-.25};
                    constexpr double Bank[]={-1.2,-1.11,-.52,.04,.65,.49,.21,-.07,-.41,-.73,-.19,.53,1.03,1.24,1.4};
                    constexpr double Metal[]={.13,.37,.93,1.,.54,.72,.91,.94,.79,.51,.89,1.,.55,.19,.085};
                    constexpr double Bevel[]={-.19,.06,.15,.25,.32,.38,.35,.27,.12,.08,.14,.23,.21,.06,-.21};
                    constexpr double Face[]={-1.42,-.91,-.76,-.55,-.39,-.08,.14,.35,.63,.24,-.39,-.26,.33,1.08,1.28};
                    constexpr double Bronze[]={.43,.55,.72,.86,.75,.66,.57,.45,.28,.21,.46,.88,.72,.34,.23};
                    const double Roll=.19*Flow+.13*Turn;
                    const int Columns=Wire?7:15;
                    constexpr int Narrow[]={0,2,4,7,10,12,14};
                    for(int L=0;L<Columns;++L)
                    {
                        const int M=Wire?Narrow[L]:L;
                        const double U=Cut[M]+Roll*(1.-.516*Cut[M]*Cut[M]);
                        const int Band=Ridge>0.?M:14-M;
                        const double Height=Flute?Bevel[Band]:Rise[Band];
                        const double Slope=Flute?Face[Band]:Bank[Band];
                        const double Radius=Span*(.93+.26*Turn);
                        const V Here=Surface(Q+Across*(Span*U))+Lift+N*(Radius*Height-.018);
                        const V Normal=(N+Side*(Ridge*Slope+.28*Roll)).GetSafeNormal();
                        const double Glint=FMath::Pow(.5+.5*FMath::Sin(7.43*U+10.2*Along+Phase),4.);
                        const double Incidence=.76+.13*Flow+.12*Turn+.25*Glint;
                        const float Burnish=float(FMath::Clamp((Flute?Bronze[Band]:Metal[Band])*Incidence,0.,1.));
                        const C Shadow=Flute?C(.102f,.043f,.031f):C(.041f,.016f,.009f);
                        const C Amber=Flute?C(.79f,.379f,.133f):C(.996f,.586f,.123f);
                        const C BaseGold=Shadow*(1.f-Burnish)+Amber*Burnish;
                        const float Flash=Burnish*float((Band==3||Band==11?.47:.19)*(.67*Flame+.63*Glint));
                        const C Gold=BaseGold*(1.f-Flash)+C(1.f,.874f,.49f)*Flash;
                        const double Sheen=Flute?.12+.11*Glint:Wire?.28+.28*Flame:.22+.36*Flame;
                        const int K=Foil.Add(Here,Normal,Gold,P(Flute?.68:.92,Flute?.36:.234-.062*Glint),
                            P(Sheen*Burnish,1));
                        if(Row && L)Foil.Join(K,Columns);
                    }
                }
            }
        }
    }
};
}

static void PearlNeck(Sheet& Metal,Sheet& Lights)
{
    for(int S : {-1,1})
    {
        PearlMantle::Pen Pen{Metal,Lights,PearlMantle::Mount::Throat,double(S)};
        // The tall outer stroke follows the sternomastoid. The much shorter
        // pair inside it closes into a separate point under the chin.
        Pen.Stroke(.19,1.81,{{4.02,161.64,0},{3.64,161.26,.24},{3.24,160.91,.45},
            {2.93,160.28,.53},{2.7,159.51,.59},{2.42,158.24,.76},
            {2.09,156.18,.82},{1.71,154.64,1.01},{1.21,153.59,.96},
            {.68,152.84,.87},{.23,152.27,.87},{0.,152.11,.24}});
        Pen.Stroke(.227,1.67,{{1.96,159.66,0},{1.68,158.65,.31},{1.21,157.49,.72},
            {.71,156.39,.81},{.32,155.58,1.01},{0.,154.96,.28}});
        Pen.Stroke(.101,1.25,{{1.24,158.85,0},{.95,157.85,.54},{.58,156.98,.83},
            {.25,156.08,.91},{0.,155.27,0}});
        Pen.Stroke(.062,.96,{{3.22,160.87,0},{2.88,160.21,.62},{2.64,159.66,.48},
            {2.45,158.92,.34},{2.37,158.29,0}});
    }
}

static void PearlClavicles(Sheet& Metal,Sheet& Lights)
{
    for(int S : {-1,1})
    {
        PearlMantle::Pen Pen{Metal,Lights,PearlMantle::Mount::Collarbone,double(S)};
        // Close the forks on the spine rather than bridging moving bones.
        Pen.Stroke(.154,1.47,{{3.14,156.67,0},{3.03,155.31,.61},{2.76,154.19,.86},
            {2.3,153.36,.74},{1.54,152.69,.75},{.87,152.29,.94},{.34,152.03,0}});
        Pen.Stroke(.157,1.41,{{5.96,158.35,0},{5.55,157.91,.51},{4.84,157.58,.81},
            {4.38,156.62,.76},{4.23,155.16,.63},{4.3,153.54,.81},
            {4.65,152.25,.89},{5.08,151.67,0}});
        Pen.Stroke(.113,1.27,{{4.92,157.52,0},{5.29,155.64,.85},{6.1,154.15,.8},
            {6.93,153.29,.69},{7.83,152.88,0}});
    }
}

static void PearlChest(Sheet& Metal,Sheet& Lights)
{
    using PearlMantle::Brush;
    PearlMantle::Pen Spine{Metal,Lights,PearlMantle::Mount::Torso,1.};
    Spine.Stroke(.44,2.61,{{0.,153.93,0},{0.,152.41,.84},{0.,149.5,.94},
        {0.,146.1,1.04},{0.,143.32,.91},{0.,141.54,.66},{0.,139.12,.97},
        {0.,137.86,.42},{0.,135.53,0}});
    for(int S : {-1,1})
    {
        PearlMantle::Pen Pen{Metal,Lights,PearlMantle::Mount::Torso,double(S)};
        // The two arcs sweeping over each clavicle converge on the sternum.
        Pen.Stroke(.277,1.61,{{12.47,151.39,0},{11.91,152.15,.46},{10.81,152.81,.85},
            {9.13,153.32,.86},{7.18,153.52,.74},{5.29,153.2,.93},{3.25,152.84,.77},
            {1.54,152.12,1.01},{.58,151.05,.87},{0.,149.34,0}});
        Pen.Stroke(.148,1.57,{{11.64,152.47,0},{10.29,152.59,.81},{8.54,152.66,.56},
            {6.63,152.75,.9},{4.59,152.07,.68},{2.57,151.02,.92},
            {1.07,149.64,.8},{.26,147.81,0}});
        Pen.Stroke(.102,1.11,{{10.06,153.38,0},{8.37,153.63,.54},{7.17,153.93,.84},
            {5.62,153.85,.68},{4.17,153.53,0}});
        Pen.Stroke(.11,1.38,{{7.32,152.67,0},{5.71,152.23,.88},{4.43,151.52,.58},
            {2.71,150.01,.82},{1.46,148.38,.74},{.46,146.29,0}});

        // Inner volute with a gold edge, opening into a long lower sweep.
        Pen.Stroke(.449,1.92,{{3.31,143.32,0},{3.23,143.7,.58},{3.64,143.97,.71},
            {4.04,143.59,.76},{3.84,142.94,.76},{3.12,142.57,.96},{2.34,142.96,1.02},
            {2.06,143.76,.97},{2.49,144.98,1.13},{3.89,145.51,1.07},
            {5.16,144.95,.96},{5.79,143.89,.89},{6.1,142.78,.93},
            {6.18,142.52,.84},{6.23,142.43,0}},Brush::Crest);
        Pen.Stroke(.301,1.63,{{.47,142.69,0},{.89,143.62,.64},{1.35,144.89,.72},
            {2.72,146.57,.87},{4.42,147.74,1.04},{5.16,148.66,.79},
            {6.47,149.18,.92},{7.49,150.06,.64},{8.27,151.63,0}},Brush::Crest);
        Pen.Stroke(.245,1.21,{{2.15,145.31,0},{3.31,145.97,.75},{4.38,146.06,1.01},
            {4.92,146.57,.6},{4.96,147.51,.91},{5.48,148.57,0}},Brush::Crest);
        Pen.Stroke(.168,1.02,{{5.54,142.95,0},{5.4,142.41,.67},{4.68,141.97,.82},
            {3.43,141.55,.78},{2.68,141.81,.87},{2.,141.71,.74},
            {1.36,142.22,.55},{.83,143.19,0}},Brush::Thread);
        Pen.Stroke(.081,1.51,{{1.31,143.36,0},{1.7,142.56,.74},{2.18,142.21,.99},
            {2.78,142.18,.9},{3.08,141.89,0}});

        // Counterturn above the outer breast, leaving a gap of bare skin
        // around the curl. A second long flame follows the shoulder.
        Pen.Stroke(.31,1.63,{{10.42,149.56,0},{10.08,149.62,.83},{10.02,150.15,.84},
            {10.52,150.66,.81},{11.19,150.35,.81},{11.32,149.36,.86},
            {10.83,148.58,.85},{9.75,148.38,.8},{9.03,149.22,.82},
            {8.97,150.55,.73},{8.59,151.42,0}},Brush::Crest);
        Pen.Stroke(.26,1.53,{{12.83,147.19,0},{11.81,147.71,.9},{10.98,148.16,.93},
            {10.16,148.05,.74},{9.08,148.11,.84},{8.21,148.61,.62},{7.87,149.43,0}},Brush::Crest);
        Pen.Stroke(.267,1.4,{{12.78,146.79,0},{12.04,147.17,.77},{10.82,147.26,.98},
            {10.15,146.98,.86},{9.66,146.51,.59},{8.34,146.21,.52},{7.05,146.63,.65},
            {6.18,147.42,.75},{6.01,148.92,0}},Brush::Crest);
        Pen.Stroke(.139,1.16,{{10.18,147.95,0},{9.51,147.82,.51},{9.19,147.39,.63},
            {8.49,147.04,.89},{7.79,147.27,.87},{7.67,147.82,.66},
            {7.91,147.93,.48},{8.03,147.76,0}});
        Pen.Stroke(.41,0,{{11.32,151.41,0},{11.91,150.87,.69},{12.16,149.64,.94},
            {11.74,148.54,.71},{11.06,148.25,0}},Brush::Fold);
        Pen.Stroke(.44,0,{{8.81,151.52,0},{8.42,150.54,.69},{8.34,149.48,.86},
            {8.83,148.64,.61},{9.57,148.41,0}},Brush::Fold);
        Pen.Stroke(.382,0,{{5.62,148.23,0},{5.87,146.92,.88},{6.74,146.12,.88},
            {7.97,145.82,.76},{9.36,146.07,.59},{10.13,146.81,0}},Brush::Fold);
        Pen.Stroke(.272,0,{{9.64,147.48,0},{8.87,146.81,.86},{7.76,146.74,.96},
            {7.06,147.27,.7},{6.98,147.97,.56},{7.59,148.82,0}},Brush::Fold);
        Pen.Stroke(.097,0,{{10.7,147.03,0},{11.39,146.89,.68},{11.87,146.43,.93},
            {12.52,146.32,.81},{13.19,146.63,0}},Brush::Thread);
        Pen.Stroke(.194,1.24,{{16.91,151.82,0},{15.68,151.31,.77},{14.67,150.3,.52},
            {14.09,148.8,.89},{13.28,148.23,.8},{12.17,148.07,0}},Brush::Crest);
        Pen.Stroke(.133,1.19,{{16.91,150.89,0},{15.67,150.42,.84},{15.04,149.24,.47},
            {14.53,148.03,.94},{13.09,147.26,.65},{12.16,146.94,0}});
        Pen.Stroke(.083,1.23,{{17.13,150.53,0},{16.43,149.2,.93},
            {15.31,148.53,.76},{14.68,147.11,.86},{13.34,146.63,0}});

        // Paired crescents cradle the lower pectorals and split at the
        // breastbone into a narrow, open diamond and two falling points.
        Pen.Stroke(.319,1.47,{{13.73,145.97,0},{13.54,143.84,.49},{13.46,140.61,.61},
            {12.38,138.21,.74},{10.78,136.93,.97},{8.65,136.49,.86},
            {6.62,137.02,.61},{4.41,138.19,.87},{2.42,138.57,.79},{1.07,140.42,0}});
        Pen.Stroke(.542,0,{{12.97,141.14,0},{12.53,139.38,.6},{11.74,138.62,.73},
            {11.1,138.58,.71},{10.46,139.21,.89},{10.27,140.29,.62},
            {10.68,141.83,.77},{10.71,143.62,0}},Brush::Fold);
        Pen.Stroke(.384,0,{{12.31,138.59,0},{12.08,140.26,.72},{11.96,142.64,.94},
            {11.23,144.32,.97},{10.09,145.26,.93},{8.74,145.31,.91},{7.23,145.02,.58},
            {6.64,144.31,0}},Brush::Fold);
        Pen.Stroke(.157,1.04,{{13.41,139.96,0},{12.74,138.73,.71},{12.16,138.57,.88},
            {11.61,139.13,.91},{11.46,140.44,.63},{11.56,142.27,.83},
            {11.06,143.61,.73},{10.21,144.42,.39},{9.02,144.82,0}});
        Pen.Stroke(.142,1.36,{{12.35,139.76,0},{12.81,141.41,.63},{12.31,143.68,.82},
            {11.17,145.1,.81},{9.91,145.77,.58},{8.03,146.03,0}});
        Pen.Stroke(.174,0,{{9.98,137.64,0},{8.31,138.16,.54},{7.19,139.16,.89},
            {5.62,139.86,.94},{4.47,140.85,.74},{3.71,141.72,0}},Brush::Thread);
        Pen.Stroke(.533,0,{{5.95,143.15,0},{6.41,142.22,.58},{7.14,141.11,.93},
            {8.24,140.62,.98},{9.18,141.01,.71},{9.45,141.83,0}},Brush::Fold);
        Pen.Stroke(.241,0,{{6.41,144.07,0},{6.83,142.76,.9},{7.61,141.76,.91},
            {8.18,141.43,.56},{8.89,141.73,0}},Brush::Thread);
        Pen.Stroke(.342,0,{{5.72,142.49,0},{5.59,141.74,.72},{6.22,141.11,.91},
            {7.09,140.47,.7},{8.43,140.09,.92},{9.61,140.48,.64},{10.36,141.43,0}},Brush::Fold);
        Pen.Stroke(.264,1.16,{{10.72,143.36,0},{10.22,141.72,.47},{9.23,140.22,.68},
            {8.78,139.41,.84},{9.28,138.32,.7},{10.36,137.64,0}});
        Pen.Stroke(.474,0,{{4.59,142.68,0},{4.21,141.85,.8},{4.55,141.1,.91},
            {5.61,140.41,.97},{6.76,139.83,.69},{7.64,138.91,.73},{8.14,137.89,0}},Brush::Fold);
        Pen.Stroke(.192,1.03,{{2.22,141.53,0},{2.9,141.45,.61},{3.36,141.11,.77},
            {3.94,140.98,.93},{4.87,140.38,.57},{5.83,139.63,0}},Brush::Crest);
        Pen.Stroke(.321,0,{{1.11,142.26,0},{1.76,141.36,.74},{2.79,141.06,.87},
            {3.42,140.53,.96},{3.82,139.71,.77},{4.59,139.25,0}},Brush::Fold);
        Pen.Stroke(.213,0,{{2.52,140.19,0},{3.16,139.69,.54},{4.48,139.47,.86},
            {5.58,138.91,.64},{6.08,138.16,.77},{6.78,137.44,0}},Brush::Thread);
        Pen.Stroke(.126,1.15,{{12.98,138.71,0},{11.69,137.21,.61},{10.05,136.66,.89},
            {8.33,136.55,.84},{6.09,136.93,.7},{4.86,137.59,0}});
        Pen.Stroke(.396,2.19,{{.03,143.3,0},{.31,141.26,.62},{.82,139.67,1.04},
            {1.68,138.58,.91},{2.43,138.08,.74},{1.67,137.53,.89},
            {.84,136.59,1.02},{.42,135.17,.83},{0.,133.11,0}});
        Pen.Stroke(.127,1.72,{{.81,141.69,0},{1.44,140.15,.73},{2.43,139.09,.93},
            {3.82,138.23,.67},{5.04,137.2,.76},{6.26,135.63,.51},{7.13,135.31,0}});
        Pen.Stroke(.088,1.37,{{4.12,138.05,0},{3.65,137.41,.63},{3.36,136.53,.85},
            {2.39,135.39,.79},{1.73,134.31,0}});
    }
}
