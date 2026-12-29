#include "RiftFxComponent.h"
#include "RiftFxReview.h"
#include "RiftSpace.h"
#include "SkyRiftMode.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"

void URiftFxComponent::Init(APlayerController* OwnerPC)
{
    Player=OwnerPC;
    auto Surface=[this](const TCHAR* Name,const TCHAR* Path,bool bAnimated){
        auto* Component=NewObject<UProceduralMeshComponent>(GetOwner(),Name,RF_Transient);
        Component->SetupAttachment(GetOwner()->GetRootComponent());
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCastShadow(false);
        auto* Material=LoadObject<UMaterialInterface>(nullptr,Path);
        if(!Material){UE_LOG(LogTemp,Error,TEXT("Rift FX missing %s"),Path);}
        else if(bAnimated)Animated.Add(Component->CreateDynamicMaterialInstance(0,Material));
        else Component->SetMaterial(0,Material);
        Component->RegisterComponent();
        return Component;
    };
    Silk=Surface(TEXT("FlowingQi"),TEXT("/Game/Rift/FX/M_FX_Silk.M_FX_Silk"),true);
    Lens=Surface(TEXT("RefractingAir"),TEXT("/Game/Rift/FX/M_FX_Refraction.M_FX_Refraction"),true);
    Mantle=Surface(TEXT("Crust"),TEXT("/Game/Rift/FX/M_FX_Mantle.M_FX_Mantle"),false);
    Debris=Surface(TEXT("FallingSlate"),TEXT("/Game/Rift/M_Jade.M_Jade"),false);
    static const TCHAR* Systems[]={TEXT("JadeSpray"),TEXT("RedSpall"),TEXT("Incense"),TEXT("Breath"),TEXT("Kiln"),TEXT("Sunfall")};
    static_assert(std::size(Systems)==size_t(rift::Stage::Mist::Count));
    for(auto Name:Systems){
        auto Path=FString::Printf(TEXT("/Game/Rift/FX/NS_%s.NS_%s"),Name,Name);
        auto* System=LoadObject<UNiagaraSystem>(nullptr,*Path);
        if(!System)UE_LOG(LogTemp,Error,TEXT("Rift FX missing %s"),Name);
        // Submit asset pipeline requests at title load, before the
        // first volley or parry needs to draw a new particle family.
        if(System) System->PrecacheAssetPSOs();
        Effects.Add(System);
    }
#if !UE_BUILD_SHIPPING
    const TCHAR* Args=FCommandLine::Get();
    FString Selection;
    if(FParse::Param(Args,TEXT("RiftReplay"))&&FParse::Param(Args,TEXT("RiftMotion"))&&
       !FParse::Param(Args,TEXT("RiftListen"))&&!FParse::Param(Args,TEXT("RiftMovie"))&&
       FParse::Value(Args,TEXT("RiftFxFrames="),Selection,false))
        Review=MakeShared<FRiftFxReview>(Selection);
#endif
}

void URiftFxComponent::ReadHands(rift::Stage& Stage) const
{
    const auto* PC=Cast<ASkyRiftPlayerController>(Player.Get());
    if(!PC)return;
    static const FName Names[][5]={
        {"thumb_03_r","index_03_r","middle_03_r","ring_03_r","pinky_03_r"},
        {"thumb_03_l","index_03_l","middle_03_l","ring_03_l","pinky_03_l"}};
    for(int Hand=0;Hand<4;Hand++){
        auto& Info=Stage.hands[Hand];
        Info.valid=false;
        const ASkyRiftFighter* Fighter=Hand<2?static_cast<ASkyRiftFighter*>(PC->Hero.Get()):PC->Opponent.Get();
        if(!IsValid(Fighter)||!IsValid(Fighter->Body))continue;
        Info.valid=true;
        for(int I=0;I<5;I++){
            FName Joint=Names[Hand%2][I];
            if(!Fighter->Body->DoesSocketExist(Joint)){Info.valid=false;break;}
            const FTransform Finger=Fighter->Body->GetSocketTransform(Joint);
            const FVector P=Finger.GetLocation();
            Info.tips[I]={float(P.Y*.01),float(P.Z*.01),float(-P.X*.01)};
            if(I==2 && Hand<2){
                // Same distal pad and handedness as RiftFighterSeal.inl.
                const FVector Pad=Finger.TransformPosition(FVector(2.261,.446,.449)*(Hand?1.:-1.));
                Info.middlePad={float(Pad.Y*.01),float(Pad.Z*.01),float(-Pad.X*.01)};
            }
        }
    }
}

void URiftFxComponent::Present(const rift::Stage& Stage, bool bPrime)
{
#if !UE_BUILD_SHIPPING
    if(Review){
        Review->Sample(Stage);
        if(Review->bHidden){
            Silk->SetVisibility(false);Lens->SetVisibility(false);
            Mantle->SetVisibility(false);Debris->SetVisibility(false);
            return;
        }
    }
#endif
    for(const auto& Mat:Animated)if(Mat)Mat->SetScalarParameterValue(TEXT("DuelAge"),Stage.t);
    // Reuse slots by system. Lightweight emitters evaluate position from their
    // initial seed and age, so a replay seek needs no prior particle history.
    TArray<bool,TInlineAllocator<32>> Used;
    Used.Init(false,Pool.Num());
    auto Draw=[&](UNiagaraSystem* System,rift::V Position,float Age){
        if(!System)return;
        int32 Index=0;
        while(Index<Pool.Num()&&(Used[Index]||Pool[Index]->GetAsset()!=System))++Index;
        if(Index==Pool.Num()){
            auto* Instance=NewObject<UNiagaraComponent>(GetOwner(),NAME_None,RF_Transient);
            Instance->SetAutoActivate(false);
            Instance->SetAsset(System);
            Instance->SetForceSolo(true);
            Instance->SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
            Instance->SetLockDesiredAgeDeltaTimeToSeekDelta(false);
            Instance->SetSeekDelta(1.f/30.f);
            Instance->SetWorldLocation(RiftSpace::Cm(Position));
            Instance->RegisterComponent();
            Pool.Add(Instance);
            Used.Add(false);
        }
        Used[Index]=true;
        UNiagaraComponent* Instance=Pool[Index];
        Instance->SetWorldLocation(RiftSpace::Cm(Position));
        if(!Instance->IsActive()){
            Instance->SetVisibility(true);
            Instance->Activate(true);
        }
        Instance->SetDesiredAge(Age);
    };
    if(bPrime){
        // Metal also needs the first stateless dispatch and sprite draw.
        // Put the small initial plume entirely behind the opaque portrait.
        // Rewind the pooled slots before any gameplay, even on a title skip.
        const auto Back=Stage.u.eye+(Stage.hero.eyes-Stage.u.eye)*120.f;
        for(UNiagaraSystem* System:Effects)Draw(System,Back,.067f);
    }
    for(const auto& Sample:Stage.emitters)Draw(Effects[int32(Sample.kind)],Sample.p,Sample.age);
    for(int32 I=0;I<Pool.Num();I++)if(!Used[I]&&Pool[I]->IsVisible()){
        Pool[I]->SetVisibility(false);
        Pool[I]->DeactivateImmediate();
    }
}
