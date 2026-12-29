// Gold embroidery on the two articulated panels. The skirt UVs repeat
// several times down each fold, but these contours run from belt to hem.
namespace InkBrocade
{
#include "RiftInkHemGrid.inl"
struct Embroidery
{
    Sheet Mesh;
    TArray<float> Weights;
    TArray<V> Posed,Directions;
    int32 Bone[6]={};
    FTransform Inverse[6];
    int32 Index=0;
    V Cloth(P Q) const
    {
        const double U=FMath::Clamp(Index?1.-Q.X:Q.X,0.,1.)*31.;
        const double T=FMath::Clamp(Q.Y,0.,1.)*34.;
        const int I=FMath::Min(int(U),30),J=FMath::Min(int(T),33);
        const auto Point=[&](int Row,int Col){
            const auto& K=HemGrid[Index][Row][Col];
            return V(K[0],K[1],K[2])*.01;
        };
        return FMath::Lerp(FMath::Lerp(Point(J,I),Point(J,I+1),U-I),
                           FMath::Lerp(Point(J+1,I),Point(J+1,I+1),U-I),T-J);
    }
    template<class Path>
    void Couch(Path Line,double Width,int Steps,float Light=.44f,bool Edge=false)
    {
        const C Foil(.978f,.634f,.223f),Thread(.369f,.146f,.033f);
        for(int I=0;I<=Steps;I++)
        {
            const double T=double(I)/Steps;
            const P Q=Line(T);
            const V D=(Cloth(Line(FMath::Min(1.,T+.004)))-Cloth(Line(FMath::Max(0.,T-.004)))).GetSafeNormal();
            const V DU=Cloth(Q+P(.006,0))-Cloth(Q-P(.006,0));
            const V DV=Cloth(Q+P(0,.003))-Cloth(Q-P(0,.003));
            const V N=V::CrossProduct(DU,DV).GetSafeNormal()*(Index?-1.:1.);
            const V Across=V::CrossProduct(N,D);
            // The thread turns between the couching stitches. Give the
            // crest a slight bias and let its two shoulders catch light
            // in turn. All of this is baked before the skirt is posed.
            const double Phase=Q.Y*23.4+Q.X*9.7+I*1.86;
            const double Bias=FMath::Sin(Phase),Pick=FMath::Cos(Phase);
            const double Taper=Edge?1.:.019+FMath::Pow(FMath::Max(.0,FMath::Sin(T*UE_DOUBLE_PI)),.67);
            const double W=Width*(.946+.046*Pick)*Taper;
            const float TwistLight=float(.83+.12*Pick+.05*FMath::Sin(Q.Y*31.+Q.X*6.));
            const V Mid=Cloth(Q)+N*(Edge?.455:.407);
            for(int H=-1;H<=1;++H)
            {
                const V Cap=Mid+Across*(W*(H==0?.113*Bias:H))+N*(H==0?(.363+.065*Pick)*W:0.);
                const V Normal=(N+Across*(H*.81+.147*Bias)).GetSafeNormal();
                const float Face=float(H==0?.79+.21*Pick:.435+.122*Bias*H);
                const int K=Mesh.Add(Cap,Normal,H==0?Foil:Thread,
                    P(.676,H==0?.232:.351),P(Light*Face,TwistLight));
                Weights.Add(float(FMath::Clamp(6.*Q.Y,0.,5.)));
                if(I&&H>-1)Mesh.Join(K,3);
            }
        }
    }
    void Embroider()
    {
        auto Stroke=[&](P A,P B,P D,P E,double W,int Steps=21,float L=.43f){
            Couch([&](double T){
                const double U=1.-T;
                return A*(U*U*U)+B*(3.*U*U*T)+D*(3.*T*T*U)+E*(T*T*T);
            },W,Steps,L);
        };
        // Twin cords and a hem under the lotus. The sleeve of the fold is
        // narrow at the waist, and broadens at the knees as the train opens.
        for(double X:{.069,.104,.783,.818})
        {
            const bool Outer=X==.069||X==.818;
            Couch([&](double T){
                const double Pick=FMath::Sin(UE_DOUBLE_TWO_PI*14.*T);
                const double Return=Outer?0.:(X<.5?.0048:-.0048)*Pick;
                return P(X+Return,.174+.764*T);
            },Outer?.212:.104,56,Outer?.41f:.33f,true);
        }
        Couch([](double T){return P(.064+.766*T,.922-.019*FMath::Sin(T*UE_DOUBLE_PI));},.19,40,.44f,true);
        // A second couching line and hooked tips turn the hem inward
        // underneath the mask. Keep the woven border below it visible.
        Couch([](double T){return P(.105+.677*T,.906-.019*FMath::Sin(T*UE_DOUBLE_PI));},.11,32,.31f,true);
        for(int H:{-1,1})
        {
            auto At=[&](double X,double Y){return P(.445+H*X,Y);};
            // A central pointed leaf and two counter-curving plumes taper
            // into the brow, avoiding an X when the front panel twists.
            Stroke(At(.215,.218),At(.41,.437),At(.135,.571),At(.06,.746),.313,42,.53f);
            Stroke(At(.149,.309),At(.309,.454),At(.087,.533),At(.062,.666),.22,32,.43f);
            Stroke(At(.254,.37),At(.234,.463),At(.086,.497),At(.126,.583),.128,24);
            Stroke(At(.334,.362),At(.289,.504),At(.349,.556),At(.169,.685),.17,27);
            Stroke(At(.303,.452),At(.362,.502),At(.238,.566),At(.219,.607),.141,21,.27f);
            Stroke(At(.006,.436),At(.064,.491),At(.046,.558),At(.013,.619),.169,21,.31f);
            Stroke(At(0.,.577),At(.067,.629),At(.071,.66),At(.008,.696),.22,20,.43f);
            // Chased animal mask and flame crest low on the black panel.
            Stroke(At(.04,.754),At(.18,.741),At(.18,.682),At(.309,.619),.42,30,.63f);
            Stroke(At(.079,.744),At(.241,.712),At(.259,.697),At(.273,.665),.19);
            Stroke(At(.011,.783),At(.087,.737),At(.192,.791),At(.246,.721),.413,25,.72f);
            Stroke(At(.031,.785),At(.101,.84),At(.191,.754),At(.205,.772),.26);
            Stroke(At(.241,.74),At(.329,.805),At(.168,.812),At(.077,.865),.305);
            Stroke(At(.245,.78),At(.346,.872),At(.117,.828),At(.326,.887),.278);
            Stroke(At(.021,.791),At(.028,.855),At(.183,.823),At(.018,.878),.26);
            Stroke(At(.01,.827),At(.104,.798),At(.032,.88),At(.212,.872),.18);
            Stroke(At(0,.699),At(.112,.736),At(.105,.747),At(0,.761),.246);
            // Raised ears, a worked brow and whiskers below the curled
            // cheek. Each end returns to the hem rather than crossing it.
            Stroke(At(.327,.568),At(.34,.683),At(.12,.677),At(.169,.74),.23,22,.39f);
            Stroke(At(.305,.649),At(.365,.734),At(.188,.713),At(.26,.766),.196,22,.36f);
            Stroke(At(.018,.755),At(.085,.711),At(.154,.763),At(.225,.732),.216,19,.49f);
            Stroke(At(.044,.789),At(.097,.754),At(.168,.789),At(.159,.797),.183,16,.47f);
            Stroke(At(.117,.798),At(.164,.811),At(.221,.806),At(.258,.791),.144,14,.32f);
            Stroke(At(.284,.741),At(.399,.819),At(.236,.863),At(.326,.893),.23,26,.42f);
            Stroke(At(.004,.868),At(.084,.83),At(.111,.906),At(.253,.88),.279,21,.34f);
            Stroke(At(.011,.827),At(.026,.811),At(.063,.846),At(.134,.821),.249,15,.47f);
            Stroke(At(.013,.806),At(.025,.784),At(.038,.786),At(.076,.806),.17,12,.54f);
            for(int J=0;J<2;++J)
                Couch([&](double T){
                    const double A=8.24*T-.9, R=1.-.91*T;
                    return At(.15+.034*J+.076*R*FMath::Cos(A),
                              .744+.107*J+.029*R*FMath::Sin(A));
                },.189,24,.52f);
        }
        Posed.SetNumUninitialized(Weights.Num());
        Directions.SetNumUninitialized(Weights.Num());
    }
    void Follow(USkeletalMeshComponent& Suit,UProceduralMeshComponent& Patch)
    {
        const auto& Pose=Suit.GetComponentSpaceTransforms();
        FTransform Joint[6];
        for(int K=0;K<6;++K)
        {
            if(!Pose.IsValidIndex(Bone[K]))return;
            Joint[K]=Inverse[K]*Pose[Bone[K]];
        }
        for(int I=0;I<Weights.Num();++I)
        {
            const int J=FMath::Min(4,int(Weights[I]));
            const double T=Weights[I]-J;
            const V Pt=Mesh.Positions[I],N=Mesh.Normals[I];
            Posed[I]=FMath::Lerp(Joint[J].TransformPosition(Pt),Joint[J+1].TransformPosition(Pt),T);
            Directions[I]=FMath::Lerp(Joint[J].TransformVectorNoScale(N),Joint[J+1].TransformVectorNoScale(N),T).GetSafeNormal();
        }
        Patch.UpdateMeshSection_LinearColor(0,Posed,Directions,{},{},{},{},{},{},false);
    }
};
}
