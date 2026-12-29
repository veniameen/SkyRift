// NoEdge in the combat skeleton's reference frame. All positions are in cm.
// Keep this path per actor: the passive socket driver is also the source of
// the face, layered silk, armour and the gameplay hit locations.
struct FCombatSkin
{
    using V=FVector;
    using M=UProceduralMeshComponent;
    struct Weights {uint16 Id[4],W[4];};
    static_assert(sizeof(Weights)==16);
    struct Joint
    {
        int32 Index;
        FTransform Inverse,Pose;
    };
    struct Pin
    {
        int32 A,B,C;
        FVector3f Bary;
        FVector3f Offset,Normal;
    };
    enum class Mode:uint8 { Trace, Belt, Shoulder };
    struct Layer
    {
        TWeakObjectPtr<M> Part;
        Mode Kind;
        int32 Side,Section,Driver=INDEX_NONE;
        TArray<Pin> Pins;
        TArray<V> P,N;
    };
    struct Limb
    {
        int32 Shoulder,Arm,Elbow,Hand;
        V Root,Axis;
    };
    TArray<Joint> Joints;
    TArray<Weights> Links;
    TArray<Layer> Layers;
    TArray<V> Bind,Normals,Out,Light,PositionCache;
    int32 Chest=INDEX_NONE;
    TArray<FProcMeshTangent> Tangents,Original;
    TWeakObjectPtr<M> Mesh;
    Limb Limbs[2];
    int32 Hip,Waist;
    int32 Steps=0;
    TArray<int32> Visible;
    TArray<FQuat> Rotation;
    static bool Active()
    {
        return RiftManny::CombatBody() || (RiftAtelier::ImportedBody() &&
            Clothed() && FParse::Param(FCommandLine::Get(),TEXT("RiftMotionDesk")));
    }

    // Only the relief, inlay and embroidered sash deform. Weapon plates,
    // footwear and forearm guards keep their original rigid bone sockets.
    void Attach(M* Item,Mode Kind=Mode::Trace,int32 Side=0)
    {
        if(!Item||!Active())return;
        if(Kind!=Mode::Trace||Item->GetAttachSocketName()!=NAME_None)
        {
            auto* Parent=Item->GetAttachParent();
            Item->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform,NAME_None);
            Item->SetRelativeTransform(FTransform::Identity);
        }
        for(int32 I=0;I<Item->GetNumSections();++I)
        {
            const auto* Block=Item->GetProcMeshSection(I);
            if(!Block||Block->ProcVertexBuffer.IsEmpty())continue;
            Layer& L=Layers.AddDefaulted_GetRef();
            L.Part=Item;L.Kind=Kind;L.Side=Side;L.Section=I;
            if(Kind==Mode::Shoulder)break;
            for(const auto& Point:Block->ProcVertexBuffer)
            {
                L.P.Add(Point.Position);
                L.N.Add(Point.Normal);
            }
        }
    }

    int32 JointId(const USkeletalMeshComponent& Source,FName Name)
    {
        const auto& R=Source.GetSkeletalMeshAsset()->GetRefSkeleton();
        int32 Slot=R.FindBoneIndex(Name);
        if(Slot==INDEX_NONE)
        {
            UE_LOG(LogTemp,Error,TEXT("Rift NoEdge missing bone %s"),*Name.ToString());
            return INDEX_NONE;
        }
        return Joints.Add({Slot,FAnimationRuntime::GetComponentSpaceTransformRefPose(R,Slot).Inverse(),FTransform::Identity});
    }

    // Store triangle coordinates once. The entire filigree follows the same
    // three posed body vertices at every frame, including the raised edges.
    void Project(const TArray<int32>& Surface)
    {
        TMap<FIntVector,TArray<int32>> Grid;
        auto Cell=[](const V& A){return FIntVector(FMath::FloorToInt(A.X*.75),FMath::FloorToInt(A.Y*.75),FMath::FloorToInt(A.Z*.75));};
        for(int32 I=0;I<Surface.Num();I+=3)
        {
            const V P=(Bind[Surface[I]]+Bind[Surface[I+1]]+Bind[Surface[I+2]])/3.;
            if(P.Z>105. && FMath::Abs(P.X)<45.)Grid.FindOrAdd(Cell(P)).Add(I);
        }
        int32 Count=0;
        for(auto& L:Layers)
        {
            if(L.Kind==Mode::Shoulder)continue;
            L.Pins.Reserve(L.P.Num());
            for(int32 I=0;I<L.P.Num();++I)
            {
                const V P=L.P[I];
                if(L.Kind==Mode::Belt)
                {
                    L.Pins.Add({0,0,0,FVector3f(float(rift::sstep(106.f,124.f,float(P.Z))*.72),0,0),
                        FVector3f(P),FVector3f(L.N[I])});
                    continue;
                }
                const FIntVector Home=Cell(P);
                int32 Best=INDEX_NONE;
                double Min=1.e7;
                V Foot=V::ZeroVector;
                for(int32 Ring=0;Ring<=6;++Ring)
                {
                    for(int32 X=-Ring;X<=Ring;++X)
                    for(int32 Y=-Ring;Y<=Ring;++Y)
                    for(int32 Z=-Ring;Z<=Ring;++Z)
                    {
                        if(FMath::Max3(FMath::Abs(X),FMath::Abs(Y),FMath::Abs(Z))!=Ring)continue;
                        const auto* Found=Grid.Find(Home+FIntVector(X,Y,Z));
                        if(!Found)continue;
                        for(int32 K:*Found)
                        {
                            const V& A=Bind[Surface[K]];
                            const V& B=Bind[Surface[K+1]];
                            const V& C=Bind[Surface[K+2]];
                            const V Q=FMath::ClosestPointOnTriangleToPoint(P,A,B,C);
                            const double D=(P-Q).SizeSquared();
                            if(D<Min){Min=D;Best=K;Foot=Q;}
                        }
                    }
                    if(Ring>=1 && Min<FMath::Square(Ring*1.25))break;
                }
                if(Best<0){L.Pins.Reset();break;}
                const int32 A=Surface[Best],B=Surface[Best+1],C=Surface[Best+2];
                V W=FMath::ComputeBaryCentric2D(Foot,Bind[A],Bind[B],Bind[C]);
                if(W.ContainsNaN()||W.SizeSquared()>1.01)W=V(1,0,0);
                L.Pins.Add({A,B,C,FVector3f(W),FVector3f(P-Foot),FVector3f(L.N[I])});
                ++Count;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Rift NoEdge projected=%d layers=%d"),Count,Layers.Num());
    }
    bool Start(USkeletalMeshComponent& Body,M* Target,const TArray<V>& P,const TArray<V>& N,
               const TArray<FProcMeshTangent>& T,const TArray<int32>& Surface)
    {
        const FString File=FPaths::ProjectDir()/TEXT("Art/Portrait/StudySkin.bin");
        TArray<uint8> Data;
        if(IFileManager::Get().FileSize(*File)>8000000||
           !FFileHelper::LoadFileToArray(Data,*File)||Data.Num()<16)return false;
        int32 H[4];
        FMemory::Memcpy(H,Data.GetData(),16);
        if(H[0]!=0x314b5352||H[1]!=P.Num()||H[2]<1||H[2]>1024||H[3]!=4||
           Data.Num()!=16+64*H[2]+16*P.Num())return false;
        for(int32 I=0;I<H[2];++I)
        {
            const char* Key=reinterpret_cast<const char*>(Data.GetData()+16+64*I);
            if(!Key[0]||Key[63]||JointId(Body,FName(UTF8_TO_TCHAR(Key)))==INDEX_NONE)return false;
        }
        Links.SetNumUninitialized(P.Num());
        FMemory::Memcpy(Links.GetData(),Data.GetData()+16+64*H[2],16*P.Num());
        for(const auto& Row:Links)
        {
            int32 Sum=0;
            for(int J=0;J<4;++J){if(Row.Id[J]>=H[2])return false;Sum+=Row.W[J];}
            if(Sum!=65535)return false;
        }
        Hip=JointId(Body,"pelvis");
        Waist=JointId(Body,"spine_02");
        if(Hip<0||Waist<0)return false;
        for(int S=0;S<2;++S)
        {
            auto& L=Limbs[S];
            L.Shoulder=JointId(Body,S?"clavicle_l":"clavicle_r");
            L.Arm=JointId(Body,S?"upperarm_l":"upperarm_r");
            L.Elbow=JointId(Body,S?"lowerarm_l":"lowerarm_r");
            L.Hand=JointId(Body,S?"hand_l":"hand_r");
            if(L.Shoulder<0||L.Arm<0||L.Elbow<0||L.Hand<0)return false;
            L.Root=Joints[L.Arm].Inverse.Inverse().GetLocation();
            L.Axis=(Joints[L.Elbow].Inverse.Inverse().GetLocation()-L.Root).GetSafeNormal();
        }
        Bind=P;Normals=N;Original=T;Tangents=T;Out=P;Light=N;PositionCache=P;
        // Put each procedural draw in a moving local frame. Unreal can
        // then reproject it using the torso/limb motion in the velocity pass.
        Chest=JointId(Body,"spine_05");
        if(Chest<0)return false;
        for(auto& L:Layers)
        {
            L.Driver=Chest;
            if(L.Kind==Mode::Belt)L.Driver=Hip;
            else if(L.Kind==Mode::Trace&&!L.P.IsEmpty())
            {
                const auto& A=L.P[0];
                if(FMath::Abs(A.X)>17. && A.Z>113.)L.Driver=Limbs[A.X>0.].Arm;
                else if(A.Z<133.)L.Driver=Waist;
            }
        }
        for(int32 I=1;I<Layers.Num();++I)
            if(Layers[I].Part==Layers[I-1].Part)Layers[I].Driver=Layers[I-1].Driver;
        Rotation.SetNumUninitialized(P.Num());
        TBitArray<> Used(false,P.Num());
        for(int32 I:Surface)Used[I]=true;
        for(int32 I=0;I<P.Num();++I)if(Used[I])Visible.Add(I);
        Project(Surface);
        for(const auto& L:Layers)if(L.Kind!=Mode::Shoulder && L.Pins.Num()!=L.P.Num())return false;
        Mesh=Target;
        UE_LOG(LogTemp,Display,TEXT("Rift NoEdge weighted=%d bones=%d influences=4 forward_seat=0.50 high_seat=0.85"),P.Num(),H[2]);
        return true;
    }
    void Pose(USkeletalMeshComponent& Body)
    {
        if(!Mesh.IsValid())return;
        const auto& Component=Body.GetComponentSpaceTransforms();
        for(auto& J:Joints)
        {
            if(!Component.IsValidIndex(J.Index))return;
            J.Pose=J.Inverse*Component[J.Index];
        }
        // Rotate normals and the cast relief by the same hemisphere-correct
        // quaternion blend. Positions use the normalized linear skin weights.
        for(int32 I:Visible)
        {
            const auto& W=Links[I];
            const auto& Q0=Joints[W.Id[0]].Pose.GetRotation();
            V Sum=V::ZeroVector;
            FQuat Twist(0,0,0,0);
            for(int32 K=0;K<4;++K)
            {
                if(!W.W[K])continue;
                const auto& Transform=Joints[W.Id[K]].Pose;
                const auto& Q=Transform.GetRotation();
                const double Ratio=double(W.W[K])/65535.;
                Sum+=Transform.TransformPosition(Bind[I])*Ratio;
                Twist+=Q*((Q0|Q)<0.?-Ratio:Ratio);
            }
            Twist.Normalize();
            Rotation[I]=Twist;
            Out[I]=Sum;
            Light[I]=Twist.RotateVector(Normals[I]);
            Tangents[I].TangentX=Twist.RotateVector(Original[I].TangentX);
        }
        const FTransform Inv=Joints[Chest].Pose.Inverse();
        Mesh->SetRelativeTransform(Joints[Chest].Pose);
        for(int32 I:Visible)
        {
            PositionCache[I]=Inv.TransformPosition(Out[I]);
            Light[I]=Inv.TransformVectorNoScale(Light[I]);
            Tangents[I].TangentX=Inv.TransformVectorNoScale(Tangents[I].TangentX);
        }
        Mesh->UpdateMeshSection_LinearColor(0,PositionCache,Light,{},{},{},{},{},Tangents,false);
        const FTransform& H=Joints[Hip].Pose;
        const FTransform& W=Joints[Waist].Pose;
        int32 Parts=0;
        for(auto& L:Layers)
        {
            if(!L.Part.IsValid()||!L.Part->IsVisible())continue;
            ++Parts;
            if(L.Kind==Mode::Shoulder)
            {
                // A rigid pauldron rides the clavicle. Take the swing of
                // the arm without inheriting the long-axis twist.
                const auto& S=Limbs[L.Side];
                const auto& Clavicle=Joints[S.Shoulder].Pose;
                const auto& Arm=Joints[S.Arm].Pose;
                const V A=Clavicle.TransformVectorNoScale(S.Axis);
                const V B=Arm.TransformVectorNoScale(S.Axis);
                const FQuat Swing=FQuat::FindBetweenNormals(A,B);
                const double Lift=FMath::Clamp((B.Z-A.Z)*.82,0.,1.);
                const auto Q=FQuat::Slerp(FQuat::Identity,Swing,.39+.16*Lift)*Clavicle.GetRotation();
                const V Seat=Clavicle.TransformVectorNoScale(V(L.Side?1.65:-1.25,0.,0.));
                // Forward reach can be high relative to the clavicle even
                // when the whole upper body leans down during an evade.
                const double Reach=L.Side ? FMath::Clamp((Clavicle.InverseTransformVectorNoScale(B).Y-.65)/.30,0.,1.) : 0.;
                const double Glide=.50*Reach*Reach*(3.-2.*Reach);
                // Clear the medial rim over the trapezius at full abduction.
                const double Open=FMath::Clamp((Lift-.28)/.26,0.,1.);
                const double High=Open*Open*(3.-2.*Open);
                const V Centre=Arm.TransformPosition(S.Root)+Seat+
                    V((L.Side?.85:-.85)*High,Glide,(L.Side?2.35:1.65)+1.8*Lift+.45*High);
                L.Part->SetRelativeTransform(FTransform(Q,Centre-Q.RotateVector(S.Root)));
                continue;
            }
            const FTransform Local=Joints[L.Driver].Pose.Inverse();
            if(L.Section==0)L.Part->SetRelativeTransform(Joints[L.Driver].Pose);
            for(int32 I=0;I<L.Pins.Num();++I)
            {
                const auto& Pin=L.Pins[I];
                const V Offset(Pin.Offset),Normal(Pin.Normal);
                const V B(Pin.Bary);
                if(L.Kind==Mode::Belt)
                {
                    L.P[I]=FMath::Lerp(H.TransformPosition(Offset),W.TransformPosition(Offset),B.X);
                    L.N[I]=FMath::Lerp(H.TransformVectorNoScale(Normal),W.TransformVectorNoScale(Normal),B.X).GetSafeNormal();
                }
                else
                {
                    const V Foot=Out[Pin.A]*B.X+Out[Pin.B]*B.Y+Out[Pin.C]*B.Z;
                    const FQuat& Q=Rotation[Pin.A];
                    L.P[I]=Foot+Q.RotateVector(Offset);
                    L.N[I]=Q.RotateVector(Normal);
                }
                L.P[I]=Local.TransformPosition(L.P[I]);
                L.N[I]=Local.TransformVectorNoScale(L.N[I]);
            }
            L.Part->UpdateMeshSection_LinearColor(L.Section,L.P,L.N,{},{},{},{},{},{},false);
        }
        ++Steps;
        if(!RiftAtelier::Active())return;
        // The small pose record lets the independent clearance check use
        // the actual transforms evaluated by Unreal rather than a second
        // playback of the input keys.
        const int32 F=RiftAtelier::Desk().MotionFrame;
        if(F<0||F>=(RiftAtelier::Desk().bSteps?368:180))return;
        TArray<FVector3f> Audit;
        Audit.Reserve(4*Joints.Num());
        for(const auto& J:Joints)
        {
            Audit.Add(FVector3f(J.Pose.TransformVector(V::ForwardVector)));
            Audit.Add(FVector3f(J.Pose.TransformVector(V::RightVector)));
            Audit.Add(FVector3f(J.Pose.TransformVector(V::UpVector)));
            Audit.Add(FVector3f(J.Pose.GetTranslation()));
        }
        const auto Data=MakeArrayView(reinterpret_cast<const uint8*>(Audit.GetData()),Audit.Num()*12);
        // The signed development build already streams its per-frame
        // measurements. Chunk the palette to stay below the log line limit.
        for(int32 I=0;I<Data.Num();I+=480)
        {
            const FString Packet=FBase64::Encode(Data.GetData()+I,FMath::Min(480,Data.Num()-I));
            UE_LOG(LogTemp,Display,TEXT("Rift palette f=%d offset=%d values=%s"),F,I,*Packet);
        }
        UE_LOG(LogTemp,Display,TEXT("Rift NoEdge frame=%d parts=%d visible=%d"),F,Parts,Visible.Num());
    }
};
