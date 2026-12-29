// The continuous part, temples and trailing sections share their guide paths
// with the low-end hairstyle. In this branch only curve vertices and radii
// are written. There are no ribbons, opacity masks or triangle sections.
template<class Guide,class Direction>
void Grow(Guide At,Direction Outside,int Seed,int Columns,int Rows,double Scale,int Fibres,double Lift,StrandFinish Finish) const
{
    FRandomStream Stream(Seed*31+40427);
    auto& Points=FibresOut->StrandsPoints;
    auto& Curves=FibresOut->StrandsCurves;
    const bool Thread=Columns==1;
    const bool Long=TrainSide!=0;
    const bool Undercoat=Columns>=32 && !Long && !FrameSide;
    // A broad guide spans almost the full shoulder width. The lane offset
    // of a single wisp, in parameter space, is several centimetres here.
    const bool Curtain=PearlFibres&&Long&&Columns>=32;
    const double Depth=Thread?.042:FMath::Clamp(.14+Lift*.79,.19,1.31);
    const int Count=Thread?(Rows<15?1:Finish==StrandFinish::Normal?2:4):
        FMath::RoundToInt(Columns*(Long?13.:FrameSide?12.4:17.2)+Fibres*3.+Scale*32.);
    const int Steps=FMath::Clamp(Rows+(Thread?0:3),6,46);
    const double Phase=Stream.FRandRange(-3.14f,3.14f);
    for(int Hair=0;Hair<Count;Hair++)
    {
        const double U=Thread?.5:(Hair+Stream.FRand())/Count;
        const double Family=FMath::FloorToDouble(11.*U)*2.39996+Phase;
        const double RandomPhase=Stream.FRandRange(-3.14f,3.14f);
        const double Part=Stream.FRandRange(-1.f,1.f);
        const bool Fly=Stream.FRand()<.018f;
        const double Flight=Fly?Stream.FRandRange(1.38f,2.4f):1.;
        const double Height=Depth*Stream.FRandRange(-.61f,.54f)*Flight;
        const double End=Undercoat?Stream.FRandRange(.935f,1.f):Long?Stream.FRandRange(.82f,1.f):
            Thread?Stream.FRandRange(.91f,1.f):Stream.FRandRange(.805f,1.f);
        const double Spread=Thread?.031:Curtain?.23:Long?.72:.189;
        const double Radius=(Thread?.00315:Long?.0053:.00465)*
            Stream.FRandRange(.76f,1.21f)*(Fly?.71:1.);
        const int Start=Points.PointsPosition.Num();
        for(int I=0;I<=Steps;I++)
        {
            const double T=double(I)/Steps,Time=T*End;
            const double Bend=FMath::Sin(T*3.14159265358979);
            const double Drift=(Undercoat||Curtain)?.003*FMath::Sin(6.6*T+RandomPhase):
                .036*FMath::Sin(4.5*T+Family)+.009*FMath::Sin(7.7*T+RandomPhase);
            const double K=Thread?.5:FMath::Clamp(U+Drift*Bend,.0001,.9999);
            const V Normal=Outside(K,Time).GetSafeNormal();
            const V A=At(K,Time);
            const V Dir=(At(K,FMath::Min(1.,Time+.007))-At(K,FMath::Max(0.,Time-.007))).GetSafeNormal();
            const V Side=V::CrossProduct(Normal,Dir).GetSafeNormal();
            const double Flow=FMath::Sin(7.41*T+Family)*.33+FMath::Sin(5.28*T+RandomPhase)*.13;
            const double Swing=Part*(.33+.67*T)+Flow*Bend;
            const double Root=.13+.87*rift::sstep(0.f,.25f,float(T));
            V Strand=A+Side*(Spread*Flight*Swing*Root)+
                Normal*(Height*(.31+.69*Bend)+Depth*Flow*.37*Root);
            if(PearlFibres)
            {
                // Offset neighbouring roots in depth as well as along the
                // hairline. A common start height would make a serrated rim.
                const double DriftRoot=.5+.5*FMath::Sin(19.*RandomPhase);
                const double Rise=rift::sstep(.16f,0.f,float(T));
                Strand-=Normal*(Rise*(.12+.33*DriftRoot));
                Strand+=Dir*(Rise*(.18*Part+.15*FMath::Sin(9.*Family)));
            }
            if(Strand.ContainsNaN()||(I>0&&FVector3f::DistSquared(Points.PointsPosition.Last(),FVector3f(Strand))<1.e-10f))continue;
            const double Taper=PearlFibres?
                (.17+.83*rift::sstep(0.f,Thread?.091f:.073f,float(T)))*
                (1.-.979*rift::sstep(Long?.46f:.42f,.995f,float(T)))*
                (Thread?.69:Long?.87:.816):
                1.-.86*rift::sstep(.47f,1.f,float(T));
            Points.PointsPosition.Add(FVector3f(Strand));
            Points.PointsRadius.Add(float(Radius*Taper));
        }
        const int Num=Points.PointsPosition.Num()-Start;
        if(Num<3)
        {
            Points.PointsPosition.SetNum(Start,EAllowShrinking::No);
            Points.PointsRadius.SetNum(Start,EAllowShrinking::No);
            continue;
        }
        Curves.CurvesCount.Add(uint16(Num));
        Curves.CurvesRootUV.Add(FVector2f(FMath::Frac(float(Seed)*.61803f),float(U)));
    }
}
