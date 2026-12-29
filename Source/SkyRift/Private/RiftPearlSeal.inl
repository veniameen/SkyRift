// The awakened form has a compact central flame and two separate streams
// over the brows. The pen follows the brow and malar surface of this head.
// Height is measured down from the part, width from the sagittal plane.
static void PearlSeal(Sheet& Arc)
{
    const C Honey(1.f,.409f,.009f),Edge(1.f,.675f,.025f),Amber(.982f,.314f,.003f);
    for(int Hand:{-1,1})
    {
        auto Ground=[&](P Q)
        {
            const float Cheek=rift::sstep(194.f,225.f,float(Q.Y));
            const double X=Q.X/26.65*(1.-.037*Cheek);
            const double Width=FMath::Abs(X);
            const double Lift=13.1+4.14*rift::sstep(.95f,2.1f,float(Width));
            const double Drop=(158.-Q.Y+Lift+Cheek*(.12*(Q.Y-224.)))/25.08;
            const float Temple=rift::sstep(3.2f,5.7f,float(Width));
            const float Arch=rift::sstep(91.f,146.f,float(Q.Y))*rift::sstep(194.f,160.f,float(Q.Y));
            double H=Drop,Y=9.79;
            for(int Pass=0;Pass<4;++Pass)
            {
                Y=Relief(false,X,H)+.19+.23*Cheek+.11*Arch-.06*Temple;
                H=Drop-.317*(Y-9.78);
            }
            return V(X*Hand,Y,172.7+H);
        };
        auto Pen=[&](P A,P B,P D,P E,double Width,double Power=1.,double End=.0)
        {
            const int Steps=FMath::Clamp(FMath::CeilToInt(
                ((B-A).Size()+(D-B).Size()+(E-D).Size())*.42),12,48);
            for(int I=0;I<=Steps;I++)
            {
                const double T=double(I)/Steps,U=1.-T;
                const P At=Curve(A,B,D,E,T);
                const P Along=((B-A)*(U*U)+(D-B)*(2.*U*T)+(E-D)*(T*T)).GetSafeNormal();
                const P Cross(-Along.Y,Along.X);
                const double Grain=FMath::Sin(At.Y*.81+Hand*.87*At.X)*FMath::Sin(At.Y*.52-At.X*1.14);
                const double Flow=FMath::Sin(At.Y*.277+At.X*.129);
                const double Fall=FMath::Pow(FMath::Max(.0001,FMath::Sin(UE_DOUBLE_PI*T)),.73);
                const double W=.5*Width*(.023+Fall*(1.15+.084*Grain+.09*Flow)+T*T*End);
                const double Heat=Power*(.062+.613*FMath::Sqrt(Fall))*(.91+.28*Grain+.135*Flow);
                for(int J=-4;J<=4;++J)
                {
                    // A translucent amber edge, a broad leaf, a thin
                    // highlight and a faint outer glow in the same strip.
                    const int K=FMath::Abs(J);
                    const double Gap=K==4?4.7:K==3?1.57:K==2?.89:K==1?.54:0.;
                    const V Here=Ground(At+Cross*(FMath::Sign(double(J))*Gap*W));
                    const C Pigment=K>=3?Amber:K==2||J==0?Edge:Honey;
                    const double Weight=K==4?.023:K==3?.154:K==2?.53:K==1?.578:.696;
                    const int N=Arc.Add(Here,V::RightVector,Pigment,{K==4?1.:0.,0},{0,Weight*Heat});
                    if(I&&J>-4)Arc.Join(N,9);
                }
            }
        };
        // The middle filament is asymmetric. Draw it only once.
        if(Hand==1)
        {
            Pen({-.4,151},{6.,135},{-6.,136},{.3,112},2.4,.95);
            Pen({0,127},{12,106},{-7,112},{7,92},4.4);
            Pen({0,110},{-15,85},{18,82},{-2,56},5.6);
            Pen({2,112},{3,84},{19,91},{-2,56},1.6);
            Pen({1,116},{-2,107},{-13,99},{-3,83},2.7,.89);
        }
        // Small spirals surround the flame, separated by open skin.
        Pen({0,115},{18,109},{13,95},{20,94},3.3);
        Pen({4,121},{12,112},{30,125},{33,103},3.7);
        Pen({27,109},{21,96},{42,97},{39,111},3.2);
        Pen({39,109},{42,122},{20,125},{25,107},3.5);
        Pen({38,113},{35,98},{22,112},{33,115},2.4);
        Pen({29,112},{25,123},{44,118},{47,103},2.3,.81);
        Pen({18,111},{35,92},{42,110},{46,81},4.5);
        Pen({9,109},{14,97},{26,96},{26,82},2.2);
        Pen({6,112},{18,122},{13,103},{22,101},2.1,.82);
        Pen({7,117},{13,97},{29,94},{18,80},1.7,.77);
        Pen({44,117},{46,111},{55,116},{57,86},2.8,.89);
        Pen({28,112},{31,101},{37,103},{34,111},2.2,.87);
        Pen({38,112},{32,120},{32,111},{30,113},1.1,.78);
        Pen({13,60},{24,80},{46,75},{45,100},1.85);
        Pen({16,65},{26,82},{39,82},{35,90},2.2);
        Pen({46,122},{68,106},{50,95},{71,77},5.3);
        Pen({50,120},{72,105},{59,85},{77,66},3.2);
        // A broad flame climbs from each outer eyebrow up to the hairline.
        Pen({39,144},{91,130},{57,76},{101,37},7.4,1.05);
        Pen({42,143},{76,139},{86,108},{95,91},7.5);
        Pen({49,138},{103,134},{119,124},{138,89},4.9);
        Pen({43,143},{83,123},{62,112},{79,85},6.);
        Pen({55,140},{80,133},{121,131},{143,106},2.2);
        Pen({76,128},{101,114},{90,83},{112,71},5.3);
        Pen({79,124},{97,113},{82,104},{95,97},3.6);
        Pen({94,97},{107,86},{107,124},{86,124},3.);
        Pen({97,123},{116,112},{113,82},{131,73},2.6,.89);
        Pen({71,119},{79,89},{113,84},{118,54},2.7,.87);
        Pen({50,117},{67,114},{60,93},{52,89},1.9);
        // Cheek marks descend to the lower malar plane.
        Pen({104,254},{122,249},{123,268},{147,238},2.25,.84);
        Pen({121,259},{142,265},{135,224},{149,204},3.3);
        Pen({99,270},{121,236},{146,290},{149,213},3.5);
        Pen({140,232},{145,233},{153,201},{162,202},2.8);
        Pen({91,291},{118,249},{131,329},{146,263},3.15);
        Pen({93,288},{122,262},{124,321},{144,275},1.28);
        Pen({96,304},{114,332},{124,280},{144,317},3.7);
        Pen({117,310},{131,314},{123,280},{138,264},3.2);
        Pen({130,317},{129,297},{142,297},{144,275},3.5);
        Pen({133,243},{135,224},{145,224},{149,202},2.34);
        Pen({142,198},{136,221},{146,243},{122,248},2.41);
        Pen({102,321},{125,334},{129,295},{138,323},2.9);
        Pen({87,336},{115,325},{129,348},{147,309},2.5);
    }
}
