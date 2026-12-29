// Centimetres from the eyes, +Y forward. The scalp, temples and trailing
// lengths are independent moving groups. UV3 follows the comb on each group.
struct FSilk
{
    Sheet Mesh;
    TArray<P> Chart,Weave,InkDetail,InkFinish;
    TArray<C> Pearl;
    bool Boss;
    bool Blaze=false;
    bool InkOnly=false;
    bool PearlFibres=false;
    int FrameSide=0;
    int TrainSide=0;
    FHairStrandsRawDatas* FibresOut=nullptr;
    explicit FSilk(bool InBoss):Boss(InBoss){}

    void Bake(UProceduralMeshComponent* Item,bool Pale) const
    {
        if(!Boss&&!Pale)
        {
            FSilk Dark(false);
            if(FrameSide)Dark.InkFrame(FrameSide);
            else if(TrainSide)Dark.InkTrain(TrainSide);
            else Dark.InkCrown();
            Dark.Submit(Item,false);
            return;
        }
        Submit(Item,Pale);
    }

    void Submit(UProceduralMeshComponent* Item,bool Pale) const
    {
        const bool Ink=!Boss&&!Pale;
        Item->CreateMeshSection_LinearColor(0,Mesh.Positions,Mesh.Faces,Mesh.Normals,Ink?InkFinish:Mesh.Finish,
                      Ink?InkDetail:Mesh.Detail,Chart,Weave,(!Boss&&Pale)?Pearl:Mesh.Colours,{},false,false);
    }

    static double Dot(V A,V B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}

    // Sample an entire fan across its guides. Broad folds move the silhouette,
    // small changes of normal bend the highlight across the finer grain.
    // The thin raised strips use identical guides so they grow from the sheet.
    enum class StrandFinish : uint8 { Normal, Edge, Part };
    template<class Guide,class Direction>
    void Comb(Guide At,Direction Outside,int Seed,int Columns,int Rows,double Scale,int Fibres,double Lift,double Glint=0.,StrandFinish Finish=StrandFinish::Normal)
    {
        if(FibresOut)
        {
            Grow(At,Outside,Seed,Columns,Rows,Scale,Fibres,Lift,Finish);
            return;
        }
        FRandomStream Random(Seed);
        const C Dye=Boss?(Blaze?C(.31f,.002f,.019f):C(.163f,.002f,.012f)):C(.018f,.007f,.012f);
        auto Vertex=[&](V Pos,V Normal,const V& Tangent,double U,double T,float Shade,int I,int J,int Step,bool Fine,double GrainKey)
        {
            C Pigment=InkOnly?(Fine?C(.039f,.022f,.028f):C(.006f,.003f,.006f)):Dye;
            // The dark roots sit under the top layer. Suppress the direct
            // specular return around the part, then expose individual strands
            // as they turn across the forehead and out into the light.
            const double RootOcclusion=InkOnly?(1.-rift::sstep(.36f,2.65f,float(FMath::Abs(Pos.X))))*
                                        rift::sstep(3.1f,4.35f,float(Pos.Z))*(1.-rift::sstep(6.7f,9.3f,float(Pos.Z))) *
                                        rift::sstep(5.3f,9.4f,float(Pos.Y)):0.;
            // Occlusion under the swept locks at each temple, without
            // suppressing the long highlights on the free lengths.
            const double Veil=InkOnly&&FrameSide?
                rift::sstep(2.4f,5.23f,float(FMath::Abs(Pos.X)))*
                rift::sstep(-.4f,5.7f,float(Pos.Y))*
                (1.-rift::sstep(6.85f,9.25f,float(Pos.Z))):0.;
            if(InkOnly)
            {
                // Fibre tint baked in the comb's local frame. Neighbouring
                // guides catch a continuous narrow return where the strand
                // bends over the part. The actual specular lobe is lit by UE.
                const double Ax=FMath::Abs(Pos.X);
                const double Bend=Dot(Tangent,V(.131,.58,.804))+.044*GrainKey;
                const double Crest=FMath::Exp(-38.*Bend*Bend);
                const double Cover=rift::sstep(1.31f,2.77f,float(Ax))*
                    rift::sstep(3.f,5.1f,float(Pos.Z))*rift::sstep(4.f,9.f,float(Pos.Y));
                const double Sweep=rift::sstep(6.7f,9.43f,float(Ax));
                const double Rim=rift::sstep(.9f,8.f,float(Pos.X));
                const double End=rift::sstep(.0f,.19f,float(T))*(1.-rift::sstep(.71f,1.f,float(T)));
                const double Gleam=(.24+.76*End)*(.7+.3*GrainKey);
                const double Air=rift::sstep(-2.f,-8.f,float(Pos.Z))*Sweep;
                const C Bounce=C(.058f,.044f,.058f)*float(Crest*(.35+.89*Cover))+
                    (C(.017f,.012f,.026f)+C(.103f,.022f,.006f)*float(Rim))*float(Sweep*(.53+.47*Crest)+.64*Air);
                Pigment+=Bounce*float(Gleam*(Fine?(.81+.22*Glint):.075));
                Shade*=float((1.-.89*RootOcclusion)*(Fine?.85+.39*Glint:.82)*
                    (1.-Veil*(Fine?.62-.39*Cover:.79)));
                if(Finish==StrandFinish::Edge)
                {
                    // The ridges nearest the part are individually lit.
                    // The lower strands pick up the reflected copper rim
                    // of the shoulder as they turn away from the face.
                    const double Return=rift::sstep(-4.3f,-8.4f,float(Pos.Z));
                    // Stagger the peak on each fibre. Keep unlit strands between
                    // the lit ones, including at the apex of the front wave.
                    const double Streak=.5+.5*FMath::Sin(Seed*3.2864);
                    const double Flash=FMath::Pow(Streak,5.);
                    const double Shine=(.21+.79*End)*(.012+Flash);
                    const double Arc=Bend+.22*FMath::Sin(Seed*1.371)-.06;
                    const double Glaze=FMath::Exp(-11.*Arc*Arc)*Cover;
                    const C Upper(.36f,.279f,.371f),Lower(.42f,.144f,.082f);
                    Pigment*=float(1.-Cover*(.98-.56*Flash));
                    Pigment+=(Upper*float(Glaze*(1.28-.81*Rim))+Lower*float(Return*(.19+.81*Rim)))*
                        float(Shine*(.61+.28*Glint));
                }
                if(Finish==StrandFinish::Part)
                {
                    // Coherent colour on both edges of an individual filament.
                    // The cool light crosses the apex on the shadow side. Its
                    // secondary, warmer reflection runs down the outer turn.
                    const double Turn=FMath::Abs(Tangent.Z);
                    const double Apex=FMath::Exp(-5.4*Turn*Turn)*(.18+.82*End);
                    const double Warm=FMath::Exp(-41.*FMath::Square(T-.39));
                    const double Fade=rift::sstep(.04f,.23f,float(T))*(1.-rift::sstep(.49f,.87f,float(T)));
                    const C Highlight=FrameSide<0?C(.361f,.251f,.324f):C(.157f,.083f,.073f);
                    Pigment=C(.014f,.007f,.014f)+Highlight*float(Glint*Fade*(.74*Apex+.26*Warm+.082));
                    Shade=.94f;
                }
            }
            const int K=Mesh.Add(Pos,Normal,Pigment*Shade,P(.035,.417),P(Boss?.092:.016,2.));
            if(!Boss)
            {
                // M_Warrior ID 9 takes roughness directly from UV0.y. Keep
                // the dark base diffuse and reserve narrow highlights for
                // the raised fibres. The pattern is fixed to each strand.
                const double Breakup=.068*GrainKey+.047*FMath::Sin(T*11.72+6.78*GrainKey);
                const double Occluded=InkOnly?(1.-rift::sstep(-4.3f,7.2f,float(Pos.Z))):0.;
                const double LowLight=InkOnly?(Fine?.085:.31)+.27*Occluded:0.;
                const double ShadePart=InkOnly&&FrameSide?
                    rift::sstep(3.f,4.92f,float(Pos.Z))*rift::sstep(8.15f,11.31f,float(Pos.Y)):0.;
                const double Mask=FMath::Max(.935*RootOcclusion,LowLight+(.92-LowLight)*Veil);
                const double Velvet=Fine?.54+.091*ShadePart:.838;
                const double Expose=Finish==StrandFinish::Part?.63*Glint:0.;
                InkFinish.Add(P(FMath::Max(Mask,.94*ShadePart)*(1.-Expose),
                               (InkOnly?Velvet:(Fine?.602:.788))+Breakup));
                InkDetail.Add(P(.0,9.));
                // Pearl hair has an ash undercoat and translucent raised fibres.
                // Keep the part recessed, with warmer roots than the long ends.
                const float Root=rift::sstep(.025f,.27f,float(T));
                const float Edge=rift::sstep(5.1f,12.f,float(FMath::Abs(Pos.X)));
                const float LiftTone=(Fine?1.26f:.88f)*(.59f+.41f*Root)*float(1.+.078*GrainKey);
                const C Ash=C(.361f,.338f,.265f)*(1.f-Edge)+C(.302f,.273f,.208f)*Edge;
                // The long underlayer carries a warmer, deeper pigment.
                // Keep continuity where the side locks sweep behind the ear.
                const float Back=rift::sstep(5.3f,-7.2f,float(Pos.Y));
                const C Flax=Fine?C(.598f,.476f,.223f):C(.441f,.349f,.164f);
                Pearl.Add((Ash*(1.f-Back)+Flax*Back)*(LiftTone*Shade));
            }
            Chart.Add(P(Boss?100.:0.,0.));
            Weave.Add(P(U,T));
            if(I && J)
            {
                // Twisted tips can fold one half of a quad back on itself.
                // Keep both triangles consistent with the silk's outer face.
                auto Face=[&](int A,int B,int D)
                {
                    const V N=V::CrossProduct(Mesh.Positions[D]-Mesh.Positions[A],
                                              Mesh.Positions[B]-Mesh.Positions[A]);
                    if(N.IsNearlyZero(1.e-9))return;
                    if(Dot(N,Mesh.Normals[A])>=0.)Mesh.Faces.Append({A,B,D});
                    else Mesh.Faces.Append({A,D,B});
                };
                Face(K-Step-1,K-Step,K);
                Face(K-Step-1,K,K-1);
            }
        };
        // Use a finer comb at the exposed part and the two temple arcs.
        const bool PearlLock=!Boss&&!InkOnly&&(FrameSide||!TrainSide);
        if(PearlLock&&Fibres>0)Fibres=Fibres*4;
        for(int F=-1;F<Fibres;F++)
        {
            const bool Base=F<0,Tuft=!Base && F%(InkOnly?13:PearlLock?23:6)==0;
            const int N=Base?Columns:(Tuft?4:1);
            const double Lane=Random.FRandRange(.001f,.999f);
            const double Part=((InkOnly||PearlLock)&&!Base)?(F+Lane)/Fibres:Lane;
            const double Gap=Lift*Random.FRandRange(.05f,1.f)*(Tuft?.6:1.);
            const double Radius=(InkOnly||PearlLock)?(Tuft?Random.FRandRange(.018f,.049f):Random.FRandRange(.005f,.013f)):
                                             (Tuft?Random.FRandRange(.064f,.25f):Random.FRandRange(.006f,.022f));
            const double Tint=Base?1.:Random.FRandRange(.67f,1.52f);
            const double Phase=Random.FRandRange(0.f,6.28f);
            const double End=Base?1.:Random.FRandRange(.76f,1.f);
            for(int I=0;I<=Rows;I++)
            {
                const double S=double(I)/Rows,T=S*End;
                const double Fade=FMath::Sin(3.14159265*S);
                for(int J=0;J<=N;J++)
                {
                    const double U=double(J)/N,W=2.*U-1.;
                    const double K=Base?U:Part;
                    const double Thread=Seed*2.731+(Base?J*4.867:Phase*11.42);
                    const double Key=Boss?0.:FMath::Sin(Thread+4.57*FMath::Sin(2.81*Thread));
                    const V Tangent=(At(K,FMath::Min(1.,T+.002))-At(K,FMath::Max(0.,T-.002))).GetSafeNormal();
                    const V Across=(At(FMath::Min(1.,K+.003),T)-At(FMath::Max(0.,K-.003),T)).GetSafeNormal();
                    const V Hint=Outside(K,T).GetSafeNormal();
                    V Normal=V::CrossProduct(Across,Tangent).GetSafeNormal();
                    if(Dot(Normal,Hint)<0.)Normal=Normal*(-1.);
                    Normal=(Normal+Hint*.58).GetSafeNormal();
                    const double Grain=K*Scale;
                    const double A=12.3*Grain+.54*FMath::Sin(4.5*T+Grain*7.);
                    const double B=34.41*Grain+1.3*FMath::Sin(1.7*T+Grain*3.);
                    const double Strand=FMath::Cos(Grain*83.7+6.*FMath::Sin(34.*Grain)+T);
                    const double Ridge=(InkOnly||PearlLock)?(.008*Key+.005*Strand):(.064*FMath::Sin(A)+.022*FMath::Sin(B));
                    const double Crest=FMath::Min(1.,S*12.)*FMath::Min(1.,(1.-S)*8.);
                    const double Air=Base?0.:Gap*Fade*(.74+.26*FMath::Cos(7.*S+Phase));
                    const double Offset=Base?0.:Radius*(.015+Fade)*W+Gap*Fade*(InkOnly?.68:.43)*FMath::Sin(5.*S+Phase);
                    const V Pos=At(K,T)+Normal*(Ridge*Crest+Air+(Tuft?.04*Fade*(1.-W*W):0.))+Across*Offset;
                    const double Tilt=Crest*(-.126*FMath::Cos(A)-.078*FMath::Cos(B)+.046*Strand)+(Tuft?.19*W:0.);
                    const double Slant=(InkOnly||PearlLock)?Crest*(.115*Key+.046*Strand+.025*FMath::Sin(Thread+9.*T)):Tilt;
                    V SilkNormal=(Normal+Across*Slant).GetSafeNormal();
                    if(InkOnly)
                    {
                        // Smooth the edges of overlapping sheets without losing
                        // the strand direction. Project the shared volume normal
                        // into the plane perpendicular to the strand tangent.
                        const V Volume=Hint-Tangent*Dot(Hint,Tangent);
                        const double Blend=(Base&&Columns>1)?.84:.21;
                        SilkNormal=(SilkNormal+Volume*Blend).GetSafeNormal();
                    }
                    const double Bands=1.+.129*FMath::Sin(A)+.086*FMath::Sin(B)+.082*Strand;
                    const double Gloss=.61+.37*rift::sstep(.0f,.26f,float(T))+.12*FMath::Cos(13.*T+Grain*1.6);
                    // Break up broad repeating bands. Each thread changes
                    // slowly along the guide and independently of its neighbours.
                    const double Filament=InkOnly?(.89+.33*Key+.19*FMath::Sin(Thread+7.*T)+.093*Strand):
                        PearlLock?(.96+.12*Key+.088*FMath::Sin(Thread+7.*T)+.055*Strand):Bands;
                    Vertex(Pos,SilkNormal,Tangent,Grain+Offset*.19+Seed*.003,T,float(Tint*Filament*Gloss),I,J,N+1,
                           (!Base&&!Tuft)||(InkOnly&&Columns==1),Key);
                }
            }
        }
    }

    // One joined hairline, anchored to the actual forehead. No centre gap.
    void Root()
    {
        for(int Sign:{-1,1})
        {
            auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
            auto Scalp=[&](double K,double T)
            {
                const double X=8.27*K;
                const double Z=(Boss?5.08:4.56)+.82*FMath::Sin(3.6*K)-3.4*K*K*K+.026*FMath::Sin(36.*K);
                const V A=Pt(X,Relief(Boss,X,Z)+.047-1.58*FMath::Max(0.,X-6.),Z);
                const V B=Pt(12.37*K,(Boss?12.26:11.42)-5.49*K*K,15.46-9.85*K*K);
                const V D=Pt(12.81*K,-3.94+5.42*K*K,17.4-12.6*K*K);
                const V E=Pt(10.61*K,-11.27+6.65*K*K,7.36-8.67*K*K);
                if(T<.62)return Curve(A,B,D,E,T/.62);
                return Curve(E,E+(E-D)*.61,Pt(10.27*K,-14.5+5.*K*K,-5.),
                             Pt(9.8*K,-14.76+4.*K*K,-10.07+3.4*K*K),(T-.62)/.38);
            };
            auto Axis=[&](double K,double T){return Pt(1.5*K,FMath::Cos(4.53*T),FMath::Sin(4.53*T));};
            Comb(Scalp,Axis,115+Sign,144,36,2.45,69,Boss?.24:.42);
        }
    }

    #include "RiftInkFibres.inl"
    #include "RiftInkLocks.inl"
    #include "RiftPearlLocks.inl"
    #include "RiftGuardLocks.inl"

    void Frame(int Sign)
    {
        if(!Boss)FrameSide=Sign;
        const double D=Sign<0?1.:0.;
        auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
        if(Boss)
        {
            // The guardian's hair is pulled over the ear below the circlet.
            auto Temple=[&](double K,double T)
            {
                const V A=Pt(7.84-3.74*K,6.95+3.46*K,1.26+5.01*K);
                const V B=Pt(11.7-.81*K,5.1+4.4*K,4.87+9.27*K);
                const V Q=Pt(11.25+2.42*K,-6.27,3.8+6.76*K);
                const V E=Blaze?Pt(8.7+.8*K,-9.6-K,-7.2+3.2*K):
                                  Pt(10.8+5.04*K,-12.1-4.*K,-14.5+5.*K);
                return Curve(A,B,Q,E,T);
            };
            Comb(Temple,[&](double K,double T){return Pt(1.,.51-T,.61*K);},219+Sign,98,28,2.1,50,.4);
        }
        else
        {
            // Individual roots follow a curved hairline under the front wave.
            // They run out toward the temple instead of standing vertically.
            auto Underpart=[&](double K,double T)
            {
                const double X=-.062+5.67*K;
                const double Z=4.49+.72*FMath::Sin(3.96*K)+.026*FMath::Sin(37.*K);
                const V A=Pt(X,Relief(false,X,Z)+.073,Z);
                const V B=Pt(X+1.93,12.33-1.94*K,7.26-2.46*K);
                const V Q=Pt(5.47+3.16*K,11.67-4.1*K,7.04-5.3*K);
                const V E=Pt(6.76+2.6*K,9.61-6.1*K,1.05-5.2*K);
                return Curve(A,B,Q,E,T);
            };
            Comb(Underpart,[&](double K,double){return Pt(.52*K,1.,.12);},61+Sign,105,23,1.36,57,.228);
            // Graduated roots bridge the hairline, following skin curvature
            // along the direction of growth. Keep tips off the central seal.
            FRandomStream Roots(4601+Sign);
            for(int J=0;J<146;J++)
            {
                const double Start=Roots.FRandRange(.015f,.971f);
                const double Short=Roots.FRandRange(.067f,.39f);
                const double Depth=Roots.FRandRange(.09f,.173f);
                const double Size=Roots.FRandRange(.006f,.029f);
                auto Strand=[&](double K,double T)
                {
                    const double X=5.39*Start+Short*(3.52*T-.38)+(K-.5)*Size*2.*FMath::Sin(T*3.13);
                    const double Z=4.45+.70*FMath::Sin(3.96*Start)-Short+T*(1.71+Short-.6*Start);
                    return Pt(X,Relief(false,X,Z)+Depth+T*T*1.22,Z);
                };
                Comb(Strand,[&](double,double){return Pt(.46*Start,1.,.33);},331+J,1,9,.01,0,0.);
            }
        }
        // Curving sideburns cover the ear. The outer layer sweeps behind it,
        // with smaller locks riding over the cheek on the inside.
        for(int I=0;I<6;I++)
        {
            const double M=(I+.5)/6.,Jitter=FMath::Sin(3.84*I+1.68*D);
            auto Side=[&](double K,double T)
            {
                const double Part=rift::sstep(.45f,1.f,float(T));
                const double U=M+(K-.5)*(.265-.259*Part);
                const double Air=FMath::Sin(T*3.14159265);
                const V A=Pt(4.21+2.04*U,8.52-9.*U,8.77-2.68*U);
                const V B=Pt(8.99+4.77*U,12.47-14.86*U,5.94-1.72*U);
                const V Q=Pt(7.87+6.46*U,8.54-13.72*U,-1.62-1.21*U);
                const V E=Pt(7.95+5.86*U+Jitter,8.67-12.31*U,-5.7+2.43*U+Jitter);
                const V G=Pt(9.71+7.13*U,7.88-16.5*U,-14.61+5.36*U);
                const V H=Blaze?Pt(8.06+7.07*U,3.8-12.74*U,-12.1+11.82*U+2.1*Jitter):
                                 Pt(8.62+10.41*U+2.*Jitter,6.43-24.65*U,-24.86+10.41*U+3.*Jitter);
                const V Line=T<.47?Curve(A,B,Q,E,T/.47):Curve(E,E+(E-Q)*.91,G,H,(T-.47)/.53);
                return Line+Pt(.8,.3,.2)*(Air*(.78*FMath::Sin(3.14159*K)+.64*Jitter));
            };
            auto Facing=[&](double,double T){return Pt(.65+M,1.-1.32*M,.32-T*.35);};
            Comb(Side,Facing,341+I*3+Sign,16,30,.56,10,.88);
        }
        auto Fringe=[&](double K,double T)
        {
            const double Wave=FMath::Sin(K*13.2+D);
            const V A=Boss?Pt(4.12+2.83*K,9.43-2.91*K,7.8-.5*K):
                            Pt(-.13+K*.51,10.36-9.16*K,4.56+6.48*K);
            const V B=Boss?Pt(5.43+3.17*K,14.4-3.17*K,6.49+2.38*K):
                            Pt(2.37+3.92*K,13.43-8.73*K,8.69+8.23*K+.47*D);
            const V Q=Boss?Pt(5.81+3.8*K,13.28-4.41*K,4.49):
                            Pt(5.89+5.58*K,12.76-12.14*K,7.31+1.42*K);
            const V E=Boss?Pt(5.82+3.13*K,12.64-4.1*K,1.3):
                            Pt(4.86+.44*D+7.13*K+.29*Wave,11.54-11.82*K*K,1.38+2.36*K);
            if(Boss&&!Blaze)
            {
                const V L=Pt(6.48+3.97*K+.33*Wave,10.2-6.2*K,1.73-K);
                if(T<.46)return Curve(A,Pt(6.45+3.*K,11.09-4.1*K,6.31),
                                       Pt(8.08+2.64*K,10.36-5.71*K,4.87),L,T/.46);
                return Curve(L,Pt(5.36+4.51*K,10.42-6.4*K,-6.05),
                             Pt(8.01+6.7*K,9.18-12.64*K,-9.6),
                             Pt(7.03+9.36*K+.47*Wave,10.86-18.2*K,-20.3+11.64*K+D),(T-.46)/.54);
            }
            if(T<.46)return Curve(A,B,Q,E,T/.46);
            const double Tail=(T-.46)/.54;
            const V G=Boss?Pt(6.76+2.84*K,11.78-2.6*K,-11.13):
                            Pt(4.27+12.37*K,10.81-14.44*K,-8.23+K*6.37);
            const V H=Boss?Pt(6.11+1.65*K+1.18*D,13.1-2.2*K,-21.65+3.9*D+10.2*K):
                            Pt(5.31+15.81*K+1.32*D,8.73-22.*K,-14.84+2.46*D+9.36*K+Wave);
            return Curve(E,E+(E-Q)*.89,G,H,Tail);
        };
        auto Axis=[&](double K,double T){return Pt(K-.22,1.-.49*K,.28-.26*T);};
        // Merge the roots above the brow, then break the free ends into
        // narrow points following slightly different lengths and curvatures.
        const int Count=Boss?5:9;
        for(int I=0;I<Count;I++)
        {
            const double Centre=(I+.5)/Count;
            const double Angle=I*4.671+D*2.;
            const double Wobble=FMath::Sin(Angle);
            auto Tress=[&](double K,double T)
            {
                const double Break=rift::sstep(.56f,1.f,float(T));
                const double Width=(1.34-1.331*Break)/Count;
                const double U=Centre+Width*(K-.5)*((I==0||I==Count-1)?.73:1.);
                const double Fold=FMath::Sin(K*3.14159265)*T*(1.9-1.76*T);
                const V Curl=Pt(1.31*Wobble,.92*FMath::Cos(Angle),2.6*Wobble);
                return Fringe(U,T)+Curl*Break+Axis(U,T)*(.39*Fold+.071*Wobble*T);
            };
            auto Facing=[&](double,double T){return Axis(Centre,T);};
            Comb(Tress,Facing,375+Sign+I*3,24,40,(Boss?1.74:3.34)/Count,17,.95);
        }
        // Loose strands ahead of the cheek and beyond the side silhouette.
        for(int I=0;I<13;I++)
        {
            const double U=I<5?.014:.61+.039*(I-5);
            auto Wisp=[&](double K,double T)
            {
                const double S=FMath::Sin(3.14159265*T);
                const V Tail=Pt((I<5?-1.:1.)*(I<5?1.38:2.6)*FMath::Sin(I*1.35+D),
                                 1.73*FMath::Cos(I*6.7),2.72*FMath::Sin(I*3.9+D));
                return Fringe(U,T)+Tail*(T*T)+Pt((K-.5)*(.012+.133*S),.29*S,.5*S);
            };
            auto Facing=[&](double,double T){return Axis(U,T);};
            Comb(Wisp,Facing,145+I,2,27,.03,2,.52);
        }
    }

    void Train(int Sign)
    {
        if(!Boss)TrainSide=Sign;
        auto Pt=[&](double X,double Y,double Z){return V(Sign*X,Y,Z);};
        const double D=Sign<0?1.:0.;
        if(Boss&&Blaze)
        {
            FRandomStream Random(511+Sign);
            for(int I=0;I<16;I++)
            {
                const double X=double(I%8)/7.,Layer=double(I/8);
                const double Height=Random.FRandRange(28.f,35.f)-16.*X+3.4*Layer;
                const double Bend=Random.FRandRange(-4.f,5.f);
                const double Back=Random.FRandRange(-10.f,-4.f)-9.*Layer;
                auto Flame=[&](double K,double T)
                {
                    const double U=K-.5;
                    const V A=Pt(8.41*X+U*3.1,4.67-6.*Layer,8.94-6.38*X);
                    const V B=Pt(4.9+12.81*X+U*5.36,8.4-8.*Layer+U,18.43-9.64*X);
                    const V Q=Pt(1.4+19.2*X+U*5.01,Back*.73+U*4.,Height*.74);
                    const V E=Pt(2.+15.82*X+Bend+U*.03,Back+U*.05,Height);
                    return Curve(A,B,Q,E,T)+Pt(1.,.6,.24)*(2.24*FMath::Sin(9.31*T+Bend)*T);
                };
                Comb(Flame,[&](double,double){return Pt(.83*X,1.,.1);},685+I+23*Sign,24,30,.97,12,.54);
            }
            return;
        }
        // Short wind-blown layers pick up above the ears, turn over the
        // shoulder and trail independently of the long central lengths.
        for(int I=0;I<10;I++)
        {
            const double Phase=I*5.23+2.27*D;
            const double Curl=FMath::Sin(Phase);
            const double H=I/9.;
            auto Wind=[&](double K,double T)
            {
                const double U=(K-.5)*(1.-T*T);
                const double Reach=Boss?.72:1.;
                const V A=Pt(5.72+U*2.7,4.47-9.19*H,6.65-3.74*H);
                const V B=Pt(11.27+3.87*U+1.55*Curl,6.92-18.81*H,5.08-6.57*H);
                const V Q=Pt(11.42+5.47*U,-.17-17.5*H,-9.12+5.81*U+2.86*Curl);
                const V E=Pt(17.16+4.32*U+4.04*H,1.64-17.3*H,-11.63-7.31*H+3.11*Curl+3.74*U);
                const V G=Pt((27.+10.05*H+5.34*Curl)*Reach,-11.46-20.32*H,-12.01-9.41*H-2.95*Curl+9.3*U);
                const V End=Pt((27.21+10.02*H+5.*Curl+5.*D)*Reach,-14.33-22.8*H,-21.6-6.*H+6.*Curl);
                const V Line=T<.49?Curve(A,B,Q,E,T/.49):Curve(E,E+(E-Q)*.88,G,End,(T-.49)/.51);
                return Line+Pt(.83,.71,2.74)*(T*FMath::Sin(10.*T+Phase));
            };
            Comb(Wind,[&](double,double T){return Pt(.64,1.-1.82*H,.73*T);},211+Sign+I*3,14,34,.64,9,1.4);
        }
        for(int Layer=0;Layer<2;Layer++)
        {
            auto Fall=[&](double K,double T)
            {
                const double U=K*K;
                const double Curl=FMath::Sin(13.6*K+D+Layer*1.24);
                const double Reach=Boss?.73:.89;
                const V A=Pt(7.52*K,4.87+1.55*U,10.86-7.9*U);
                const V B=Pt(13.06*K,-18.96+19.6*U,16.88-14.12*U);
                const V Q=Pt((13.12+1.62*Layer+2.49*Curl)*K,-19.06+17.2*U-5.*Layer+1.5*Curl*K,-18.46+8.31*U);
                const V E=Pt((24.68+4.25*Layer+4.2*Curl)*K*Reach,-26.3+12.71*U-5.8*Layer+1.9*Curl*K,-26.13+9.45*U);
                if(T<.55)return Curve(A,B,Q,E,T/.55);
                const V G=Pt((32.8+6.17*Curl)*K*Reach,-31.6+7.9*U-7.3*Layer,-47.42+18.91*U);
                const V H=Pt((22.3+6.*Curl+5.*Layer)*K*Reach,-43.27+10.66*U-6.16*Layer+4.*Curl,
                             -61.4+23.17*U+8.1*Curl+3.77*FMath::Sin(36.*K+Layer));
                return Curve(E,E+(E-Q)*.61,G,H,(T-.55)/.45);
            };
            auto Axis=[&](double K,double T){return Pt(1.43*K,Layer?-1.:.65,1.02-1.14*T);};
            for(int I=0;I<10;I++)
            {
                const double Mid=.1*I+.05;
                const double Ripple=FMath::Sin(I*3.7+D+4.*Layer);
                auto Locks=[&](double K,double T)
                {
                    const double Narrow=rift::sstep(.34f,.97f,float(T));
                    const double Width=.165-.163*Narrow;
                    const double U=Mid+Width*(K-.5)*((I==0||I==9)?.68:1.);
                    const double Arch=FMath::Sin(K*3.14159265);
                    const double S=FMath::Sin(3.14159265*T);
                    const V Offset=Pt(.64*Mid*Arch,(Layer?-1.:1.)*Arch,.28*Arch);
                    const V Sway=Pt(3.6*Ripple,1.76*FMath::Cos(I*4.9),4.04*Ripple);
                    const double Phase=I*5.42+Layer*1.82+D*3.92;
                    const double Gust=FMath::Sin(T*10.4+Phase);
                    const V Wave=Pt((3.75*Gust+1.84*D)*Mid,2.1*FMath::Cos(13.*T+Phase),4.56*Gust);
                    return Fall(U,T)+Offset*(S*1.18)+Sway*(T*T)+Wave*(S*rift::sstep(.05f,.52f,float(T)));
                };
                auto Facing=[&](double,double T){return Axis(Mid,T);};
                Comb(Locks,Facing,617+54*Layer+3*I+Sign,17,34,.57,10,2.14);
            }
        }
    }
};
