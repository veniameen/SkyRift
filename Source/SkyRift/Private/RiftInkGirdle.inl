// Dark robe of the unawakened fighter, centimetres in the body bind frame.
// The hip folds continue the cut of the rigged lower panels under the sash.
static void InkGirdle(Sheet& Silk,Sheet& Lights)
{
    const C Mulberry(.115f,.004f,.021f),Carmine(.46f,.012f,.024f);
    const C Fold(.023f,.015f,.033f),Ink(.073f,.052f,.079f);
    const C Aged(.202f,.071f,.021f),Honey(.909f,.464f,.097f),Gleam(1.f,.72f,.28f);
    const C Bronze(.296f,.121f,.033f),Spark(1.f,.665f,.194f);
    const V Forward=V::RightVector;
    // Warp and weft belong to the garment in its bind frame. Break the
    // dyed ground up very slightly without painting the pleats into it.
    // These are sampled only when the shared mesh is made.
    const auto Twill=[](double Warp,double Weft){
        const double Slub=FMath::Sin(4.73*Warp+.51*FMath::Sin(1.37*Weft));
        const double Pick=FMath::Cos(3.19*Weft+.61*Warp);
        const double Grain=FMath::Sin(11.13*Warp+6.97*Weft)*FMath::Cos(7.31*Weft-1.92*Warp);
        return .39*Slub+.27*Pick+.34*Grain;
    };
    const auto Hem=[](double A,double T,double Depth)
    {
        const double X=FMath::Sin(A),Y=FMath::Cos(A);
        const double Drop=4.05*FMath::Pow(FMath::Max(0.,Y),7.)+.91*FMath::Sin(3.*A+1.55*T);
        const double FoldDepth=.54*FMath::Sin(14.*T+2.7*A)+.26*FMath::Sin(41.*T-3.1*A)
                        +(.42+.35*FMath::Sin(24.*A+T*1.6))*(1.-T);
        const double Offset=Depth+FoldDepth;
        return V((23.42-6.49*T+Offset)*X,(18.74-3.25*T+Offset)*Y-1.23,102.+20.74*T-Drop);
    };
    constexpr int N=168,M=39;
    for(int I=0;I<=N;I++)
    {
        const double A=UE_DOUBLE_TWO_PI*I/N;
        for(int J=0;J<=M;++J)
        {
            const double T=double(J)/M;
            const V P0=Hem(A,T,0.);
            const V Radial=V::CrossProduct(Hem(A,T+.01,0.)-Hem(A,T-.01,0.),
                                           Hem(A+.005,T,0.)-Hem(A-.005,T,0.)).GetSafeNormal();
            const double Yarn=Twill(17.8*FMath::Sin(A),22.*T+11.1*FMath::Cos(A));
            const float Nap=float(.44+.12*FMath::Cos(4.*A-T*5.)+.13*Yarn);
            const C Dye=J<35?Fold*(1.f-Nap)+Ink*Nap:Mulberry*(1.f-Nap)+Carmine*Nap;
            const int K=Silk.Add(P0,Radial,Dye,P(.008,.638+.061*Yarn),P(.092,.97+.09*Yarn));
            if(I&&J)Silk.Join(K,M+1);
        }
    }
    for(int Sign:{-1,1})
    {
        // Paired fine thread runs follow the varying bias of each fold.
        for(int I=0;I<13;++I)
        {
            const bool Rim=I==0||I==12;
            auto Cord=[&](double T)
            {
                const double A=Sign*(.041+T*2.83);
                const double H=.016+I*.079+.033*FMath::Sin(5.1*A+.39*I)+.032*FMath::Sin(A*8.-.44*I);
                return Hem(A,H,.44);
            };
            Silk.Blade(Cord,Rim?.26:.074,Rim?.22:.084,Rim?Gleam:Honey,Aged,Rim?.21:.08,
                       V(Sign*.67,1.,.04).GetSafeNormal(),79);
        }
        // Ridged, overlapping tongues frame the central carved clasp.
        for(int Row=0;Row<5;++Row)
        {
            const double Z=110.3+Row*1.93;
            auto Face=[&](double T)
            {
                return Curve(V(Sign*1.4,17.8,Z-4.5),V(Sign*7.7,18.3,Z+4.8),
                    V(Sign*4.,16.8,Z-3.4),V(Sign*(11.7-.64*Row),12.8,Z+3.1),T);
            };
            InkCarving::Chase(Silk,Face,Forward,1.34,.83,Aged,Honey,27,.88,.34);
            InkCarving::Wire(Silk,[&](double T){return Face(T)+V(Sign*.06,.69,-.36);},
                             Forward,.26,Gleam,24,.47);
        }
        for(int I=0;I<3;++I)
        {
            auto Whorl=[&](double T)
            {
                const double A=9.6*T+.3*I,R=(3.61-.20*I)*(1.-.84*T);
                return V(Sign*(4.67+R*FMath::Cos(A)),17.84+.55*T+I*.23,112.76+R*FMath::Sin(A)+I*.4);
            };
            Silk.Blade(Whorl,.38,.32,I?Honey:Gleam,Aged,.076,Forward,49);
        }
        // A brow, a curled ear and a tapered cheek hammered out over the
        // dark centre. Recess the small stone inside the bridge of the mask.
        auto Motif=[&](V A,V B,V D,V E,double W,double H)
        {
            auto At=[&](double T)
            {
                const V Q=Curve(A,B,D,E,T);
                return V(Sign*Q.X,19.62+Q.Y-.059*Q.X*Q.X,110.36+Q.Z);
            };
            InkCarving::Chase(Silk,At,Forward,W,H,Bronze,Gleam,28,.91,.49);
            auto Fillet=[&](double T){
                return At(T)+Forward*(H*(.07+.94*FMath::Pow(FMath::Max(.0,FMath::Sin(T*UE_DOUBLE_PI)),.73)));
            };
            InkCarving::Wire(Silk,Fillet,Forward,.17,Honey,26,.46);
            if(H>.77)
                Lights.Brush([&](double T){return Fillet(.27+.39*T)+Forward*.052;},
                             .20,Spark,1.32,15);
        };
        Motif({.04,.24,-5.7},{1.36,2.4,-2.8},{1.4,1.88,2.1},{.12,.1,6.85},1.42,1.15);
        Motif({.38,.13,1.97},{1.31,1.39,7.64},{5.11,1.4,4.7},{6.43,.2,9.15},1.34,.83);
        Motif({.22,1.52,1.03},{2.91,2.86,5.83},{4.37,2.13,1.64},{7.8,.12,4.2},1.43,.79);
        Motif({.44,.11,-4.28},{2.83,1.64,-2.7},{5.36,1.89,-4.62},{6.51,-.14,1.37},1.1,.89);
        Motif({1.22,.91,-2.6},{2.32,2.07,-1.23},{3.29,1.51,-2.02},{4.11,1.41,.7},.78,.53);
        Motif({1.18,1.24,.1},{1.88,2.39,1.73},{3.33,1.73,.1},{4.94,1.68,1.66},.52,.46);
        auto Tendril=[&](double T){
            const double Phi=10.4*T+.34;
            const double R=2.36*(1.-.94*T);
            return V(Sign*(4.68+R*FMath::Cos(Phi)),19.96+1.23*T,110.39+R*FMath::Sin(Phi));
        };
        InkCarving::Chase(Silk,Tendril,Forward,.36,.33,Aged,Gleam,35,.74,.39);
        // The narrow pupils sit under the two swept brows. A second pair
        // of chisel cuts runs from each temple to the recessed cheek.
        Armour::Cabochon(Silk,Lights,V(Sign*2.67,21.68,111.69),1.11,.48,.42*Sign,Honey,
                         C(.112f,.011f,.006f),C(.94f,.207f,.027f));
        Motif({3.66,1.17,-2.5},{5.87,1.87,-2.2},{7.18,1.25,-2.04},{8.9,.51,1.63},.71,.56);
        Motif({4.31,1.01,3.8},{6.8,1.65,5.22},{7.8,1.55,3.83},{9.24,.79,7.23},.78,.65);
        // Embroidery converges into the buckle and follows the diagonal
        // grain of a second, scalloped panel lying over the hip.
        auto Flap=[&](double U,double T)
        {
            const double Phi=Sign*(.126+1.6*T+.061*U);
            const double Arc=FMath::Sin(UE_DOUBLE_PI*T);
            const double Dip=.163*Arc*(.36+.64*FMath::Cos(12.8*T+.42*U));
            const double H=.152+U*.643+Arc*(.14*(U-.67)-.048)+.06*T-Dip*(1.-U);
            return Hem(Phi,H,1.24+1.21*Arc+.55*T+.23*FMath::Sin(19.*U+6.6*T));
        };
        for(int I=0;I<=80;++I)for(int J=0;J<=22;++J)
        {
            const double T=I/80.,U=J/22.;
            const V Radial=(V::CrossProduct(Flap(U+.004,T)-Flap(U-.004,T),Flap(U,T+.004)-Flap(U,T-.004))*Sign).GetSafeNormal();
            const double Yarn=Twill(13.*U,33.*T);
            const double Selvage=rift::sstep(.081f,.012f,float(FMath::Min(U,1.-U)));
            const float Satin=float(.52+.166*Yarn+.096*FMath::Sin(6.11*T-3.51*U)-.2*Selvage);
            const int K=Silk.Add(Flap(U,T),Radial,Fold*(1.f-Satin)+Ink*Satin,
                                 P(.012,.623+.078*Yarn),P(.086,.95+.11*Yarn));
            if(I&&J){
                if(Sign>0)Silk.Join(K,23);
                else Silk.Faces.Append({K-24,K,K-23,K-24,K-1,K});
            }
        }
        // Two groups of goldwork meet at the waist. The pointed scallop
        // breaks the parallel courses halfway round each hip.
        for(int I=0;I<9;++I)
        {
            const bool Rim=I==0||I==8;
            auto Piping=[&](double T){
                const double U=I/8.+.083*FMath::Sin(I*UE_DOUBLE_PI/8.)*FMath::Sin(T*10.+I*.47);
                const double A=Sign*(.126+1.6*T+.061*U);
                return Flap(U,T)+V(FMath::Sin(A),FMath::Cos(A),.0)*.19;
            };
            InkCarving::Wire(Silk,Piping,V(Sign*.55,1.,.04).GetSafeNormal(),Rim?.29:.18,
                             Gleam,79,Rim?.37:.25,.34);
            Lights.Brush(Piping,Rim?.24:.144,Spark,Rim?.73:.46,71);
            if(I%3==0)
                Lights.Brush([&](double T){return Piping(.13+.062*I+.22*T)+Forward*.08;},
                             .18,Gleam,1.35,18);
        }
        const C Blue(.037f,.153f,.196f),Lapis(.061f,.415f,.64f);
        for(int I=0;I<3;++I)
        {
            const double X=Sign*(1.55+I*.86),Z=103.86-2.7*I;
            const double Depth=21.63+I*.85;
            Armour::Cabochon(Silk,Lights,V(X,Depth,Z),.87,1.06,.23*Sign,Honey,Blue,Lapis);
            Silk.Blade([&](double T){
                const double A=UE_DOUBLE_TWO_PI*T;
                return V(X+1.24*FMath::Cos(A),Depth+.34*FMath::Sin(A),Z+1.5*FMath::Sin(A));
            },.31,.22,Gleam,Aged,.35,Forward,18);
        }
        // Three cuts pulled from the same waist knot. The long scarf turns
        // downwind, the satin return curls up behind it, and a narrow streamer
        // slips between them. The two hips have different drop and tension.
        for(int Layer=0;Layer<3;++Layer)
        {
            const bool Long=Sign>0;
            const double Phi=Layer*1.67+Sign*.46;
            const double Reach=(Long?97.:76.)*(Layer==0?1.:Layer==1?.843:.68);
            const double Fall=(Long?68.:39.)-(Layer==0?.0:Layer==1?13.:20.);
            auto Billow=[&](double U,double T){
                const double Arc=FMath::Sin(UE_DOUBLE_PI*T),F=U-.5;
                const double Fly=FMath::SmoothStep(.035,.75,T);
                const double Roll=.51*FMath::Sin(6.7*T+Phi)+.32*FMath::Cos(10.73*T+Phi*.4);
                const double Curl=FMath::Sin(7.7*T-1.01*U+Phi+.17*FMath::Sin(13.*T+2.31*U));
                // Gather the pleats under the knot and let the width release
                // along the bias. The satin lining ends inside the outer veil.
                const double Span=2.91+(Layer==0?.97:Layer==1?.65:.31)*
                    (Arc*(21.6+4.1*Roll)+(Long?12.4:19.1)*T);
                const double Bias=F*Span;
                const double Pull=FMath::Sin(4.76*T+Phi);
                const double Pinch=FMath::Exp(-FMath::Square((U-.33-.12*Pull)/(.079+.13*T)));
                const double Rib=(.47+.18*Pull)*FMath::Sin(U*(15.1-7.22*T)+3.42*T+Phi)
                    +.21*FMath::Cos(19.2*U+2.11*T-Phi)-.53*Pinch;
                const double Tip=FMath::SmoothStep(.70,1.,T);
                const double Rise=Long?9.6:5.3;
                // The short satin return lifts behind the belt before
                // curling down into the trailing gauze.
                const double Lift=(Layer==1?28.:Layer==0?12.:17.)*
                    FMath::Exp(-FMath::Square((T-(Long?.39:.44))/.192))*Fly*(1.+.69*F);
                return V(Sign*(10.7+Reach*(.94*T+.06*T*T)+Bias*(.19+.45*Roll)
                            +Arc*(4.41*Curl+2.29*Roll)-Tip*(3.1*F+.62*Rib)),
                        -10.6-(Long?36.:45.)*T-(Layer==1?11.:Layer==2?4.:0.)*Fly
                            +8.72*Arc*Curl+Bias*(.46+.76*Roll)+Rib*(.42+1.57*Fly),
                        110.2-Fall*Fly+Rise*Tip+Lift+5.9*T*Curl+2.5*Arc*Roll
                            +Bias*(1.+.17*Curl)+Rib*(.41+.68*Fly)+Tip*(4.6*F+1.47*Curl));
            };
            auto ThreadNormal=[&](double U,double T){
                const V Du=Billow(U+.002,T)-Billow(U-.002,T);
                const V Dt=Billow(U,T+.002)-Billow(U,T-.002);
                return (V::CrossProduct(Du,Dt)*Sign).GetSafeNormal();
            };
            // A woven return behind the translucent shell provides an
            // occluding layer. The rolled edge has an actual cross section.
            const C Amber(1.f,.578f,.219f),Pearl(1.f,.824f,.591f);
            const C Shade(.062f,.034f,.046f),Shell(.335f,.149f,.107f);
            constexpr int Rows=64,Cols=30;
            const Sheet& Fabric=Layer==1?Silk:Lights;
            const int Origin=Fabric.Positions.Num();
            for(int J=0;J<=Rows;++J)for(int I=0;I<=Cols;++I)
            {
                const double U=double(I)/Cols,T=double(J)/Rows;
                const V Dir=ThreadNormal(U,T);
                const double Yarn=Twill(U*(11.7+Layer*.91)+Phi,47.41*T+.79*U);
                const double Rad=FMath::Clamp(.47+.39*Dir.Z+.16*Dir.X,.0,1.);
                const double Tip=FMath::SmoothStep(.83,.995,T);
                const double Border=rift::sstep(.095f,.006f,float(FMath::Min(U,1.-U)));
                const double Facing=FMath::Min(1.,Border+.68*Tip);
                const double Loom=FMath::Clamp(.18+.41*Rad+.17*Yarn+.14*Facing,.0,1.);
                const V Q=Billow(U,T);
                if(Layer==1)
                {
                    const C Hue=Shade*float(1.-Loom)+Shell*float(Loom);
                    const int K=Silk.Add(Q,Dir,Hue,P(.013,.635+.083*Yarn-.054*Facing),
                                         P(.079+.069*Loom+.052*Tip,.92+.08*Rad+.115*Yarn));
                    if(I&&J)
                    {
                        if(Sign>0)Silk.Join(K,Cols+1);
                        else Silk.Faces.Append({K-Cols-2,K,K-Cols-1,K-Cols-2,K-1,K});
                    }
                }
                else
                {
                    // Keep the fill sheer. Only the turned selvedge and
                    // the folded end carry the double thickness of muslin.
                    const double Rim=I==0||I==Cols||J==Rows?.087:0.;
                    const double Density=(.056+.128*Loom+.019*Tip+.076*Facing+Rim)*
                                         (Layer==0?1.:.63)*(.6+.4*FMath::SmoothStep(0.,.21,T));
                    const C Hue=C(.32f,.187f,.21f)*float(1.-Loom)+C(.93f,.552f,.361f)*float(Loom);
                    const int K=Lights.Add(Q,Dir,Hue,P(0.,0.),P(0.,Density));
                    if(I&&J)Lights.Join(K,Cols+1);
                }
            }
            // Project the stitch onto the actual two triangles of each
            // woven cell. The translucent turns and their lining have
            // separate grids. Read by index even if a later append grows
            // the sheet, and never extrude a separate decoration.
            auto OnWeave=[&](P UV,const TArray<V>& Values){
                const double X=FMath::Clamp(UV.X,0.,1.)*Cols;
                const double Y=FMath::Clamp(UV.Y,0.,1.)*Rows;
                const int I=FMath::Min(int(X),Cols-1),J=FMath::Min(int(Y),Rows-1);
                const int K=Origin+I+J*(Cols+1);
                const double S=X-I,R=Y-J;
                const V A=Values[K],D=Values[K+Cols+2];
                return S>R?A*(1.-S)+Values[K+1]*(S-R)+D*R:
                    A*(1.-R)+Values[K+Cols+1]*(R-S)+D*S;
            };
            auto Running=[&](auto Chart,double Width,C Thread,double Energy,int Steps,bool Ended=true){
                for(int I=0;I<=Steps;++I)
                {
                    const double T=double(I)/Steps;
                    const P UV=Chart(T);
                    const V Mid=OnWeave(UV,Fabric.Positions);
                    const V Axis=OnWeave(UV,Fabric.Normals).GetSafeNormal();
                    const V Tangent=OnWeave(Chart(FMath::Min(1.,T+.006)),Fabric.Positions)
                                   -OnWeave(Chart(FMath::Max(0.,T-.006)),Fabric.Positions);
                    const V Across=V::CrossProduct(Axis,Tangent).GetSafeNormal();
                    const double Fade=Ended?FMath::Pow(FMath::Max(.0001,FMath::Sin(UE_DOUBLE_PI*T)),.66):1.;
                    const double Glint=.71+.29*FMath::Cos(1.76*I+UV.X*29.+Phi);
                    for(int H=-1;H<=1;++H)
                    {
                        const V Needle=Mid+Axis*(.065+(H==0?.019:.0))+Across*(Width*Fade*H);
                        const int K=Lights.Add(Needle,Axis,Thread,P(H,0),P(0,Energy*Glint*(.16+.84*Fade)));
                        if(I&&H>-1)Lights.Join(K,3);
                    }
                }
            };
            const C CopperSilk(.71f,.313f,.191f);
            for(int Edge:{-1,1})
            {
                auto Seam=[&](double T){return Billow(.5+.496*Edge,T);};
                InkCarving::Wire(Silk,Seam,Forward,Layer==2?.099:.154,
                                 Layer==1?Honey:Pearl,60,.23,.09);
                Running([&](double T){return P(.5+.493*Edge,T);},.163,Amber,.69,Rows,false);
                if(Layer==2)continue;
                // The second row is a quieter line of bias stitches just
                // inside the folded return. It continues around the corner.
                Running([&](double T){return P(.5+Edge*(.462+.005*FMath::Cos(10.*T)),T);},
                        .121,CopperSilk,.49,Rows/2,false);
                for(int Row=0;Row<2;++Row)
                {
                    const double Start=.083+.429*Row+.021*(Edge+Sign);
                    const double Length=.398+.018*Edge;
                    auto Quill=[&](double T,double Offset){
                        const double Arch=FMath::Sin(UE_DOUBLE_PI*T);
                        const double U=.5+Edge*(.448-Arch*(.122+.036*Row+.032*FMath::Sin(T*6.3+Phi))+Offset);
                        return P(U,Start+Length*T);
                    };
                    Running([&](double T){return Quill(T,0.);},.213,Pearl,1.29,24);
                    // The pinnae sweep toward the cord and hook back into
                    // the spine with different lengths and end pressures.
                    for(int Leaf=0;Leaf<5;++Leaf)
                    {
                        const double A=.045+.118*Leaf;
                        const double Size=.241+.048*FMath::Cos(Leaf*1.63);
                        for(int Pair:{-1,1})
                            Running([&](double T){
                                const double Arch=FMath::Sin(T*UE_DOUBLE_PI);
                                return Quill(A+T*Size,Arch*(Pair>0?.063:-.135)*(.57+.41*T));
                            },Pair>0?.158:.182,Pair>0?Amber:Pearl,Pair>0?1.31:.91,7);
                    }
                }
                // Vary the fold angle along the trailing corner. The last
                // curved stitches meet the selvedge before the fabric ends.
                for(int Hook=0;Hook<3;++Hook)
                {
                    Running([&](double T){
                        const double Arc=FMath::Sin(UE_DOUBLE_PI*T);
                        return P(.5+Edge*(.451-T*(.26+.066*Hook)+.047*Arc),
                                 .841+.035*Hook+.078*T-.027*Arc);
                    },.146,Hook==0?Pearl:Amber,.96-.11*Hook,9);
                }
            }
            Running([](double T){return P(T,.997);},.172,Pearl,.73,Cols,false);
            Running([](double T){return P(T,.977);},.094,Amber,.53,Cols,false);
        }
        // Slender golden piping on the long split skirt, with a folded return.
        for(int Panel=0;Panel<3;++Panel)
        {
            auto Drop=[&](double U,double T){
                const double Q=U-.5, Angle=Sign*(.201+.64*Panel+Q*(.69-.12*T)+.32*T+.065*FMath::Sin(T*5.+Panel));
                const double R=.97*FMath::Sin(14.*U+6.*T+Panel)+1.08*FMath::Sin(9.*U-3.*T);
                const double B=FMath::Sin(UE_DOUBLE_PI*T);
                // Let the leading thigh carry the inside flaps forward. Blend
                // the ease away at the outer hip, leaving the belt fixed.
                const double Ease=Sign>0 ? 1.-FMath::SmoothStep(.85,1.85,Panel+U) : 0.;
                const double Flare=Ease*(25.*T*T+4.8*B);
                const double Lift=Ease*(13.6+3.65*FMath::Sin(3.21*U));
                return V(FMath::Sin(Angle)*(24.8+10.4*T+R),
                         FMath::Cos(Angle)*(18.91+8.9*B+R)-8.*T*T-1.3+Flare,
                         109.-(51.-Panel*5.7+1.6*Sign)*T+T*T*(11.*Q+3.3*FMath::Sin(4.*U)+Lift));
            };
            for(int I=0;I<=25;++I)for(int J=0;J<=29;++J)
            {
                const double U=I/25.,T=J/29.;
                const V N0=(V::CrossProduct(Drop(U+.01,T)-Drop(U-.01,T),
                      Drop(U,T+.01)-Drop(U,T-.01))*Sign).GetSafeNormal();
                const bool Border=I==0||I==25||J==29;
                const double Yarn=Twill(12.81*U+Panel*.41,26.2*T);
                const double Stem=.42+Panel*.61+T*3.94;
                const double Leaf=FMath::Sin(17.1*U+3.14*FMath::Cos(Stem))*FMath::Sin(11.23*T+U);
                const float Nap=float(.49+.153*Yarn+.092*Leaf);
                const C Brocade=Fold*(1.f-Nap)+Ink*Nap+Mulberry*float(.072+.039*Leaf);
                int K=Silk.Add(Drop(U,T),N0,Border?Aged:Brocade,
                               P(Border?.62:.011,Border?.27:.607+.076*Yarn),
                               P(Border?.1:.128+.021*Leaf,.97+.115*Yarn));
                if(I&&J){
                    if(Sign==-1)Silk.Join(K,30);
                    else Silk.Faces.Append({K-31,K,K-30,K-31,K-1,K});
                }
            }
            // Stems split near the hem. A pair of unfurling cloud hooks
            // sits inside the selvedges of each separate hanging panel.
            auto Stitch=[&](double U,double T){
                const V Q=Drop(U,T);
                return Q+V(Q.X,Q.Y,0.).GetSafeNormal()*.177;
            };
            const V Outward=V(Sign*FMath::Sin(.33+.61*Panel),FMath::Cos(.33+.61*Panel),.0);
            auto LowerEdge=[&](double T){return Stitch(T,.993);};
            InkCarving::Wire(Silk,LowerEdge,Outward,.21,Honey,35,.44,.17);
            Lights.Brush(LowerEdge,.104,Gleam,.44,35,Outward);
            for(int Line:{-1,1})
            {
                auto Seam=[&](double T){return Stitch(.5+.445*Line,T);};
                InkCarving::Wire(Silk,Seam,Outward,.18,Honey,39,.32,.13);
                Lights.Brush(Seam,.15,Gleam,.38,34,Outward);
                auto Scroll=[&](double T){
                    const double Coil=T*8.15-.72;
                    const double Radius=(1.-.92*T);
                    return Stitch(.5+Line*(.198+.174*Radius*FMath::Cos(Coil)),
                                  .81+.041*Line+.123*Radius*FMath::Sin(Coil));
                };
                Silk.Blade(Scroll,.29,.12,Honey,Aged,.23,Outward,29);
                Lights.Brush(Scroll,.16,Spark,.52,29,Outward);
                auto PlumeEdge=[&](double T,double Inset){
                    const double S=.5+.5*FMath::Cos(T*6.28+.41*Panel+.34*Line);
                    return Stitch(.5+Line*(.089+.242*S+.034*T+Inset),.127+.627*T);
                };
                InkCarving::Wire(Silk,[&](double T){return PlumeEdge(T,0.);},
                                 Outward,.21,Gleam,36,.28);
                // Split leaves sweep into the coiled lower tip. Closely
                // spaced couching picks up the light on the outside of a bend.
                for(int Leaf=0;Leaf<3;++Leaf)
                {
                    const double From=.084+.187*Leaf;
                    auto Branch=[&](double T){
                        const double Bulge=FMath::Sin(UE_DOUBLE_PI*T);
                        return PlumeEdge(From+.334*T,Bulge*(.091+.091*T));
                    };
                    Silk.Blade(Branch,.247,.118,Honey,Bronze,.137,Outward,19);
                    Lights.Brush(Branch,.127,Gleam,.49,18,Outward);
                }
                auto Turn=[&](double T){
                    return Stitch(.5+Line*(.383-.067*FMath::Sin(T*UE_DOUBLE_PI)),
                                  .286+.432*T);
                };
                InkCarving::Wire(Silk,Turn,Outward,.124,Honey,26,.214);
                auto Return=[&](double T){
                    const double Arc=FMath::Sin(T*UE_DOUBLE_PI);
                    return Stitch(.5+Line*(.059+.33*T-.05*Arc),.925-.066*T+.063*Arc);
                };
                Silk.Blade(Return,.21,.128,Gleam,Bronze,.229,Outward,24);
            }
        }
    }
    // A silk knot off the clasp carries a loose bundle of dyed thread.
    auto Tie=[&](double T){
        return Curve(V(-3.,20.,107.),V(-8.,24.,104.),V(-6.,26.,100.),V(-8.,28.,97.),T);
    };
    InkCarving::Wire(Silk,Tie,Forward,.36,Honey,28,.62);
    for(int Thread=0;Thread<13;++Thread){
        const double U=(Thread-6.)/6.;
        Silk.Blade([&](double T){
            return Tie(1.)+V(U*(.23+1.12*T)-2.84*FMath::Sin(4.1*T),
                              2.85*T+.32*FMath::Cos(U*14.)*T,-T*(17.+1.6*FMath::Sin(8.*U)));
        },.196,.13,Thread%4==0?Bronze:Carmine,Mulberry,.21,Forward,24);
    }
    Armour::Cabochon(Silk,Lights,Tie(1.),.85,1.23,.1,Honey,Aged,Gleam);
    Armour::Cabochon(Silk,Lights,V(0.,18.75,111.4),2.88,4.71,.01,Gleam,
                       C(.036f,.009f,.012f),C(.266f,.034f,.028f));
}
