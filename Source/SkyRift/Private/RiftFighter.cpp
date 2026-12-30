#include "SkyRiftMode.h"
#include "RiftAnim.h"
#include "RiftFighterChains.h"
#include "RiftFighterFace.h"
#include "RiftSpace.h"
#include "AnimationRuntime.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#if WITH_EDITOR
#include "GroomBindingCompiler.h"
#endif
#include "GroomComponent.h"
#include "GroomBuilder.h"
#include "HairStrandsInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/PointLightComponent.h"
#include "BoneContainer.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/FileHelper.h"
#include "TextureResource.h"
#include "RiftPorcelain.inl"
#include "RiftAtelier.h"
#include "RiftManny.inl"
#if !UE_BUILD_SHIPPING
bool RiftAtelier::ShortNoEdgeNeck()
{
    static const bool Use=RiftManny::CombatBody()||(ImportedBody()&&
        (FParse::Param(FCommandLine::Get(),TEXT("RiftWardrobe"))||
         FParse::Param(FCommandLine::Get(),TEXT("RiftNoEdgeNeck"))));
    return Use;
}
#endif
#include "RiftSternum.inl"
#include "RiftUpperBack.inl"
#include "RiftDirectManny.inl"
#include "Misc/Base64.h"
#include "RiftFigureStand.inl"
#include "RiftRegalia.inl"
#include "RiftPortraitFit.inl"

void RiftApplyLipFold(FRiftRegalia& Outfit,float Amount)
{
    if(IsInGameThread()&&!Outfit.bPlatinum)
        Outfit.Lip.Apply(Outfit.FaceTone[0].Get(),Amount);
}

namespace
{
void ConfigureMesh(USkeletalMeshComponent* Mesh)
{
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(true);
    Mesh->SetBoundsScale(1.35f);
    Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

USkeletalMesh* CastMesh(const FString& Name, const FString& Part)
{
    const FString Leaf=TEXT("SKM_")+Name+TEXT("_")+Part+TEXT("Mesh");
    const FString Package=FString(TEXT("/Game/MH/Built"))/Name/Part/Leaf;
    if (!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<USkeletalMesh>(nullptr,*(Package+TEXT(".")+Leaf));
}

rift::V Metres(const FVector& V) { return {float(V.Y*.01),float(V.Z*.01),float(-V.X*.01)}; }
}

ASkyRiftFighter::ASkyRiftFighter()
{
    PrimaryActorTick.bCanEverTick=false;
    Body=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Warrior"));
    SetRootComponent(Body);
    ConfigureMesh(Body);
    Face=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Face"));
    Face->SetupAttachment(Body);
    ConfigureMesh(Face);
}

void ASkyRiftFighter::Equip(bool bOpponent)
{
    const FString Name=bOpponent?TEXT("Boss"):TEXT("Hero");
    USkeletalMesh* Skin=CastMesh(Name,TEXT("Body"));
    USkeletalMesh* Head=CastMesh(Name,TEXT("Face"));
    if (!Skin || !Head)
    {
        UE_LOG(LogTemp,Error,TEXT("Rift %s needs a matching MH body and face"),*Name);
        return;
    }
    Body->SetSkeletalMeshAsset(Skin);
    if(!bOpponent)FitInsideRobe(Body);
    else
    {
        RiftFiligree::GuardArmor::FitGuardLegs(Body);
        ShapeGuardFit(Body,true);
    }
    Body->SetAnimInstanceClass(URiftAnim::StaticClass());
    // The controller ticks just this component synchronously before camera and FX consume sockets.
    // Face, groom and fabric can then evaluate in parallel, with the completed body as their source.
    Body->SetComponentTickEnabled(false);
    Face->SetSkeletalMeshAsset(Head);
    FitPortrait(Face,bOpponent);
    if(!bOpponent)
    {
#if !UE_BUILD_SHIPPING
        if(!RiftAtelier::FigureStand()||RiftAtelier::ImportedBody())
#endif
            RiftUpperBack::Fit(Face,Body);
        ShapeSternum(Face);
    }
    Face->SetAnimInstanceClass(URiftFighterFace::StaticClass());
    Face->AddTickPrerequisiteComponent(Body);

    const FReferenceSkeleton& Ref=Head->GetRefSkeleton();
    auto Rest=[&](FName Bone)
    {
        const int32 I=Ref.FindBoneIndex(Bone);
        return I==INDEX_NONE ? FTransform::Identity : FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I);
    };
    ReferenceHead=Rest("head");
    EyeCenter=ReferenceHead.InverseTransformPosition((Rest("FACIAL_L_Eye").GetLocation()+Rest("FACIAL_R_Eye").GetLocation())*.5);

    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    const FString Folder=TEXT("/Game/Rift/Cast/")+Name;
    TArray<FAssetData> Parts;
    USkeletalMeshComponent* Outfit=nullptr;
    const FName Suit(*(TEXT("SK_")+Name));
    const FName Cards(*(TEXT("SK_")+Name+TEXT("_Cards")));
    Registry.GetAssetsByPath(FName(*(Folder/TEXT("Costume"))),Parts,true);
    Registry.GetAssetsByPath(FName(*(Folder/TEXT("Hair"))),Parts,true);
    // At BeginPlay the uncooked registry can still be discovering /Game. Load the
    // contracted pieces directly in that case, keeping any additional accessories.
    auto KnownPart=[&](const FString& Package,UClass* Type)
    {
        const FName Key(*Package);
        if (Parts.ContainsByPredicate([&](const FAssetData& Part){return Part.PackageName==Key;})
            || !FPackageName::DoesPackageExist(Package)) return;
        const FString Path=Package+TEXT(".")+FPackageName::GetShortName(Package);
        if (UObject* Object=StaticLoadObject(Type,nullptr,*Path)) Parts.Emplace(Object);
    };
    KnownPart(Folder/TEXT("Costume")/Suit.ToString(),USkeletalMesh::StaticClass());
    const FString CardPath=Folder/TEXT("Hair")/Cards.ToString();
    // Load the actual mesh first. A missing or broken card asset must not
    // suppress a usable binding, including when a forced-card run is requested.
    KnownPart(CardPath,USkeletalMesh::StaticClass());
    const auto* CardData=Parts.FindByPredicate([&](const FAssetData& P){return P.AssetName==Cards;});
    USkeletalMesh* CardMesh=CardData ? Cast<USkeletalMesh>(CardData->GetAsset()) : nullptr;
    const bool bCardMode=CardMesh && FParse::Param(FCommandLine::Get(),TEXT("RiftHairCards"));
    const bool bSilk=!bCardMode && !FParse::Param(FCommandLine::Get(),TEXT("RiftMeshHair"));
    if (bOpponent && !bSilk && !bCardMode) KnownPart(Folder/TEXT("Hair")/(TEXT("GB_")+Name),UGroomBindingAsset::StaticClass());
    for (const FAssetData& Part : Parts)
    {
        if (Part.AssetClassPath==USkeletalMesh::StaticClass()->GetClassPathName() && Part.AssetName.ToString().StartsWith(TEXT("SK_")))
        {
            if (Part.AssetName==Cards) continue;
            auto* Mesh=Cast<USkeletalMesh>(Part.GetAsset());
            if (!Mesh) continue;
            auto* Piece=NewObject<USkeletalMeshComponent>(this);
            ConfigureMesh(Piece);
            Piece->SetupAttachment(Body);
            Piece->SetSkeletalMeshAsset(Mesh);
            Piece->SetAnimInstanceClass(URiftFighterChains::StaticClass());
            Piece->RegisterComponent();
            Piece->AddTickPrerequisiteComponent(Body);
            Piece->AddTickPrerequisiteComponent(Face);
            Clothing.Add(Piece);
            // Full outfits supplied by look include skinned hands. Accessories alone must not hide skin.
            if (Part.AssetName==Suit)
            {
                Outfit=Piece;
                Body->SetVisibility(false,false);
            }
        }
        else if (bOpponent && !bSilk && !bCardMode && Part.AssetClassPath==UGroomBindingAsset::StaticClass()->GetClassPathName())
        {
            auto* Binding=Cast<UGroomBindingAsset>(Part.GetAsset());
            if (!Binding || !Binding->GetGroom() || Binding->GetTargetSkeletalMesh()!=Head) continue;
#if WITH_EDITOR
            // A fresh uncooked face invalidates the binding cache. Resolve just
            // this binding before the first title portrait, never the whole DDC.
            if (Binding->IsCompiling())
                FGroomBindingCompilingManager::Get().FinishCompilation({Binding});
#endif
            if (!UGroomBindingAsset::IsBindingAssetValid(Binding,false,true)
                || !UGroomBindingAsset::IsCompatible(Head,Binding,true)
                || !UGroomBindingAsset::IsCompatible(Binding->GetGroom(),Binding,true)) continue;
            auto* Hair=NewObject<UGroomComponent>(this);
            Hair->SetupAttachment(Face);
            Hair->SetGroomAsset(Binding->GetGroom(),Binding);
            if (bOpponent)
            {
                // The cool sky is already reflected in the fibres. Keep a neutral,
                // low-value base on the black locks and independent silver temples.
                for (FName Slot : {FName(TEXT("Ink")), FName(TEXT("Tail")), FName(TEXT("Silver"))})
                {
                    const int32 Index=Hair->GetMaterialIndex(Slot);
                    auto* Dye=Index==INDEX_NONE ? nullptr : Hair->CreateDynamicMaterialInstance(Index);
                    if (!Dye)
                    {
                        UE_LOG(LogTemp,Warning,TEXT("Missing Boss hair slot %s"),*Slot.ToString());
                        continue;
                    }
                    const bool bSilver=Slot==TEXT("Silver");
                    Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 1"),bSilver ?
                        FLinearColor(.22f,.211f,.202f) : FLinearColor(.56f,.50f,.44f));
                    Dye->SetVectorParameterValue(TEXT("Gray Hair Tint 2"),bSilver ?
                        FLinearColor(.68f,.66f,.64f) : FLinearColor(.79f,.73f,.66f));
                    Dye->SetScalarParameterValue(TEXT("Gray Hair Value Min"),bSilver?.034f:.0025f);
                    Dye->SetScalarParameterValue(TEXT("Gray Hair Value Max"),bSilver?.072f:.008f);
                    Dye->SetScalarParameterValue(TEXT("Specular Max"),bSilver?.031f:.014f);
                }
            }
            if(bOpponent)
            {
                // The beard shares two groups with silver tips. Keep those
                // groups short from registration. Changing a bound group's
                // length while the camera cuts can stretch roots across the
                // screen for a frame. Brows and lashes also live on the face.
                Hair->UpdateHairGroupsDesc();
                const auto& GroomRenderGroups=Binding->GetGroom()->GetHairGroupsRendering();
                for(int32 I=0;I<GroomRenderGroups.Num() && Hair->GroomGroupsDesc.IsValidIndex(I);I++)
                {
                    const FName Slot=GroomRenderGroups[I].MaterialSlotName;
                    if(Slot==TEXT("Brows") || Slot==TEXT("Silver"))
                    {
                        Hair->GroomGroupsDesc[I].HairLengthScale_Override=true;
                        Hair->GroomGroupsDesc[I].HairLengthScale=0.f;
                    }
                }
            }
            // Dynamically allocated grooms skip UGroomComponent::PostLoad.
            // Request their material PSOs before registration creates a scene proxy.
            Hair->SetCastShadow(false); // the card underlay casts the silhouette
            Hair->PrecachePSOs();
            Hair->RegisterComponent();
            Hair->AddTickPrerequisiteComponent(Face);
            // SetForceStreamedLOD is a no-op on UGroomComponent in 5.8.
            // SetForcedLOD with a registered proxy queues an actual request.
            // Keep the same binding LOD through the entire close-up.
            FString Profile;
            FParse::Value(FCommandLine::Get(),TEXT("RiftQuality="),Profile);
            Hair->SetForcedLOD(Profile.Equals(TEXT("Cinematic"),ESearchCase::IgnoreCase)?0:1);
            Grooms.Add(Hair);
        }
    }
    // Keep both representations registered. No loads or changes to the
    // skeleton binding when the camera cuts. Cards inherit the ring bones.
    if (CardMesh)
    {
        HairCards=NewObject<USkeletalMeshComponent>(this);
        ConfigureMesh(HairCards);
        HairCards->SetupAttachment(Body);
        HairCards->SetSkeletalMeshAsset(CardMesh);
        if (Outfit) HairCards->SetLeaderPoseComponent(Outfit);
        else HairCards->SetAnimInstanceClass(URiftFighterChains::StaticClass());
        // Keep a real, animated scalp behind the groom at all times. A
        // registered groom may take more than one render frame to cover it.
        HairCards->SetVisibility(false);
        HairCards->SetCastShadow(false);
        HairCards->PrecachePSOs();
        HairCards->RegisterComponent();
        HairCards->SetForcedLOD(1); // skeletal mesh API is one-based
        HairCards->SetTextureForceResidentFlag(true);
        HairCards->AddTickPrerequisiteComponent(Outfit ? Outfit : Face.Get());
        Clothing.Add(HairCards);
    }
    if (bSilk)
    {
        const FTransform Local=FTransform(FVector(0,0,bOpponent?187.4:172.7))*ReferenceHead.Inverse();
        RiftFiligree::InstallSilkGroom(this,Local,false,bOpponent);
        RiftFiligree::InstallSilkGroom(this,Local,true,bOpponent);
    }
    if (!HairCards && Grooms.IsEmpty())
        UE_LOG(LogTemp,Warning,TEXT("Rift %s has neither cards nor a compatible groom"),*Name);
    UE_LOG(LogTemp,Display,TEXT("Rift equipped %s %s %s bodyPost=%s facePost=%s outfits=%d grooms=%d"),
        *Name,*Skin->GetName(),*Head->GetName(),*GetNameSafe(Body->GetPostProcessInstance()),
        *GetNameSafe(Face->GetPostProcessInstance()),Clothing.Num(),Grooms.Num());
}

rift::FighterSockets ASkyRiftFighter::SyncPose(const rift::Duel& D,bool bOpponent)
{
    const auto Position=RiftSpace::Cm(bOpponent?D.enemy:D.player);
    const auto Facing=RiftSpace::World(bOpponent?D.ef:D.pf);
    const auto Orientation=FRotationMatrix::MakeFromYZ(Facing,FVector::UpVector).ToQuat();
    const int32 Shot=D.state==rift::State::Title?0:D.revealing()?1:D.ult()<0?2:D.ult()<rift::presentation::Wide?3:4;
    const bool bRestart=PreviousClock<0 || D.clock<PreviousClock || FVector::DistSquared(Position,GetActorLocation())>40000.;
    bResetPose=bRestart || ShotIndex!=Shot;
    ShotIndex=Shot;
    const float Seconds=bRestart?0.f:FMath::Clamp(D.clock-PreviousClock,0.f,.1f);
    PreviousClock=D.clock;
    SetActorTransform(FTransform(Orientation,Position),false,nullptr,bResetPose?ETeleportType::ResetPhysics:ETeleportType::None);
    const bool bVanish=bOpponent?D.ult()>=1.72f:D.revealing();
    if (IsHidden()!=bVanish) SetActorHiddenInGame(bVanish);
    AttackPhase=bOpponent?D.enemyAction():D.swing()<1?D.swing():-1.f;
    GuardWeight=bOpponent?rift::sstep(0,.28f,D.guardUntil-D.t):D.guard();
    for (USkeletalMeshComponent* Piece : Clothing)
    {
        if (bResetPose)
        {
            Piece->ResetAnimInstanceDynamics(ETeleportType::ResetPhysics);
            Piece->ForceClothNextUpdateTeleportAndReset();
        }
        if (auto* Anim=Cast<URiftFighterChains>(Piece->GetAnimInstance()))
            Anim->SetMotionRate(D.paused?0.f:D.freeze>0?.18f:1.f,Seconds);
    }
    rift::FighterSockets S;
    auto* Anim=Cast<URiftAnim>(Body->GetAnimInstance());
    if (!Anim) return S;
    Anim->Sync(D,bOpponent,bRestart);
    Body->UpdateLODStatus();
    Body->TickAnimation(D.revealing()?Seconds:Anim->Input.dt,false);
    Body->RefreshBoneTransforms();
#if !UE_BUILD_SHIPPING
    // Sample the finished pose after the MH post-process, in centimetres.
    static const bool bReview=FParse::Param(FCommandLine::Get(),TEXT("RiftMotion"));
    if (bReview)
    {
        const auto& P=Anim->Input;
        // Compare joints in the actor frame. Camera movement, flight height
        // and the root's forward speed should not masquerade as arm motion.
        static const bool bMeasure=FParse::Param(FCommandLine::Get(),TEXT("RiftMeasureMotion"));
        if(bMeasure)
        {
            auto Location=[&](FName Name) {return Body->GetSocketTransform(Name,RTS_Component).GetLocation();};
            const FVector Hip=Location("pelvis"), Chest=Location("spine_05");
            const FVector Spine=Location("neck_01")-Hip;
            const FVector L=Location("hand_l")-Chest, R=Location("hand_r")-Chest;
            const FVector Knees=Location("calf_l")-Location("calf_r");
            const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Spine.Y,Spine.Z));
            UE_LOG(LogTemp,Display,TEXT("Rift arc %s %d %.4f %.4f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f"),
                bOpponent?TEXT("Boss"):TEXT("Hero"),int32(P.action),P.phase,P.gait,
                Pitch,Hip.X,Hip.Z,L.X,L.Y,L.Z,R.X,R.Y,R.Z,Knees.Y,Knees.Z);
        }
        if (P.actionMix<1 || P.recoil>0 || P.action==rift::anim::Parry)
            UE_LOG(LogTemp,Display,TEXT("Rift lead %s t=%.4f clock=%.4f clip=%d mix=%.3f flinch=%.3f brace=%.3f"),
                bOpponent?TEXT("Boss"):TEXT("Hero"),D.t,D.clock,int32(P.action),P.actionMix,P.recoil,P.brace);
    }
    if (bReview && !bOpponent)
    {
        auto Joint=[&](FName Name) {return Body->GetSocketTransform(Name,RTS_Component);};
        const auto& Input=Anim->Input;
        const FVector Hip=Joint("pelvis").GetLocation();
        const FVector Spine=Joint("neck_01").GetLocation()-Hip;
        const FVector Hand=Joint("hand_r").GetLocation()-Joint("spine_05").GetLocation();
        const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Spine.Y,Spine.Z));
        const FVector Stagger=Joint("calf_l").GetLocation()-Joint("calf_r").GetLocation();
        const double Lead=Joint("foot_l").GetLocation().Y-Joint("foot_r").GetLocation().Y;
        UE_LOG(LogTemp,Display,TEXT("Rift pose %.4f %s %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f"),
            D.t,Input.action==rift::anim::None ? TEXT("Stride") : UTF8_TO_TCHAR(rift::anim::Names[Input.action]),
            Input.phase,Pitch,Stagger.Y,Lead,Hip.X,Hip.Z,Joint("foot_l").GetLocation().X,Hand.X,Hand.Y,Hand.Z);
        if (Input.action==rift::anim::Parry || Input.brace>0)
            UE_LOG(LogTemp,Display,TEXT("Rift brace %.4f %.3f %.2f %.2f"),D.clock,Input.brace,Hip.Y,Pitch);
        if (Input.action==rift::anim::Seal || (Input.action==rift::anim::Finisher && D.ult()<.95f))
        {
            // Same inner-pad vertex offsets used to fit the gesture to Hero.
            auto Gap=[&](FName L,FName R,const FVector& Pad)
            {
                return FVector::Distance(Joint(L).TransformPosition(Pad),Joint(R).TransformPosition(-Pad));
            };
            UE_LOG(LogTemp,Display,TEXT("Rift pads %.4f %.4f %.3f %.3f"),
                Input.sealTime,D.ult(),Gap("index_03_l","index_03_r",{2.444,-.199,.440}),
                Gap("middle_03_l","middle_03_r",{2.261,.446,.449}));
        }
    }
    if (bReview && Anim->Input.ground)
    {
        const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
        auto Sole=[&](FName Foot,FName Toe)
        {
            FVector Point=Body->GetSocketLocation(Foot);
            auto Height=[&](FName Bone)
            {
                const int32 Index=Ref.FindBoneIndex(Bone);
                return Index==INDEX_NONE ? 1e4 : Body->GetSocketLocation(Bone).Z-
                    FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Index).GetLocation().Z;
            };
            Point.Z=FMath::Min(Height(Foot),Height(Toe));
            return Point;
        };
        const FVector L=Sole("foot_l","ball_l"), R=Sole("foot_r","ball_r");
        UE_LOG(LogTemp,Display,TEXT("Rift soles %s %.4f %d %.3f %.3f %.2f %.2f %.2f %.2f %.2f %.2f"),
            bOpponent?TEXT("Boss"):TEXT("Hero"),D.t,int32(Anim->Input.action),Anim->Input.phase,
            Anim->Input.motion,L.X,L.Y,L.Z,R.X,R.Y,R.Z);
    }
#endif
    const FTransform Head=Body->GetSocketTransform("head");
    const FQuat Frame=Head.GetRotation()*ReferenceHead.GetRotation().Inverse();
    S.valid=true;
    S.head=Metres(Head.GetLocation());
    S.eyes=Metres(Head.TransformPosition(EyeCenter));
    S.axes={Metres(Frame.GetAxisX()*100),Metres(Frame.GetAxisZ()*100),Metres(Frame.GetAxisY()*100)};
    S.right=Metres(Body->GetSocketLocation(Body->DoesSocketExist("middle_01_r")?"middle_01_r":"hand_r"));
    S.left=Metres(Body->GetSocketLocation(Body->DoesSocketExist("middle_01_l")?"middle_01_l":"hand_l"));
    return S;
}

void ASkyRiftFighter::SyncFace(const rift::Duel& D,bool bOpponent,const FVector& Target,bool bCinematic)
{
    // Both looks keep their own roots, sections and wind pivots. A swap
    // changes visibility, tick state and the camera's hidden list together.
    const bool bDark=bOpponent ? !(D.phase2 && D.cutaway()>.25f) :
        (D.ult()<0.f || D.state==rift::State::Title);
    const bool bPearl=!bDark && PearlGrooms.Num()==5;
    const bool bStrands=bPearl || (bDark && Grooms.Num()==5);
    const bool bDraw=bStrands;
    const bool bBed=false;
    // USkinnedMeshComponent uses 1 for the highest detail, 0 for automatic.
    const int32 PortraitLOD=(!bOpponent&&D.state==rift::State::Title&&bCinematic)?1:0;
    if(Face->GetForcedLOD()!=PortraitLOD)Face->SetForcedLOD(PortraitLOD);
    if(HairCards && HairCards->IsVisible())HairCards->SetVisibility(false);
    if (!bHairInitialized || bPearl!=bPearlActive || bStrands!=bGroomActive || bDraw!=bDrawGroom || bBed!=bScalpOnly)
    {
        auto Activate=[](const TArray<TObjectPtr<UGroomComponent>>& Parts,bool Enabled)
        {
            for (UGroomComponent* Hair : Parts)
            {
                Hair->SetVisibility(Enabled);
                Hair->SetComponentTickEnabled(Enabled);
            }
        };
        Activate(Grooms,bStrands && !bPearl);
        Activate(PearlGrooms,bPearl);
        bPearlActive=bPearl;
        bHairInitialized=true;
        bGroomActive=bStrands;
        bDrawGroom=bDraw;
        bScalpOnly=bBed;
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("RiftMotion")))
            UE_LOG(LogTemp,Display,TEXT("Rift hair %s t=%.3f clock=%.3f cine=%d hidden=%d strands=%d cards=%d primed=%d bed=%d pearl=%d"),
                bOpponent?TEXT("Boss"):TEXT("Hero"),D.t,D.clock,int(bCinematic),int(IsHidden()),
                int(bDraw),int(HairCards && HairCards->IsVisible()),int(bStrands),int(bBed),int(bPearl));
#endif
    }
    if (bStrands && bResetPose)
        for (UGroomComponent* Hair : (bPearl?PearlGrooms:Grooms)) Hair->ResetSimulation();
    // Apply the pressure to each leaf according to its bind orientation. The
    // chain filters propagate this through the hem, cape and free hair ends.
    auto Pulse=[](float Age)
    {
        return rift::sstep(-.035f,.055f,Age)*rift::sstep(.47f,.17f,Age);
    };
    const float Clock=D.t+D.elapsed;
    const float Flight=bOpponent ? .69f*rift::sstep(0,.94f,D.enemy.y) : D.flying();
    const float Gust=bOpponent
        ? FMath::Max(D.dangerous() ? Pulse(Clock-D.aiHit) : 0.f,Pulse(Clock-D.hitAt))
        : FMath::Max3(Pulse(Clock-D.slashAt-D.strikeTime*.47f)*(D.heavy ? 1.f : .65f),
                      Pulse(Clock-D.wardAt-.13f),Pulse(Clock-D.castTime-.47f));
    const float Shock=FMath::Max(Pulse(D.ult()-1.23f),Pulse(D.ult()-rift::presentation::Court));
    const float Pressure=Flight+(1.f-.53f*Flight)*FMath::Max(Gust*1.12f,Shock*1.4f);
    for (USkeletalMeshComponent* Piece : Clothing)
        if (auto* Anim=Cast<URiftFighterChains>(Piece->GetAnimInstance()))
        {
            Anim->SetFaceBoundHair(bDraw,D.clock);
            Anim->SetPressure(Pressure);
#if !UE_BUILD_SHIPPING
            const auto& Studio=RiftAtelier::Desk();
            Anim->SetFit(!bOpponent&&RiftFigureStand::FCombatSkin::Active(),bOpponent,D.phase2,
                (bOpponent?Studio.bGuardRun:Studio.bMotionDesk)?Studio.MotionFrame:-1);
#else
            Anim->SetFit(false,bOpponent,D.phase2,-1);
#endif
        }

    const auto* Motion=Cast<URiftAnim>(Body->GetAnimInstance());
    if (auto* Performance=Cast<URiftFighterFace>(Face->GetAnimInstance()))
    {
        if(!Performance->Regalia)
        {
            Performance->Regalia=MakeShared<FRiftRegalia>();
            Performance->Regalia->Fit(this,bOpponent);
#if !UE_BUILD_SHIPPING
            if(!bOpponent&&RiftManny::CombatBody()&&
               !RiftFigureStand::Mount(*Body.Get(),Performance->Regalia->CombatSkin))
                UE_LOG(LogTemp,Error,TEXT("Rift NoEdge combat binding failed"));
            // Inspection only. Keep the actual pose, lights, skin and lens.
            if(!bOpponent&&RiftAtelier::Active()&&FParse::Param(FCommandLine::Get(),TEXT("RiftBackBare")))
            {
                TInlineComponentArray<UPrimitiveComponent*> Pieces(this);
                int32 Hidden=0;
                for(auto* Piece:Pieces)
                {
                    if(RiftFigureStand::Clothed())continue;
                    if(Piece==Body.Get()||Piece==Face.Get())continue;
                    if((RiftAtelier::FigureStand()||
                        (RiftManny::Direct()&&FParse::Param(FCommandLine::Get(),TEXT("RiftDirectGroom"))))&&
                       (Piece->IsA<UGroomComponent>()||Piece->GetAttachParent()==Face.Get()))continue;
                    Piece->SetHiddenInGame(true,false);
                    ++Hidden;
                }
                UE_LOG(LogTemp,Display,TEXT("Rift back uncovered pieces=%d"),Hidden);
                if(RiftAtelier::FigureStand())
                {
                    // The hidden gold collar has its own amber bounce light.
                    // Keep the original setup available for controlled comparisons.
                    if((RiftAtelier::ImportedBody()||RiftFigureStand::Clothed())&&FParse::Param(FCommandLine::Get(),TEXT("RiftBareCollar")))
                    {
                        if(auto* Bounce=Performance->Regalia->CollarBounce.Get())
                        {
                            Bounce->SetVisibility(false);
                            UE_LOG(LogTemp,Display,TEXT("Rift figure collar bounce off"));
                        }
                    }
                    if(RiftFigureStand::Clothed())
                    {
                        UE_LOG(LogTemp,Display,TEXT("Rift wardrobe neutral donor=%d metal=%d robe=%d"),
                            int32(RiftAtelier::ImportedBody()),Performance->Regalia->Wardrobe[0].Num(),
                            int32(Performance->Regalia->Robe.IsValid()));
                    }
                    if(RiftAtelier::ImportedBody()&&!RiftFigureStand::Mount(*Body.Get(),Performance->Regalia->CombatSkin))
                        UE_LOG(LogTemp,Error,TEXT("Rift figure donor load failed"));
                    UE_LOG(LogTemp,Display,TEXT("Rift figure neutral donor=%d driver_hidden=%d head_hidden=%d"),
                        int32(RiftAtelier::ImportedBody()),int32(Body->bHiddenInGame),int32(Face->bHiddenInGame));
                }
            }
#endif
        }
        Performance->Regalia->Animate(D,bOpponent,Pressure);
        if(bOpponent)Performance->Regalia->ClearTemple(Body.Get(),D.phase2);
#if !UE_BUILD_SHIPPING
        if(bOpponent&&RiftAtelier::Desk().bGuardBust)
        {
            // Inspect the upper body and seam without losing the head, eyes or groom.
            for(auto& Piece:Clothing)if(Piece)Piece->SetVisibility(false,false);
            for(auto& Items:Performance->Regalia->Wardrobe)
                for(auto& Item:Items)
                    if(Item.IsValid()&&Item->GetAttachParent()==Body.Get())Item->SetVisibility(false);
        }
        if(bOpponent&&RiftAtelier::Desk().bGuardRun&&RiftAtelier::Desk().MotionFrame>=0)
        {
            // Distances from actual moving fittings to the throat and temple
            // core. Sampling the metal itself catches detached actor sockets.
            const FVector Pivot=Body->GetSocketLocation(TEXT("neck_02"));
            const FVector Temple=Body->GetSocketLocation(TEXT("head"));
            double Neck=999.,HeadGap=999.,Cuff=999.;
            int32 Shoulders=0,Cuffs=0,Seen=0;
            for(const auto& Item:Performance->Regalia->Wardrobe[int32(D.phase2)])
            {
                if(!Item.IsValid()||Item->GetAttachParent()!=Body.Get()||!Item->IsVisible())continue;
                ++Seen;
                const FName Socket=Item->GetAttachSocketName();
                const bool Armor=Socket=="clavicle_l"||Socket=="clavicle_r";
                const bool Sleeve=Socket=="lowerarm_l"||Socket=="lowerarm_r";
                if(!Armor&&!Sleeve)continue;
                const auto* Block=Item->GetProcMeshSection(0);
                if(!Block||Block->ProcVertexBuffer.IsEmpty())continue;
                Shoulders+=int32(Armor);
                Cuffs+=int32(Sleeve);
                const auto ItemPose=Item->GetRelativeTransform()*Body->GetSocketTransform(Socket);
                for(const auto& Point:Block->ProcVertexBuffer)
                {
                    const auto P=ItemPose.TransformPosition(Point.Position);
                    if(Armor){
                        Neck=FMath::Min(Neck,FVector::DistSquared(P,Pivot));
                        HeadGap=FMath::Min(HeadGap,FVector::DistSquared(P,Temple));
                    }else Cuff=FMath::Min(Cuff,FVector::DistSquared(P,Temple));
                }
            }
            UE_LOG(LogTemp,Display,TEXT("Rift sentinelfit f=%d parts=%d shoulders=%d cuffs=%d neck=%.3f head=%.3f cuff=%.3f"),
                RiftAtelier::Desk().MotionFrame,Seen,Shoulders,Cuffs,FMath::Sqrt(Neck),FMath::Sqrt(HeadGap),FMath::Sqrt(Cuff));
        }
        if(!bOpponent&&RiftManny::Direct())Performance->Regalia->DirectBody.Tick(Body.Get());
        if(!bOpponent)Performance->Regalia->CombatSkin.Pose(*Body.Get());
#endif
        Performance->Sync(D,bOpponent,bResetPose,&Target,Motion?Motion->Input.breath:-1.f);
    }
}
