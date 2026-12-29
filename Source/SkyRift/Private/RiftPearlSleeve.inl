// Paired gold work on the hero's bare upper arms. The unobstructed view
// at 84:05.20 shows the split shoulder crest and fine line beneath it.
// At 83:21.20 the longer flames run down the biceps into the elbow guard.
namespace PearlSleeve
{
static void Draft(Sheet& Metal,Sheet& Lights,int Side)
{
    const V Root(Side*19.6664,-4.1355,146.1251),Elbow(Side*37.3162,-3.3507,123.0001);
    const V Axis=(Elbow-Root).GetSafeNormal();
    const V Outer=V::CrossProduct(Axis,V::RightVector).GetSafeNormal()*Side;
    const V Front=V::CrossProduct(Outer,Axis)*Side;

    // This coarse chart only controls brush width. Bind resolves actual
    // triangle positions separately, including both sides of each stroke.
    // First ray intersections with Art/Cast/Hero/body.fbx, in 0.01 cm.
    // Rows: 1.5 cm along the humerus. Columns: a quarter radian about
    // its axis. Keep the medial shoulder off the moving pectoral seam.
    static constexpr uint16 Radius[][13]={
        {1137, 1137, 1137, 1137, 997, 903, 785, 672, 594, 550, 525, 517, 535},
        {1117, 1117, 1117, 1117, 985, 882, 764, 663, 593, 552, 532, 523, 535},
        {1076, 1076, 1076, 1076, 947, 844, 738, 657, 603, 571, 554, 545, 549},
        {1019, 1019, 1019, 1019, 898, 802, 714, 651, 614, 590, 574, 564, 565},
        {937, 937, 937, 937, 840, 761, 692, 645, 618, 600, 586, 576, 577},
        {837, 837, 837, 837, 780, 720, 668, 633, 612, 598, 587, 578, 579},
        {734, 700, 744, 750, 713, 672, 633, 607, 593, 584, 576, 567, 568},
        {664, 660, 669, 667, 640, 617, 593, 576, 565, 557, 550, 544, 545},
        {656, 654, 635, 604, 576, 560, 545, 532, 524, 518, 514, 511, 514},
        {652, 647, 621, 578, 534, 509, 492, 481, 474, 472, 471, 473, 483},
        {646, 640, 611, 566, 512, 472, 446, 431, 424, 424, 429, 440, 459},
        {638, 632, 602, 553, 493, 443, 408, 391, 387, 390, 402, 422, 449},
        {630, 623, 593, 543, 483, 432, 394, 375, 369, 374, 388, 412, 447},
        {624, 616, 586, 538, 482, 432, 395, 374, 366, 369, 382, 407, 444},
        {620, 611, 580, 534, 482, 435, 401, 379, 369, 370, 381, 402, 438},
        {616, 605, 573, 529, 484, 441, 410, 388, 377, 375, 382, 400, 430},
        {606, 592, 559, 517, 481, 444, 419, 399, 388, 385, 389, 400, 422},
        {588, 570, 534, 495, 465, 438, 423, 410, 403, 400, 398, 402, 415},
        {561, 532, 493, 454, 434, 424, 426, 425, 422, 416, 409, 406, 410},
        {526, 482, 434, 406, 405, 422, 439, 448, 445, 434, 423, 414, 409},
        {497, 438, 391, 387, 414, 456, 480, 484, 473, 458, 438, 420, 408},
    };
    auto Surface=[&](P Q)
    {
        const double X=FMath::Clamp((Q.X+5.)/1.5,0.,12.);
        const double Y=FMath::Clamp((Q.Y+3.)/1.5,0.,20.);
        const int I=FMath::Min(int(X),11),J=FMath::Min(int(Y),19);
        auto Row=[&](int R)
        {
            return FMath::Lerp(double(Radius[R][I]),double(Radius[R][I+1]),X-I);
        };
        const double R=.01*FMath::Lerp(Row(J),Row(J+1),Y-J);
        return Root+Axis*Q.Y+(Front*FMath::Cos(Q.X/6.)+Outer*FMath::Sin(Q.X/6.))*R;
    };

    // Each knot is (angle * 6, distance down arm, brush pressure).
    // Resolve the transverse vector on the local skin tangent, so a line
    // keeps its width as it turns from the cap onto the narrower biceps.
    auto Stroke=[&](double Width,double Energy,std::initializer_list<V> Knots,bool Gild=false)
    {
        // Broad strokes are recessed between two reflective ridges. Spend
        // fewer vertices on hairlines, which just tint the skin beneath.
        const int Rings=Gild?4:Width<.145?2:3;
        const double Reach[]={0.,Gild?.31:Rings==2?.91:.64,Gild?.62:Rings==2?3.14:1.42,
                              Gild?1.47:3.34,2.52};
        const double Glow[]={1.,Gild?.84:Rings==2?.48:.73,Gild?.22:Rings==2?.018:.24,
                            Gild?.058:.016,.009};
        const C Colour[]={C(1.f,.762f,.202f),C(1.f,.658f,.093f),C(1.f,.475f,.041f),
                          C(1.f,.358f,.015f),C(1.f,.274f,.009f)};
        const V* Pin=Knots.begin();
        const int Count=int(Knots.size());
        int Row=0;
        for(int I=1;I<Count;++I)
        {
            const V A=Pin[I-1],B=Pin[I];
            const V Out=(B-Pin[FMath::Max(I-2,0)])*.156;
            const V In=(Pin[FMath::Min(I+1,Count-1)]-A)*.156;
            const int Steps=FMath::Clamp(FMath::CeilToInt((B-A).Size()*(Gild?3.6:2.91)),3,19);
            for(int J=I==1?0:1;J<=Steps;++J,++Row)
            {
                const double T=double(J)/Steps;
                const V Key=Curve(A,A+Out,B-In,B,T);
                const V D=Out*((1.-T)*(1.-T))+(B-In-A-Out)*(2.*T*(1.-T))+In*(T*T);
                const P Q(Key.X,Key.Y);
                const V Du=(Surface(Q+P(.25,0))-Surface(Q-P(.25,0)))*2.;
                const V Dv=(Surface(Q+P(0,.25))-Surface(Q-P(0,.25)))*2.;
                const V Tangent=(Du*D.X+Dv*D.Y).GetSafeNormal();
                const P Across(-Side*V::DotProduct(Dv,Tangent),Side*V::DotProduct(Du,Tangent));
                const V Cross=Du*Across.X+Dv*Across.Y;
                const double Pressure=FMath::Max(.001,Key.Z);
                const P Offset=Across*(Width*Pressure/FMath::Max(.001,Cross.Size()));
                const double Gain=Energy*FMath::Min(1.,Pressure*1.67)*
                                  (.917+.083*FMath::Cos(Q.X*.94+Q.Y*1.29));
                for(int L=-Rings;L<=Rings;++L)
                {
                    const int M=FMath::Abs(L);
                    const P Coord=Q+Offset*(L<0?-Reach[M]:Reach[M]);
                    const V Here(Coord.X,Coord.Y,.061);
                    const int K=Lights.Add(Here,V::ZeroVector,Colour[M],P(M==Rings?1.:0.,0.),P(0.,Gain*Glow[M]));
                    if(Row && L>-Rings)Lights.Join(K,2*Rings+1);
                }
                // A narrow gold edge on selected strokes, following the
                // same taper as the luminous core. Fine veins stay flat.
                if(Gild)
                {
                    for(int Lip : {-1,1})
                    {
                        for(int L=-1;L<=1;++L)
                        {
                            const P Coord=Q+Offset*(Lip*.992+L*.587);
                            const bool Inner=L*Lip<0;
                            const double Camber=FMath::Min(1.,Pressure*1.52);
                            const V Here(Coord.X,Coord.Y,.034+Camber*(L?.011:.066));
                            const C Tint=L?(Inner?C(.516f,.226f,.033f):C(.175f,.048f,.009f)):
                                C(.957f,.659f,.183f);
                            const int K=Metal.Add(Here,V::ZeroVector,
                                Tint,P(.89,L?.276:.16),P(L?.042:.13,1.));
                            if(Row && L>-1)Metal.Join(K,6);
                        }
                    }
                }
            }
        }
    };

    // Sweep from the clavicle to the outside of the deltoid. The high
    // leaf and folded fan follow the rounded summit, leaving skin between
    // the two fine spurs and the broad, burnished brow below.
    Stroke(.128,1.34,{{-.41,-1.62,0},{.58,-1.78,.79},{1.57,-1.48,.68},{2.54,-1.51,.49},
        {3.8,-1.04,.92},{4.66,-.16,.65},{5.11,.04,0}});
    Stroke(.266,1.48,{{2.01,-1.92,0},{2.21,-.86,.52},{3.29,-.15,.84},{4.19,.58,1.14},
        {4.59,1.69,1.13},{4.73,2.55,.93},{5.37,3.85,0}},true);
    Stroke(.107,1.26,{{2.08,-1.83,0},{1.89,-.58,.88},{2.28,.35,.74},
        {3.61,1.32,.44},{4.14,2.91,0}});
    Stroke(.101,1.14,{{1.89,-1.04,0},{1.63,.19,.72},{1.83,.98,.85},
        {2.68,1.38,.95},{3.45,2.39,.51},{3.93,2.68,0}});
    Stroke(.078,.96,{{.12,-.29,0},{.62,.84,.83},{1.91,1.53,.81},
        {2.31,2.22,.93},{1.86,2.53,.79},{1.17,2.21,0}});
    Stroke(.353,1.61,{{-.38,1.2,0},{.33,1.57,.49},{1.18,2.81,.92},{2.02,3.25,1.14},
        {3.11,3.29,1.03},{4.19,3.78,.64},{4.98,4.59,.88},{5.84,5.1,.94},
        {6.18,5.69,0}},true);
    Stroke(.103,1.28,{{-.24,2.08,0},{.18,2.91,.73},{1.11,3.84,.93},
        {2.52,4.07,.65},{3.37,3.75,0}});
    // A bronze return tucks behind the arch. The leaf at the outer corner
    // encloses an almond of skin, rather than a solid mass of gold.
    Stroke(.271,1.35,{{-.01,3.12,0},{.21,4.19,.65},{1.1,4.71,.89},{1.89,5.44,.55},
        {2.11,6.45,.95},{2.87,7.14,1.11},{3.87,7.13,.97},{4.72,6.3,.62},
        {4.96,5.42,0}},true);
    Stroke(.135,.97,{{-.44,4.36,0},{.13,5.1,.81},{.91,5.47,.84},{1.55,6.29,.49},
        {1.86,7.61,.91},{2.76,8.08,.97},{3.93,7.86,.74},{4.75,7.14,0}});
    Stroke(.14,1.41,{{4.57,6.61,0},{4.98,5.83,.75},{5.73,5.91,.86},{6.36,6.51,.78},
        {6.54,7.15,.31},{5.81,7.01,1.01},{5.26,6.55,0}});
    // Split hook at the inner seam and a narrow flame pointing toward
    // the pectoral. No stroke crosses the folded underside of the arm.
    Stroke(.113,1.24,{{-.29,3.61,0},{-.95,4.36,.98},{-1.11,5.46,.83},
        {-.76,6.22,.61},{-.19,6.71,.92},{.44,6.37,0}});
    Stroke(.097,1.22,{{-.23,5.44,0},{.49,6.07,.83},{.87,7.08,.98},
        {.11,6.97,.62},{-.42,7.62,.88},{-1.19,7.27,.68},{-1.47,6.64,0}});
    Stroke(.133,1.21,{{-1.36,5.12,0},{-1.69,6.22,.84},{-1.68,7.47,.93},
        {-1.17,8.13,.57},{-.69,8.21,.74},{-1.49,9.3,.71},{-1.65,10.36,0}});
    Stroke(.081,1.11,{{-3.32,7.17,0},{-2.71,7.75,.69},{-2.39,8.81,.97},
        {-1.91,8.39,.56},{-1.49,7.94,0}});

    // Luminous flame on the lateral cap. The three bent points converge
    // on the low corner of the border. The inner split follows the twist
    // into the upper arm, visible in the raised and lowered poses.
    Stroke(.199,1.74,{{4.72,.24,0},{5.51,1.27,.58},{5.83,2.63,1.09},
        {6.49,3.49,.98},{7.07,4.63,.8},{6.93,5.78,.65},{6.22,5.35,0}});
    Stroke(.236,1.92,{{6.02,1.83,0},{6.67,2.49,.68},{7.27,3.77,.81},{8.01,4.42,.97},
        {8.49,5.62,1.05},{8.11,6.54,.87},{7.55,6.16,.68},{7.39,5.34,0}});
    Stroke(.175,1.53,{{9.73,3.47,0},{9.52,4.64,.63},{9.81,6.32,.89},
        {9.28,7.18,.74},{8.74,7.27,.41},{8.69,8.33,.81},{8.04,9.8,0}});
    Stroke(.182,1.76,{{4.19,8.39,0},{5.18,7.63,.99},{5.99,7.89,.83},
        {6.82,7.95,.49},{7.23,7.17,.71},{7.58,8.36,.97},{8.02,9.98,0}});
    Stroke(.116,1.32,{{5.46,8.41,0},{6.19,8.5,.71},{6.62,8.88,.97},
        {7.37,9.28,.81},{7.92,10.14,0}});
    Stroke(.125,1.28,{{11.65,4.66,0},{11.03,5.82,.67},{10.81,6.97,1.02},
        {10.06,7.66,.47},{9.45,8.92,.93},{8.41,9.59,0}});
    Stroke(.104,1.21,{{-4.11,10.75,0},{-2.58,10.09,.86},{-1.76,10.45,.62},
        {-.25,9.69,.75},{1.96,9.57,.91},{3.44,8.97,.81},{4.92,8.89,.82},
        {6.48,9.37,.93},{7.91,10.51,.99},{9.2,9.8,.89},{10.64,9.51,.71},{11.81,9.87,0}});

    // Long strokes spiral away from the border, fork and turn back into
    // the bicep. Keep the elbow clear of the separate bracer pivot.
    Stroke(.137,1.31,{{5.8,10.06,0},{5.79,11.27,.72},{5.01,12.58,.97},
        {3.37,13.89,.87},{2.75,15.59,.55},{3.21,16.51,.98},{4.26,16.86,0}});
    Stroke(.227,1.49,{{1.89,10.19,0},{1.68,11.92,.64},{.72,12.94,1.01},
        {-.33,14.58,.87},{-.61,16.17,.7},{-1.34,17.92,1.08},
        {-2.73,19.37,.89},{-3.43,21.11,.72},{-3.29,22.94,0}},true);
    Stroke(.118,1.34,{{1.01,10.67,0},{.77,11.63,.89},{-.37,12.5,.94},
        {-1.09,14.19,.71},{-1.01,15.09,.94},{-1.47,16.02,.58},{-2.03,16.11,0}});
    Stroke(.143,1.28,{{3.67,10.18,0},{3.44,11.43,.68},{2.88,12.48,.88},
        {1.48,13.66,.96},{.91,15.05,.84},{.83,16.65,.53},{.06,18.43,.94},
        {-1.25,19.44,.73},{-2.16,21.25,.84},{-1.87,23.57,0}});
    Stroke(.103,1.24,{{.97,15.09,0},{1.67,15.97,.74},{1.83,17.66,.95},
        {1.23,18.86,.77},{.03,19.75,.89},{-.34,21.11,0}});
    Stroke(.111,1.21,{{-4.23,14.33,0},{-3.28,13.79,.73},{-2.77,12.08,.86},
        {-1.74,11.27,.95},{-1.17,10.93,0}});
    Stroke(.129,1.23,{{-3.74,14.56,0},{-2.91,14.43,.84},{-2.02,13.84,.96},
        {-2.16,14.94,.76},{-2.88,16.79,.99},{-4.41,17.85,0}});
    Stroke(.126,1.29,{{5.63,13.18,0},{4.46,14.38,.93},{4.1,15.59,.68},
        {4.68,17.42,.78},{4.37,18.83,.99},{3.09,20.23,.67},{2.55,22.34,.83},{2.88,24.32,0}});
    Stroke(.151,1.38,{{8.84,11.18,0},{7.11,12.57,.83},{6.42,14.14,.91},
        {6.51,16.75,.62},{5.72,18.72,.95},{4.53,21.66,0}});
    Stroke(.091,1.23,{{10.15,10.89,0},{9.19,12.09,.92},{8.87,13.93,.86},
        {7.94,16.14,.6},{7.42,17.96,.89},{7.73,20.02,0}});
    Stroke(.107,1.28,{{6.83,18.28,0},{6.12,19.46,.81},{6.,21.18,.94},
        {5.26,22.74,.81},{4.41,23.59,0}});
}

// Inverse skin binds come from FitInsideRobe's component override. They
// already contain FitTrapezius, including its nonuniform scale and shear.
// Skin the FBX control points first; interpolating bone weights at a stroke
// vertex instead does not reproduce the triangle plane during a shoulder roll.
struct Point { int32 X,Y,Z; uint16 First; uint8 Count; };
struct Influence { uint8 Index; uint16 Weight; };
struct Triangle { uint16 A,B,C; int16 MinU,MaxU,MinT,MaxT; };
#include "RiftPearlSleeveGrid.inl"

struct Anchor
{
    int32 Face;
    double B,C,Lift;
};
struct Pattern
{
    Sheet Metal,Lights;
    TArray<Anchor> Foil,Glow;
    TArray<int32> Bones;
    TArray<V> Local,Posed,Normals;
    const Point* Points=nullptr;
    const Influence* Skin=nullptr;
    const Triangle* Faces=nullptr;
    bool Dormant=false;

    bool Bind(USkeletalMeshComponent& Body,int Side)
    {
        const auto& Ref=Body.GetRefPoseOverride();
        if(!Ref.IsValid())return false;
        const bool Left=Side>0;
        Points=Left?LeftPoints:RightPoints;
        Skin=Left?LeftSkin:RightSkin;
        Faces=Left?LeftFaces:RightFaces;
        const int PointCount=Left?UE_ARRAY_COUNT(LeftPoints):UE_ARRAY_COUNT(RightPoints);
        const int FaceCount=Left?UE_ARRAY_COUNT(LeftFaces):UE_ARRAY_COUNT(RightFaces);
        const int JointCount=Left?UE_ARRAY_COUNT(LeftRig):UE_ARRAY_COUNT(RightRig);
        for(int I=0;I<JointCount;++I)
        {
            const FName Name(Left?LeftRig[I]:RightRig[I]);
            const int32 Index=Body.GetBoneIndex(Name);
            if(!Ref->RefBasesInvMatrix.IsValidIndex(Index))return false;
            Bones.Add(Index);
        }
        // Cache each weighted joint's local position, without decomposing
        // the shear into rotation and scale. The topology stays unchanged.
        Posed.SetNumUninitialized(PointCount);
        Normals.SetNumUninitialized(FaceCount);
        for(int I=0;I<PointCount;++I)
        {
            const auto& Pt=Points[I];
            const V At=V(Pt.X,Pt.Y,Pt.Z)*.0001;
            const auto Fitted=RiftUpperBack::Tailor(At);
            Posed[I]=At;
            for(int J=0;J<Pt.Count;++J)
            {
                const int32 Bone=Bones[Skin[Pt.First+J].Index];
                const auto Q=Ref->RefBasesInvMatrix[Bone].TransformPosition(FVector3f(Fitted));
                Local.Add(V(Q.X,Q.Y,Q.Z));
            }
        }
        Draft(Metal,Lights,Side);
        const V Root(Side*19.6664,-4.1355,146.1251),Elbow(Side*37.3162,-3.3507,123.0001);
        const V Axis=(Elbow-Root).GetSafeNormal();
        const V Outer=V::CrossProduct(Axis,V::RightVector).GetSafeNormal()*Side;
        const V Front=V::CrossProduct(Outer,Axis)*Side;
        auto Project=[&](const Sheet& Layer,TArray<Anchor>& Mapping)
        {
            Mapping.Reserve(Layer.Positions.Num());
            for(const V& Key:Layer.Positions)
            {
                const V Origin=Root+Axis*Key.Y;
                const V Ray=Front*FMath::Cos(Key.X/6.)+Outer*FMath::Sin(Key.X/6.);
                Anchor Best{INDEX_NONE,0.,0.,Key.Z};
                double Nearest=13.;
                for(int I=0;I<FaceCount;++I)
                {
                    const auto& F=Faces[I];
                    if(Key.Y*100.<F.MinT || Key.Y*100.>F.MaxT ||
                       Key.X*100.<F.MinU || Key.X*100.>F.MaxU)continue;
                    const V AB=Posed[F.B]-Posed[F.A],AC=Posed[F.C]-Posed[F.A];
                    const V H=V::CrossProduct(Ray,AC);
                    const double Det=V::DotProduct(AB,H);
                    if(FMath::Abs(Det)<1.e-9)continue;
                    const V AO=Origin-Posed[F.A],K=V::CrossProduct(AO,AB);
                    const double U=V::DotProduct(AO,H)/Det,W=V::DotProduct(Ray,K)/Det;
                    if(U<-.00001 || W<-.00001 || U+W>1.00001)continue;
                    const double D=V::DotProduct(AC,K)/Det;
                    if(D<=0. || D>=Nearest)continue;
                    Nearest=D;
                    Best={I,U,W,Key.Z};
                }
                // Omit this arm if the artist's guide left the exported
                // patch. Never fall back to a floating rigid attachment.
                if(Best.Face==INDEX_NONE)return false;
                Mapping.Add(Best);
            }
            return true;
        };
        return Project(Metal,Foil)&&Project(Lights,Glow)&&Pose(Body);
    }

    bool Pose(USkeletalMeshComponent& Body)
    {
        const auto& Joints=Body.GetComponentSpaceTransforms();
        for(int32 Bone:Bones)if(!Joints.IsValidIndex(Bone))return false;
        for(int I=0;I<Posed.Num();++I)
        {
            const auto& Pt=Points[I];
            V Sum=V::ZeroVector;
            for(int J=0;J<Pt.Count;++J)
            {
                const int K=Pt.First+J;
                const auto& Link=Skin[K];
                Sum+=Joints[Bones[Link.Index]].TransformPosition(Local[K])*double(Link.Weight);
            }
            Posed[I]=Sum*(1./65535.);
        }
        for(int I=0;I<Normals.Num();++I)
        {
            const auto& F=Faces[I];
            Normals[I]=V::CrossProduct(Posed[F.B]-Posed[F.A],Posed[F.C]-Posed[F.A]).GetSafeNormal();
        }
        auto Drape=[&](Sheet& Layer,const TArray<Anchor>& Mapping)
        {
            for(int I=0;I<Mapping.Num();++I)
            {
                const auto& Pin=Mapping[I];
                const auto& F=Faces[Pin.Face];
                const V A=Posed[F.A],N=Normals[Pin.Face];
                Layer.Positions[I]=A+(Posed[F.B]-A)*Pin.B+(Posed[F.C]-A)*Pin.C+N*Pin.Lift;
                Layer.Normals[I]=N;
            }
        };
        Drape(Metal,Foil);
        Drape(Lights,Glow);
        // Keep the bevel's moving highlight transverse to the actual lip.
        for(int I=0;I<Metal.Positions.Num();I+=3)
        {
            const V Across=(Metal.Positions[I+2]-Metal.Positions[I]).GetSafeNormal();
            Metal.Normals[I]=(Metal.Normals[I]-Across*.58).GetSafeNormal();
            Metal.Normals[I+2]=(Metal.Normals[I+2]+Across*.58).GetSafeNormal();
        }
        return true;
    }

    void Follow(USkeletalMeshComponent& Body,UProceduralMeshComponent& Patch)
    {
        if(!Patch.IsVisible()||!Pose(Body))
        {
            if(!Dormant)
            {
                Patch.SetMeshSectionVisible(0,false);
                Patch.SetMeshSectionVisible(1,false);
                Dormant=true;
            }
            return;
        }
        Patch.UpdateMeshSection_LinearColor(0,Metal.Positions,Metal.Normals,{},{},{},{},{},{},false);
        Patch.UpdateMeshSection_LinearColor(1,Lights.Positions,Lights.Normals,{},{},{},{},{},{},false);
        if(Dormant)
        {
            Patch.SetMeshSectionVisible(0,true);
            Patch.SetMeshSectionVisible(1,true);
            Dormant=false;
        }
    }
};
}

template<class TMount>
static UProceduralMeshComponent* PearlUpperArm(USkeletalMeshComponent* Body,int Side,TMount& Mount,
                                                UMaterialInstanceDynamic* Trace)
{
#if !UE_BUILD_SHIPPING
    const auto& Stand=RiftFigureStand::Costume();
    if(Stand.Valid())
    {
        // This stand is rigid. Resolve the original strokes on the sampled
        // donor surface once, without the MetaHuman skinning callback.
        Sheet Metal,Lights;
        PearlSleeve::Draft(Metal,Lights,Side);
        auto Conform=[&](Sheet& Layer)
        {
            for(int32 I=0;I<Layer.Positions.Num();++I)
            {
                const V Key=Layer.Positions[I];
                const P Q(Key.X,Key.Y);
                const V A=Stand.Sleeve(Side,Q);
                const V Du=Stand.Sleeve(Side,Q+P(.21,0))-Stand.Sleeve(Side,Q-P(.21,0));
                const V Dt=Stand.Sleeve(Side,Q+P(0,.15))-Stand.Sleeve(Side,Q-P(0,.15));
                const V N=V::CrossProduct(Du,Dt).GetSafeNormal()*double(Side);
                Layer.Positions[I]=A+N*(Key.Z+Stand.Param(61).Z);
                Layer.Normals[I]=N;
            }
        };
        Conform(Metal);
        Conform(Lights);
        for(int I=0;I+2<Metal.Positions.Num();I+=3)
        {
            const V Across=(Metal.Positions[I+2]-Metal.Positions[I]).GetSafeNormal();
            Metal.Normals[I]=(Metal.Normals[I]-Across*.58).GetSafeNormal();
            Metal.Normals[I+2]=(Metal.Normals[I+2]+Across*.58).GetSafeNormal();
        }
        UE_LOG(LogTemp,Display,TEXT("Rift sleeve surface side=%d solid=%d wash=%d"),
            Side,Metal.Positions.Num(),Lights.Positions.Num());
        auto* Patch=Mount(Body,NAME_None,FTransform::Identity,&Metal,&Lights,Trace);
        Patch->SetLightingChannels(true,false,true);
        return Patch;
    }
#endif
    auto Sleeve=MakeShared<PearlSleeve::Pattern>();
    if(!Sleeve->Bind(*Body,Side))
    {
        UE_LOG(LogTemp,Warning,TEXT("Rift pearl arm %d incomplete skin binding, hiding strokes"),Side);
        return nullptr;
    }
    auto* Patch=Mount(Body,NAME_None,FTransform::Identity,&Sleeve->Metal,&Sleeve->Lights,Trace);
    Patch->SetLightingChannels(true,false,true);
    const TWeakObjectPtr<UProceduralMeshComponent> Item(Patch);
    const TWeakObjectPtr<USkeletalMeshComponent> Source(Body);
    Body->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(
        Patch,[Item,Source,Sleeve]()
        {
            if(Item.IsValid()&&Source.IsValid())Sleeve->Follow(*Source.Get(),*Item.Get());
        }));
    return Patch;
}
