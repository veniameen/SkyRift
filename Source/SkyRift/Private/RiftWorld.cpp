#include "RiftWorld.h"
#include "RiftBaker.h"
#include "RiftFxComponent.h"
#include "RiftSpace.h"
#include "Camera/CameraActor.h"
#include "RenderCounters.h"
#include "Camera/CameraComponent.h"
#include "RiftEnvPerf.h"
#include "RiftEnvQuality.h"
#include "RiftAtelier.h"
#include "RiftEnvWeather.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
void RefreshMesh(UProceduralMeshComponent* Target,const rift::Mesh& M,bool bArc,bool bAir=false)
{
    // These are visual meshes with variable topology. The scene proxy owns
    // a copy of the vertices. Reuse the game-thread buffers and rebuild only
    // the proxy while our cached culling volume still contains the mesh.
    check(IsInGameThread());
    FProcMeshSection* Buffer=Target->GetProcMeshSection(0);
    if(M.i.empty())
    {
        if(Buffer && !Buffer->ProcIndexBuffer.IsEmpty())
        {
            Buffer->ProcIndexBuffer.Reset();
            Buffer->ProcVertexBuffer.Reset();
            Target->MarkRenderStateDirty();
        }
        return;
    }
    FProcMeshSection First;
    FProcMeshSection& Section=Buffer?*Buffer:First;
    Section.bEnableCollision=false;
    Section.ProcVertexBuffer.Reset(int32(M.v.size()));
    FBox Actual(ForceInit);
    for(const auto& V:M.v)
    {
        FProcMeshVertex& Out=Section.ProcVertexBuffer.AddDefaulted_GetRef();
        Out.Position=RiftSpace::Cm(V.p);
        Actual+=Out.Position;
        const float K=RiftSpace::Factor(V.c);
        Out.Color=FLinearColor(V.c.x/K,V.c.y/K,V.c.z/K,V.opacity).ToFColor(false);
        if(bArc)
        {
            Out.Normal=FVector::UpVector;
            Out.UV0=FVector2D(V.n.x,V.n.y);
            Out.UV1=FVector2D(V.n.z,bAir?V.glow:K);
        }
        else
        {
            Out.Normal=RiftSpace::World(V.n).GetSafeNormal(1.e-8,FVector::UpVector);
            Out.Tangent=FProcMeshTangent(RiftSpace::Tangent(Out.Normal),false);
            Out.UV0=FVector2D(V.metal,V.rough);
            Out.UV1=FVector2D(V.glow,K);
        }
    }
    Section.ProcIndexBuffer.Reset(int32(M.i.size()));
    for(size_t I=0;I<M.i.size();I+=3)
    {
        const uint32 A=M.i[I],B=M.i[I+1],C=M.i[I+2];
        const bool Reverse=!bArc&&RiftSpace::Flip(M.v[A],M.v[B],M.v[C]);
        Section.ProcIndexBuffer.Add(A);
        Section.ProcIndexBuffer.Add(Reverse?C:B);
        Section.ProcIndexBuffer.Add(Reverse?B:C);
    }
    // SetProcMeshSection also rebuilds collision data and copies the full
    // section. Use it only on creation and when the culling volume grows.
    if(!Buffer || !Section.SectionLocalBox.IsInsideOrOn(Actual.Min)
               || !Section.SectionLocalBox.IsInsideOrOn(Actual.Max))
    {
        FProcMeshSection Expanded=MoveTemp(Section);
        Expanded.SectionLocalBox+=Actual.ExpandBy(400.);
        Target->SetProcMeshSection(0,Expanded);
    }
    else
    {
        Target->MarkRenderStateDirty();
    }
}
#include "RiftBloom.inl"

rift::V Vec(const FVector4f& P){return {P.X,P.Y,P.Z};}
void Relight(UPointLightComponent* Lamp,const rift::V P,const FLinearColor& Tint,float Power,float Radius)
{
    if(Power<=.002f){if(Lamp->IsVisible())Lamp->SetVisibility(false);return;}
    if(!Lamp->IsVisible())Lamp->SetVisibility(true);
    Lamp->SetWorldLocation(RiftSpace::Cm(P));
    Lamp->SetLightColor(Tint,false);
    Lamp->SetAttenuationRadius(Radius);
    Lamp->SetIntensity(Power);
}
}

ARiftWorld::ARiftWorld()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("CourtOrigin")));
    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Daybreak"));
    Bounce=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MountainFill"));
    Haze=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("MistOverRiver"));
    Sky=CreateDefaultSubobject<USkyLightComponent>(TEXT("CloudLight"));
    Firmament=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArmillarySky"));
    Wind=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BannersCranesWaterDragon"));
    Magic=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LotusRibbonsAndWeaponTrails"));
    USceneComponent* Parts[]={Sun,Bounce,Sky,Haze,Firmament,Wind,Magic};
    for(USceneComponent* Part:Parts)
    {
        Part->SetupAttachment(GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
    }
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Globe(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Globe.Succeeded()) Firmament->SetStaticMesh(Globe.Object);
    Firmament->SetRelativeScale3D(FVector(11000.));
    for(UPrimitiveComponent* Mesh:TArray<UPrimitiveComponent*>{Firmament,Wind,Magic})
    {
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
    }
    Firmament->SetCastShadow(false);
    Magic->SetCastShadow(false);
    // This mesh contains distant waterfalls as well as tiny flying petals.
    Wind->SetCastShadow(false);
    Sun->SetRelativeRotation(FVector(-.77,.48,-.415).Rotation());
    Sun->SetIntensity(DayLux);
    Sun->SetLightColor(FLinearColor(1.f,.82f,.62f),false);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(2.4f);
    Sun->SetLightSourceSoftAngle(.75f);
    Sun->SetDynamicShadowDistanceMovableLight(6800);
    Sun->SetDynamicShadowCascades(4);
    Sun->SetCascadeDistributionExponent(2.3f);
    // Trace short world-space contacts only. Screen-space length on this
    // camera put a broad dirty band across the cheek on a portrait cut.
    Sun->ContactShadowLengthInWS=true;
    Sun->ContactShadowLength=7.5f;
    Sun->ContactShadowCastingIntensity=.49f;
    Sun->ContactShadowNonCastingIntensity=0.f;
    Sun->SetShadowBias(.39f);
    Sun->SetShadowSlopeBias(.55f);
    Bounce->SetRelativeRotation(FVector(.77,-.32,-.64).Rotation());
    Bounce->SetCastShadows(false);
    Bounce->SetIntensity(.95f);
    Bounce->SetLightColor(FLinearColor(.51f,.68f,1.f),false);
    Sky->SetCastShadows(false);
    Sky->SetIntensity(.55f);
    Haze->SetFogDensity(.018f);
    Haze->SetStartDistance(1900.f);
    Haze->SetFogCutoffDistance(475000.f);
    Haze->SetSecondFogDensity(.073f);
    Haze->SetSecondFogHeightFalloff(.36f);
    Haze->SetSecondFogHeightOffset(-2500.f);
    Haze->SetVolumetricFog(true);
    Haze->SetFogHeightFalloff(.022f);
    Haze->SetFogMaxOpacity(.918f);
    Haze->SetFogInscatteringColor(FLinearColor(.45f,.57f,.78f));
    Haze->SetDirectionalInscatteringColor(FLinearColor(.72f,.42f,.17f));
    for(int32 I=0;I<6;++I)
    {
        UPointLightComponent* Light=CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("ReflectedFire%d"),I));
        Light->SetupAttachment(GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetSourceRadius(I>=2?37.f:23.f);
        // The large, saturated bounce should model spill, not a second
        // specular key on hair cards, skin and the opponent's armour.
        Light->SetSpecularScale(I==1?.38f:I==5?.46f:.16f);
        Light->SetVolumetricScatteringIntensity(.17f);
        Light->SetIntensity(0.f);
        Light->SetCastShadows(false);
        Sparks.Add(Light);
    }
}

void ARiftWorld::Start(APlayerController* OwnerPC)
{
    RiftEnvQuality::Apply();
    // Reconfigure the serialized movable sky before its first full capture.
    // The court beyond the duelling ring provides the off-screen radiance.
    // Keep fighters and the portrait cyclorama out of this static probe.
    Sky->SetWorldLocation(FVector(0.,0.,170.));
    Sky->CubemapResolution=256;
    Sky->SkyDistanceThreshold=1250.f;
    Sky->bLowerHemisphereIsBlack=false;
    Sky->MarkRenderStateDirty();
    // JadeCourt serializes six reflected lights. Append the transient
    // bronze source *after* map deserialization, including uncooked play.
    if(Sparks.Num()==6)
    {
        auto* Rim=NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
        Rim->SetupAttachment(GetRootComponent());
        Rim->SetMobility(EComponentMobility::Movable);
        Rim->SetIntensityUnits(ELightUnits::Candelas);
        Rim->SetSourceRadius(24.f);
        Rim->SetSpecularScale(.56f);
        Rim->SetVolumetricScatteringIntensity(0.f);
        Rim->SetIntensity(0.f);
        Rim->SetCastShadows(false);
        Rim->RegisterComponent();
        Sparks.Add(Rim);
    }
    // Both shoulder lights stay local, below the cost of casting shadows
    // or scattering into the fog. The sixth light is serialized in the map.
    Sparks[5]->SetSourceRadius(23.f);
    Sparks[5]->SetVolumetricScatteringIntensity(0.f);
    Haze->SetVolumetricFogDistance(12000.f);
    Haze->SetVolumetricFogExtinctionScale(.39f);
    Haze->SetVolumetricFogAlbedo(FColor(174,184,197));
    Haze->SetVolumetricFogStartDistance(1490.f);
    Haze->SetVolumetricFogNearFadeInDistance(960.f);
    Layout=MakeShared<rift::Stage>();
    URiftEnvWeather* Weather=NewObject<URiftEnvWeather>(this);
    Weather->SetupAttachment(GetRootComponent());
    Weather->SetCastShadow(false);
    Weather->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Weather->SetCanEverAffectNavigation(false);
    Weather->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/Env/M_RiverMist.M_RiverMist")));
    Weather->Viewer=OwnerPC;
    Weather->RegisterComponent();
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        if(!It->ActorHasTag(TEXT("RiftRainstone")))continue;
        Weather->Dais=It->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0);
        break;
    }
    Weather->InitDamage(GetWorld());
    URiftSiteData* Data=LoadObject<URiftSiteData>(nullptr,TEXT("/Game/Rift/DA_Lanterns.DA_Lanterns"));
    if(Data)
    {
        auto& Details=Layout->templeWorld;
        for(auto L:Data->Lamps) Details.lights.push_back({Vec(L),L.W});
        for(int32 I=0;I+1<Data->Cloth.Num();I+=2)
        {
            auto A=Data->Cloth[I],B=Data->Cloth[I+1];
            auto Pole=Vec(A);
            // Offering ribbon and bell follow the enlarged broken arch.
            if(Pole.z>30.f && Pole.z<32.f && A.W<.5f)
            {
                Pole=Pole*rift::V{1.53f,1.53f,1.f}-rift::Y*1.03f;
                A.W*=1.53f;
                B.W*=1.53f;
            }
            Details.silk.push_back({Pole,Vec(B),A.W,B.W,Data->Variants[I/2]});
        }
        for(int32 I=0;I+1<Data->Streams.Num();I+=2)
        {
            auto A=Data->Streams[I],B=Data->Streams[I+1];
            Details.falls.push_back({Vec(A),Vec(B),A.W,B.W});
        }
    }
    else UE_LOG(LogTemp,Error,TEXT("Missing attachment data for JadeCourt"));
    UMaterialInterface* Dome=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/FX/M_FX_Cosmos.M_FX_Cosmos"));
    UMaterialInterface* Arc=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/M_Arc.M_Arc"));
    UMaterialInterface* Jade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/Env/M_Enamel.M_Enamel"));
    if(auto* Fabric=Wind->CreateDynamicMaterialInstance(0,Jade))
        Fabric->SetScalarParameterValue(TEXT("Decode"),1.f); // streamed linear colours vs FBX sRGB
    PopulateBloom(this,Jade);
    if(Dome) Cosmos=Firmament->CreateDynamicMaterialInstance(0,Dome);
    if(Arc) Plasma=Magic->CreateDynamicMaterialInstance(0,Arc);
    auto* Fx=NewObject<URiftFxComponent>(this,NAME_None,RF_Transient);
    Fx->RegisterComponent();
    Fx->Init(OwnerPC);
    Shot=GetWorld()->SpawnActor<ACameraActor>();
    UCameraComponent* Lens=Shot->GetCameraComponent();
    // Two portrait panels, three narrow reflections, a soft bounce below
    // the jaw and paired hair returns for the guardian's close-ups.
    constexpr int32 PanelCount=8;
    for(int32 I=0;I<PanelCount;++I)
    {
        auto* Panel=NewObject<URectLightComponent>(this);
        Panel->SetupAttachment(GetRootComponent());
        Panel->SetMobility(EComponentMobility::Movable);
        Panel->SetIntensityUnits(ELightUnits::Candelas);
        Panel->SetSourceWidth(I?27.f:86.f);
        Panel->SetSourceHeight(I?94.f:79.f);
        Panel->SetCastShadows(false);
        if(I==0){
            Panel->ContactShadowLengthInWS=true;
            Panel->ContactShadowLength=1.6f;
            Panel->ContactShadowCastingIntensity=.19f;
            Panel->SetShadowBias(.33f);
        }
        Panel->SetVolumetricScatteringIntensity(0.f);
        Panel->SetSpecularScale(I?.27f:.72f);
        if(I>=6)
        {
            // The hair receives its rim independently of the face and metal.
            Panel->SetLightingChannels(false,true,false);
            Panel->SetSourceWidth(37.f);
            Panel->SetSourceHeight(83.f);
            Panel->SetSpecularScale(.15f);
        }
        if(I>=2&&I<=4)
        {
            // Sky, amber return and an upper strip on the polished tips.
            Panel->SetLightingChannels(false,false,true);
            Panel->SetSourceWidth(I==2?2.45f:I==3?2.6f:1.55f);
            Panel->SetSourceHeight(I==2?42.f:I==3?33.f:34.f);
            Panel->SetDiffuseScale(0.f);
            Panel->SetSpecularScale(1.f);
        }
        if(I==5)
        {
            Panel->SetSourceWidth(13.f);
            Panel->SetSourceHeight(9.f);
            Panel->SetSpecularScale(0.f);
        }
        Panel->SetAttenuationRadius(I==5?23.f:416.f);
        Panel->SetVisibility(false);
        Panel->RegisterComponent();
        Weather->Panels.Add(Panel);
    }
    Lens->bConstrainAspectRatio=false;
    Lens->PostProcessBlendWeight=1;
    auto& Post=Lens->PostProcessSettings;
    Post.bOverride_AutoExposureMethod=1; Post.AutoExposureMethod=AEM_Manual;
    // Keep the full reflection lobe at the polished lips, fading through
    // the hammered bronze before it reaches the rough skin and silk.
    Post.bOverride_ScreenSpaceReflectionIntensity=1; Post.ScreenSpaceReflectionIntensity=100.f;
    Post.bOverride_ScreenSpaceReflectionQuality=1; Post.ScreenSpaceReflectionQuality=100.f;
    Post.bOverride_ScreenSpaceReflectionMaxRoughness=1; Post.ScreenSpaceReflectionMaxRoughness=.46f;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=1; Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_AutoExposureBias=1; Post.AutoExposureBias=0;
    Post.bOverride_VignetteIntensity=1; Post.VignetteIntensity=.175f;
    Post.bOverride_BloomIntensity=1;
    Post.bOverride_BloomThreshold=1; Post.BloomThreshold=1.02f;
    Post.bOverride_SceneFringeIntensity=1;
    Post.bOverride_ColorSaturation=1; Post.ColorSaturation=FVector4(1,1,1,1.08);
    Post.bOverride_ColorContrast=1; Post.ColorContrast=FVector4(1,1,1,1.055);
    Post.bOverride_ColorGain=1;
    Post.bOverride_ColorGainShadows=1; Post.ColorGainShadows=FVector4(.94,.987,1.056,1.085);
    Post.bOverride_ColorGainHighlights=1; Post.ColorGainHighlights=FVector4(1.028,1.,.959,1.);
    Post.bOverride_FilmGrainIntensity=1; Post.FilmGrainIntensity=0;
    Post.bOverride_MotionBlurAmount=1; Post.MotionBlurAmount=0;
    Post.bOverride_MotionBlurMax=1; Post.MotionBlurMax=1.85f;
    Post.bOverride_MotionBlurTargetFPS=1; Post.MotionBlurTargetFPS=60;
    Post.bOverride_AmbientOcclusionIntensity=1;
    Post.bOverride_AmbientOcclusionRadius=1;
    Post.bOverride_AmbientOcclusionRadiusInWS=1; Post.AmbientOcclusionRadiusInWS=true;
    Post.bOverride_ColorGainMidtones=1;
    Post.bOverride_FilmShoulder=1; Post.FilmShoulder=.296f;
    Post.bOverride_FilmToe=1; Post.FilmToe=.51f;
    Post.bOverride_DepthOfFieldFocalDistance=1;
    Post.bOverride_DepthOfFieldFstop=1;
    Post.bOverride_DepthOfFieldSensorWidth=1; Post.DepthOfFieldSensorWidth=36;
    OwnerPC->SetViewTarget(Shot);
    // On a cold Metal start the new dome material can still be waiting for
    // its PSOs. Capturing an empty sky leaves the court dark for the whole duel.
    SkyCaptureAfter=GFrameCounter+1;
}

const rift::Stage& ARiftWorld::Frame(const rift::Duel& D,float Aspect,
    const rift::FighterSockets& Hero,const rift::FighterSockets& Boss)
{
    auto* Fx=FindComponentByClass<URiftFxComponent>();
    if(Fx)Fx->ReadHands(*Layout);
    Layout->build(D,Aspect,&Hero,&Boss);
    bool bStudy=false,bInkStudy=false,bPearlStudy=false,bLookStudy=false;
    float KeyLevel=1.f,RaiseLight=0.f,Fill=3.1f,KeySide=.92f;
    bool bShadowKey=false;
    float Garnet=0.f;
    float HairLeft=D.phase2?.84f:1.45f,HairRight=D.phase2?.38f:.88f;
    float SoftFill=1.f,KeySpan=1.f;
    bool MirrorKey=false;
    float MantleLight=0.f,ArmourLight=0.f;
#if !UE_BUILD_SHIPPING
    bStudy=RiftAtelier::Active();
    bInkStudy=bStudy&&RiftAtelier::Desk().Now().Look==0;
    bPearlStudy=bStudy&&RiftAtelier::Desk().Now().Look==1;
    bLookStudy=bStudy&&RiftAtelier::Desk().Now().Watch;
    if(bInkStudy||bPearlStudy)ArmourLight=rift::sstep(.76f,1.26f,RiftAtelier::Desk().Now().Width);
    if(bPearlStudy)MantleLight=rift::sstep(.69f,1.26f,RiftAtelier::Desk().Now().Width);
    if(bLookStudy){
        Fill=RiftAtelier::Desk().Now().ReturnCd;
        KeySide=RiftAtelier::Desk().Now().KeySide;
        bShadowKey=RiftAtelier::Desk().Now().ShadowKey;
    }
    const bool bGuardPlate=bStudy&&RiftAtelier::Desk().Now().Rival();
    if(bGuardPlate){
        ArmourLight=rift::sstep(.78f,1.66f,RiftAtelier::Desk().Now().Width);
        const auto& Lamp=RiftAtelier::Desk().Now();
        Garnet=Lamp.Ink-1.f;
        if(Lamp.RimLeft>=0.f){
            HairLeft=Lamp.RimLeft;HairRight=Lamp.RimRight;
            SoftFill=Lamp.SoftFill;KeySpan=Lamp.KeySpan;
        }
        MirrorKey=RiftAtelier::Desk().Now().Look==2&&RiftAtelier::Desk().Now().GuardNeutral&&
            FMath::Abs(RiftAtelier::Desk().Now().Az)<12.f;
    }
    if(bInkStudy||bLookStudy||bGuardPlate){
        KeyLevel=RiftAtelier::Desk().Now().Key;
        RaiseLight=RiftAtelier::Desk().Now().Lift;
    }
    if(bStudy)RiftAtelier::Desk().Compose(*Layout,Hero,Boss,Aspect);
#endif
    const auto& P=Layout->u;
    const auto Eye=RiftSpace::Cm(P.eye);
    // After the second moon the orbital backdrop yields to the court again.
    const float After=rift::sstep(3.55f,4.87f,D.ult());
    // Recover the low end as the last flash fades, before the orbit shot
    // ends. Keep the flash itself and the earlier destruction untouched.
    const float Recovery=rift::sstep(3.48f,4.04f,D.ult());
    // Let the backlit dust linger through the orbit, then settle as the
    // lens tilts down. Keep the final court at the recovered exposure.
    const float DustLight=Recovery*rift::sstep(4.79f,4.23f,D.ult());
    const float Night=P.twilight-.14f*After;
    const float Cut=FMath::Exp(-5.f*FMath::Abs(P.cut-.62f));
    const bool bClose=P.cinematic>1.5f;
    const float Time=D.t;
    const float Hit=FMath::Exp(-11.f*FMath::Max(0.f,Time-D.hitAt));
    const float Guard=FMath::Exp(-9.f*FMath::Max(0.f,Time-D.parryAt));
    const float Wound=FMath::Exp(-11.f*FMath::Max(0.f,Time-D.damageAt));
    const float Lotus=D.revealing()?0.f:FMath::Exp(-3.1f*FMath::Abs(Time-D.lotusAt-.24f));
    const float Blade=rift::sstep(.11f,.27f,D.swing())*rift::sstep(.84f,.47f,D.swing());
    const FQuat Angle=FRotationMatrix::MakeFromXZ(RiftSpace::World(P.forward),RiftSpace::World(P.up)).ToQuat();
    Shot->SetActorLocationAndRotation(Eye,Angle);
    UCameraComponent* Lens=Shot->GetCameraComponent();
    Lens->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(Aspect/P.focal)));
    Lens->SetAspectRatio(Aspect);
    auto& Post=Lens->PostProcessSettings;
    using EShot=rift::Stage::Shot;
    const bool bGaze=Layout->cameraShot==EShot::Gaze;
    const bool bSeal=Layout->cameraShot==EShot::Seal;
    bool bRival=Layout->cameraShot==EShot::Reveal||Layout->cameraShot==EShot::TitleBoss;
#if !UE_BUILD_SHIPPING
    if(bStudy)bRival=RiftAtelier::Desk().Now().Rival();
#endif
    const float DuelMix=D.engaged?rift::sstep(0.f,2.1f,Time-D.engageAt):0.f;
    // Narrow the flare at Break while preserving the following dark plates.
    const float BreakPulse=rift::sstep(.47f,.69f,P.cut)*rift::sstep(1.11f,.71f,P.cut);
    const float Spill=FMath::Max(Guard,FMath::Max(Hit,Wound));
    const float Cast=FMath::Max3(P.warning,Lotus,FMath::Max(P.charge,D.drawStrength()*.85f));
    const float Ambient=FMath::Lerp(1.f,.76f,rift::sat(Cast));
    Post.AutoExposureBias=bClose?(bSeal?-.41f:bGaze?-.38f:-.21f):
        .43f-.27f*DuelMix+.24f*Night+.04f*After-.43f*BreakPulse+.74f*Recovery+.26f*DustLight;
    Post.ColorGainHighlights.W=bClose?1.f:.89f;
    Post.ColorContrast.W=bClose?1.038f:1.065f+.008f*DuelMix-.054f*Night-.035f*Recovery;
    Post.ColorSaturation.W=bClose?1.055f:1.075f+.06f*DuelMix+.069f*Night-.197f*After;
    Post.ColorGainShadows.W=bClose?1.044f:1.062f+.035f*DuelMix+.054f*Night+.095f*Recovery;
    Post.BloomIntensity=Halo*(bClose?.59f:.83f-.35f*BreakPulse-.18f*Spill)+.035f*P.charge;
    const float Landing=D.t-D.landAt;
    const float Fracture=FMath::Max3(Guard,Wound,Hit*(D.heavy?.94f:.48f));
    const float Transient=bClose?0.f:FMath::Max(Fracture,Cut*.83f);
    const float Flush=FMath::Max3(Guard*.32f,Hit*(D.heavy?.24f:.11f),Wound*.23f);
    const float Rut=rift::sstep(.36f,.02f,Landing);
    const float Rush=FMath::Max3(D.dash(),.34f*rift::sstep(3.f,5.6f,D.speed),Blade*.32f);
    // Periphery briefly separates at contact, no persistent RGB split or noise.
    Post.SceneFringeIntensity=1.17f*Transient;
    Post.MotionBlurAmount=(bClose||Layout->cameraCut||D.paused||D.freeze>0)?0.f:.245f*Rush;
    Post.AmbientOcclusionIntensity=bClose?((bRival||bSeal)?.33f:.167f):.71f;
    Post.AmbientOcclusionRadius=bClose?((bRival||bSeal)?6.2f:3.3f):49.f;
    Post.VignetteIntensity=bClose?.235f:.174f+.115f*Transient+.055f*Cast;
    Post.ColorGainMidtones=bClose
        ?(bRival?FVector4(1.038,.947,.996,.981):FVector4(1.014,.971,.987,1.02))
        :FVector4(1.+.055*Hit,1.+.032*Guard,1.+.081*Guard+.037*Night,1.);
    Post.ColorGainShadows.X=bClose?.903f:.881f+.043f*Night;
    Post.ColorGainShadows.Z=bClose?1.09f:1.123f;
    Post.AutoExposureBias-=.275f*Transient+.034f*Rut;
    Post.BloomIntensity+=.124f*Transient+.076f*Cast;
    const auto Flash=P.flash*(bClose?0.f:.58f);
    Post.ColorGain=FVector4(1.+Flash.x,1.+Flash.y,1.+Flash.z,1.);
    Post.DepthOfFieldFocalDistance=bClose?FMath::Max(26.f,100.f*Layout->focusMetres):0.f;
    Post.DepthOfFieldFstop=bGaze?24.f:bSeal?16.f:bRival?7.1f:4.7f;
    // The brow and orbital recesses already carry painted shadow. Avoid
    // doubling it with the wide-radius court AO on a tight rival close-up.
    if(bClose&&bRival){
        Post.AmbientOcclusionIntensity=.164f;
        Post.AmbientOcclusionRadius=3.4f;
        Post.ColorContrast.W=1.034f;
        Post.BloomIntensity+=D.phase2?.215f:.094f;
    }
    if(bStudy)
    {
        Post.DepthOfFieldFstop=19.f;
        Post.AutoExposureBias=bRival?-.495f:-.492f;
        Post.ColorGain=FVector4(.973, .987, 1.052, 1.);
        Post.ColorGainMidtones=FVector4(.987, .984, 1.04, 1.);
        if(bRival){
            Post.ColorGain=FVector4(1.,.992,1.002,1.);
            Post.ColorGainMidtones=FVector4(1.009,.99,1.006,1.);
            Post.ColorGainShadows.Z=1.008f;
            Post.ColorSaturation.W=D.phase2?.903:.878;
            Post.AutoExposureBias=-.554f+.055f*ArmourLight;
            Post.BloomIntensity+=.255f;
            Post.DepthOfFieldFstop=24.f+14.f*ArmourLight;
        }
        if(bInkStudy){
            Post.ColorGainMidtones=FVector4(1.003, .982, .987, 1.);
            Post.ColorSaturation.W=.956;
            Post.AutoExposureBias=-.46f;
            // Include the shoulders in the focus range of the model study.
            Post.DepthOfFieldFstop=56.f;
        }
        if(bPearlStudy){
            Post.ColorGainMidtones=FVector4(.986,1.036,.949,1.);
            Post.ColorSaturation.W=.845;
            Post.DepthOfFieldFstop=48.f;
        }
        if(bLookStudy){
            Post.ColorGainMidtones=FVector4(.979,1.031,.993,1.);
            Post.ColorSaturation.W=.80;
            Post.AutoExposureBias=-.61f;
            Post.ColorGainShadows.W=1.067f;
            Post.AmbientOcclusionIntensity=.26f;
            Post.AmbientOcclusionRadius=3.1f;
            Post.DepthOfFieldFstop=32.f;
        }
    }
    auto* Weather=FindComponentByClass<URiftEnvWeather>();
    if(Weather)
    {
        if(Layout->cameraCut && Weather->Viewer.IsValid() && Weather->Viewer->PlayerCameraManager)
            Weather->Viewer->PlayerCameraManager->SetGameCameraCutThisFrame();
        const auto Ripple=[&](float Age){
            const float X=FMath::Clamp(Age-.062f,0.f,.85f);
            return FMath::Sin(9.4f*X)*FMath::Exp(-3.74f*X)*rift::sstep(.83f,.31f,X);
        };
        Weather->Damage(D.ult(),.31f*Ripple(Time-D.parryAt)+.15f*Ripple(Time-D.hitAt)
            +.15f*Ripple(Time-D.damageAt)+.12f*Ripple(Landing)+.54f*Ripple(Time-D.lotusAt-.45f));
        if(Weather->Dais)
        {
            const auto Axis=rift::unit(rift::cross(D.finalDir,rift::Y));
            const float Scar=rift::sstep(0,.19f,D.ult()-rift::presentation::Court)*(1.f-.95f*rift::sstep(2.62f,4.87f,D.ult()));
            // The broad key on rain-polished slabs competes with the
            // silhouette at midday. Preserve the cobalt return in shade.
            Weather->Dais->SetScalarParameterValue(TEXT("SlateGain"),FMath::Lerp(.34f,.51f,Night));
            Weather->Dais->SetScalarParameterValue(TEXT("WindTime"),P.time);
            Weather->Dais->SetVectorParameterValue(TEXT("Shatter"),FLinearColor(-Axis.z,Axis.x,rift::dot(D.player,Axis),Scar));
        }
        RefreshMesh(Weather,Layout->riverMist,true,true);
        for(int32 I=0;I<Weather->Panels.Num();++I)
        {
            auto* Panel=Weather->Panels[I].Get();
            if(I==0)Panel->SetCastShadows(bShadowKey);
            const bool Metal=I>=2&&I<=4;
            const bool Dark=bStudy?bInkStudy:(!bRival&&(D.ult()<0.f||D.state==rift::State::Title));
            const bool Enabled=bClose&&(!Metal||Dark||bPearlStudy||bRival)&&(I<6||bRival||(I==6&&(bInkStudy||bPearlStudy)))
                &&(I!=5||(Dark&&!bSeal)||bLookStudy||bRival);
            if(Enabled!=Panel->IsVisible()) Panel->SetVisibility(Enabled);
            if(!Enabled) continue;
            const auto Target=bSeal?(Layout->hero.L+Layout->hero.R)*.5f:
                bRival?Layout->boss.eyes:Layout->hero.eyes;
            if(Metal)
            {
                const bool Cool=I==2,Upper=I==4;
                const auto Center=(bRival?Layout->boss.eyes:Layout->hero.eyes)-P.up*(bRival?.181f:.12f);
                float Az=Cool?-135.f:Upper?-109.f:165.f;
                float Alt=Cool?6.f:Upper?32.f:-24.f;
                float Cd=(Cool?2.87f:Upper?10.6f:5.86f)*(1.f+ArmourLight*(Upper?1.26f:.52f));
                if(I==4)Panel->SetSourceWidth(1.55f+ArmourLight*3.1f);
                if(bRival){
                    // Two grazing returns, separated in elevation. Move the
                    // warm strip away from the crown of the pauldron.
                    Az=Cool?-121.f:Upper?-68.f:137.f;
                    Alt=Cool?9.f:Upper?49.f:-7.f;
                }
#if !UE_BUILD_SHIPPING
                if(bInkStudy&&RiftAtelier::Desk().Now().StripCd>=0.f)
                {
                    const auto& Test=RiftAtelier::Desk().Now();
                    Az=Test.StripAz;
                    Alt=Test.StripEl;
                    Cd=Cool?Test.StripCd:0.f;
                }
#endif
                const float A=FMath::DegreesToRadians(Az),E=FMath::DegreesToRadians(Alt);
                const auto Strip=Center+(P.right*FMath::Sin(A)-P.forward*FMath::Cos(A))*(1.39f*FMath::Cos(E))+P.up*(1.39f*FMath::Sin(E));
                Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Strip),RiftSpace::World(Center-Strip).Rotation());
                Panel->SetLightColor(Cool?FLinearColor(.71f,.805f,1.f):
                    Upper?FLinearColor(1.f,.852f,.60f):FLinearColor(1.f,.625f,.205f),false);
                if(bRival)Panel->SetLightColor(Cool?FLinearColor(.61f,.721f,1.f):
                    Upper?FLinearColor(1.f,.722f,.576f):FLinearColor(1.f,.376f,.263f),false);
                Panel->SetIntensity(bRival?Cd*(Upper?.805f:Cool?1.28f:.71f):Cd);
                continue;
            }
            if(I==5)
            {
                if(bRival)
                {
                    const auto Cheek=Target-P.up*.072f;
                    const auto Reflector=Cheek-P.up*.044f-P.forward*.145f+P.right*(MirrorKey?-.075f:.075f);
                    Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Reflector),RiftSpace::World(Cheek-Reflector).Rotation());
                    Panel->SetSourceWidth(14.f);
                    Panel->SetSourceHeight(8.f);
                    Panel->SetSpecularScale(0.f);
                    Panel->SetLightColor(FLinearColor(1.f,.686f,.698f),false);
                    Panel->SetIntensity(.00394f+.00112f*KeyLevel);
                    continue;
                }
                if(bLookStudy)
                {
                    // Soft return from the chest under the lifted chin.
                    // Only the diffuse return fills the crease. A second
                    // specular image here formed a line under the lower lip.
                    const auto Under=Target-P.up*.096f;
                    const auto Reflector=Under+P.right*.055f-P.up*.038f-P.forward*.153f;
                    Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Reflector),RiftSpace::World(Under-Reflector).Rotation());
                    Panel->SetLightColor(FLinearColor(1.f,.813f,.683f),false);
                    Panel->SetSourceWidth(6.7f);
                    Panel->SetSourceHeight(3.2f);
                    Panel->SetSpecularScale(0.f);
                    Panel->SetIntensity(.013f+.0034f*Fill);
                    continue;
                }
                Panel->SetSourceWidth(13.f);
                Panel->SetSourceHeight(9.f);
                Panel->SetSpecularScale(0.f);
                // Reflected diffuse light from the warm shoulder below
                // the dark side of the face. Keep it off the irises.
                const auto Lower=Layout->hero.eyes-P.right*.045f-P.up*.079f;
                const auto Card=Layout->hero.eyes-P.right*.164f-P.up*.161f+P.forward*.021f;
                Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Card),RiftSpace::World(Lower-Card).Rotation());
                Panel->SetLightColor(FLinearColor(1.f,.639f,.658f),false);
                Panel->SetIntensity(.0076f);
                continue;
            }
            if(I>=6)
            {
                if(bRival)
                {
                    // Both luminous edges belong to the moving Groom. A lower
                    // angle on the far side carries the sheen through the temple.
                    const bool Far=I==7;
                    const auto Edge=Target+P.forward*(Far?.068f:.081f)
                        +P.right*(Far?.327f:-.327f)+P.up*(Far?.039f:.064f);
                    Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Edge),RiftSpace::World(Target-Edge).Rotation());
                    // Limit each return to its own temple. A room-sized radius
                    // let the left panel bleach the opposite ear through the head.
                    Panel->SetAttenuationRadius(37.8f);
                    Panel->SetSourceWidth(23.f);
                    Panel->SetLightColor(D.phase2?FLinearColor(1.f,.061f,.245f):FLinearColor(1.f,.048f,.075f),false);
                    Panel->SetIntensity(Far?HairRight:HairLeft);
                    Panel->SetSpecularScale(.078f);
                    continue;
                }
                Panel->SetAttenuationRadius(416.f);
                if(bPearlStudy)
                {
                    // Warm reflected light from the shoulders through the
                    // back layers, with a much paler sky on the far edge.
                    Panel->SetSourceWidth(37.f);
                    Panel->SetSpecularScale(.15f);
                    const auto Rim=Target+P.forward*.34f-P.right*.72f+P.up*.28f;
                    Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Rim),RiftSpace::World(Target-Rim).Rotation());
                    const auto Gold=FLinearColor(1.f,.721f,.398f);
                    const auto SkyRim=FLinearColor(1.f,.834f,.663f);
                    Panel->SetLightColor(bLookStudy?FLinearColor(.914f,.945f,1.f):FMath::Lerp(SkyRim,Gold,MantleLight),false);
                    Panel->SetIntensity(bLookStudy?1.32f:.623f+2.14f*MantleLight);
                    continue;
                }
                const auto Strip=Target+P.forward*(.36f+.31f*ArmourLight)+P.right*(.99f-.43f*ArmourLight)
                    +P.up*(.481f*ArmourLight-.035f);
                Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Strip),RiftSpace::World(Target-Strip).Rotation());
                Panel->SetLightColor(FMath::Lerp(FLinearColor(.935f,.766f,.742f),
                    FLinearColor(.974f,.682f,.586f),ArmourLight),false);
                Panel->SetSourceWidth(37.f+ArmourLight*54.f);
                Panel->SetSpecularScale(.15f-.103f*ArmourLight);
                Panel->SetIntensity(1.23f+4.85f*ArmourLight);
                continue;
            }
            // Keep the key high and lateral as the lens orbits. A narrow
            // strip behind the far temple draws the hairline and epaulette.
            Panel->SetIntensity(I?(bSeal?11.3f:bRival?18.4f:16.f):(bSeal?9.8f:bRival?10.3f:10.4f));
            Panel->SetLightColor(I?(bRival?FLinearColor(1.f,.047f,.077f):
                D.ult()>=0.f?FLinearColor(1.f,.72f,.33f):FLinearColor(.46f,.68f,1.f)):
                bRival?FLinearColor(.88f,.814f,.962f):FLinearColor(1.f,.884f,.838f),false);
            if(bStudy)
            {
                Panel->SetLightColor(I?(bRival?FLinearColor(.86f,.329f,.44f):FLinearColor(.882f,.705f,.73f)):
                    FLinearColor(1.f,.812f,.817f),false);
                Panel->SetIntensity(I?8.3f:6.4f);
            }
            auto Source=Target+P.forward*(I?1.26f:bSeal?-.91f:bStudy?-1.31f:bRival?-.544f:-.63f)
                +P.right*(I?-1.54f:bStudy?.97f:1.49f)+P.up*(I?.61f:.72f);
            if(bPearlStudy){
                // Pearl strands take a cool rim from the sky. A wider field
                // also includes the much warmer radiance of the armour.
                const auto Dusk=I?FLinearColor(.693f,.812f,1.f):FLinearColor(1.f,.936f,.764f);
                const auto Gold=I?FLinearColor(1.f,.769f,.47f):FLinearColor(1.f,.873f,.724f);
                Panel->SetLightColor(FMath::Lerp(Dusk,Gold,MantleLight),false);
                Panel->SetIntensity(I?6.28f+10.67f*MantleLight:7.84f+4.05f*MantleLight);
                if(!I)Source+=P.up*(.27f*MantleLight);
            }
            if(bStudy&&bRival)
            {
                // The front return follows the face around the pedestal.
                const auto Crimson=FLinearColor(1.f,.335f,.565f);
                const auto Cold=FLinearColor(.742f,.684f,.98f);
                const auto Pearl=FLinearColor(1.f,.893f,.807f);
                const auto Warm=FLinearColor(.996f,.707f,.757f);
                const auto SideLight=FMath::Lerp(FLinearColor(.65f,.52f,.629f),Cold,ArmourLight);
                const auto Overhead=FMath::Lerp(Warm,Pearl,FMath::Clamp(-Garnet*1.7f,0.f,1.f));
                const auto Key=FMath::Lerp(Overhead,Crimson,FMath::Clamp(Garnet,0.f,1.f));
                const float Profile=FMath::Max(0.f,Garnet);
                Source=Target+P.forward*(I?-1.21f:-1.08f+.37f*Profile)+
                    P.right*((MirrorKey?-1.f:1.f)*(I?.981f:(-1.237f-.52f*Profile)*KeySpan))+P.up*(I?.116f:.812f+RaiseLight);
                Panel->SetLightColor(I?SideLight:Key,false);
                Panel->SetIntensity((I?(1.21f-.548f*Profile)*SoftFill:6.76f*KeyLevel)*(1.f+.218f*ArmourLight));
            }
            if(bInkStudy){
                // Broad oblique key, soft return near the camera axis.
                Source=Target+P.forward*(I?-1.13f:-1.145f)+P.right*(I?-.96f:1.32f)+P.up*(I?.081f:.296f+RaiseLight);
                Panel->SetLightColor(I?FLinearColor(.565f,.485f,.532f):FLinearColor(1.f,.691f,.68f),false);
                Panel->SetIntensity(I?3.37f:9.66f*KeyLevel);
#if !UE_BUILD_SHIPPING
                // A larger field includes the clavicles. Bring the key
                // slightly higher to illuminate their upper surface.
                const float BodyView=rift::sstep(.77f,1.3f,RiftAtelier::Desk().Now().Width);
                if(!I)Source+=P.up*(.59f*BodyView);
#endif
            }
            if(bLookStudy){
                // Front key with an oblique return, shared by both looks.
                Source=Target+P.forward*(I?-1.61f:-1.26f)+P.right*(I?-.64f:KeySide)+
                    P.up*(I?.19f:.85f+RaiseLight);
                Panel->SetLightColor(I?FLinearColor(.807f,.657f,.452f):FLinearColor(1.f,.929f,.969f),false);
                Panel->SetIntensity(I?Fill:9.75f*KeyLevel);
            }
            Panel->SetWorldLocationAndRotation(RiftSpace::Cm(Source),RiftSpace::World(Target-Source).Rotation());
        }
    }
#if !UE_BUILD_SHIPPING
    if(GFrameCounter % 480==90)
    {
        const auto Resolution=GPixelRenderCounters.GetRenderResolution();
        UE_LOG(LogTemp,Display,TEXT("JadeCourt primary view %dx%d scale %.3f"),
            Resolution.X,Resolution.Y,GPixelRenderCounters.GetResolutionFraction());
    }
#endif
    Firmament->SetWorldLocation(Eye);
    // Cloud decks and orbit share a single sky proxy, even across a camera cut.
    if(Cosmos)
    {
        const FVector Planet=RiftSpace::World(P.planet);
        Cosmos->SetVectorParameterValue(TEXT("Planet"),FLinearColor(Planet.X,Planet.Y,Planet.Z,P.size));
        Cosmos->SetScalarParameterValue(TEXT("Clock"),P.time);
        Cosmos->SetScalarParameterValue(TEXT("Cut"),rift::Stage::skyCut(P.cut));
        Cosmos->SetScalarParameterValue(TEXT("Twilight"),Night);
        const float Radiance=1.f-.52f*rift::sstep(2.98f,4.17f,D.ult())+.14f*Recovery+.36f*DustLight;
        Cosmos->SetScalarParameterValue(TEXT("SkyIntensity"),SkyPower*Radiance);
        if(SkyCaptureAfter && GFrameCounter>SkyCaptureAfter &&
           !Firmament->IsPSOPrecaching() && Firmament->GetSceneProxy())
        {
            Sky->RecaptureSky();
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("Rift court reflection capture side=%d near=%.0f lower=%d ssr=%.0f rough=%.2f"),
                Sky->CubemapResolution,Sky->SkyDistanceThreshold,!Sky->bLowerHemisphereIsBlack,
                Post.ScreenSpaceReflectionIntensity,Post.ScreenSpaceReflectionMaxRoughness);
#endif
            SkyCaptureAfter=0;
        }
#if !UE_BUILD_SHIPPING
        if((bStudy||RiftAtelier::FigureStand()) &&
           RiftAtelier::Desk().Tick%RiftAtelier::Desk().Hold==RiftAtelier::Desk().Hold-2)
            UE_LOG(LogTemp,Display,TEXT("Rift court probe ready=%d"),Sky->GetProcessedSkyTexture()!=nullptr && !SkyCaptureAfter);
#endif
    }
    if(Plasma) Plasma->SetScalarParameterValue(TEXT("Energy"),ArcEnergy);
    const float Portrait=bClose?(bSeal?.29f:.095f):1.f;
    Sun->SetIntensity((FMath::Lerp(DayLux*1.04f,NightLux,Night)+Cut*3.f)*Portrait*Ambient);
    Sun->SetLightColor(FMath::Lerp(FLinearColor(1.f,.755f,.505f),FLinearColor(.495f,.632f,1.f),Night),false);
    Bounce->SetIntensity((1.84f-Night*.69f)*Portrait*Ambient);
    if(bStudy){Sun->SetIntensity(.1f);Bounce->SetIntensity(.43f);}
    Sun->SetSpecularScale(bLookStudy?.09f:1.f);
    Bounce->SetSpecularScale(bLookStudy?.1f:1.f);
    Bounce->SetLightColor(FLinearColor(.61f,.756f,1.f),false);
    Sky->SetIntensity((.87f-Night*.34f+.082f*Recovery)*(bClose?.26f:Ambient));
    Haze->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.31f,.387f,.488f),FLinearColor(.046f,.04f,.084f),Night)*(bClose?.235f:1.f+.17f*Recovery));
    Haze->SetDirectionalInscatteringColor(FLinearColor(.296f,.132f,.052f)*(1.f-.8f*Night)*Portrait);
    Haze->SetStartDistance(1090.f);
    Haze->SetFogDensity(.025f+Night*.038f+.01f*After+.011f*Flush);
    const auto Gold=FLinearColor(1.f,.52f,.16f);
    const auto Cherry=FLinearColor(1.f,.033f,.013f);
    const auto Pearl=FLinearColor(1.f,.74f,.35f);
    const auto Jade=FLinearColor(.18f,.89f,1.f);
    const auto Hand=Layout->hero.R+rift::Y*.23f+D.pf*.29f;
    const auto Crown=Layout->boss.eyes+D.ef*.92f+rift::Y*.17f-P.right*.65f;
    const float Rival=D.ult()>=1.72f?0.f:1.f;
    if(bClose)
    {
        for(int32 I=1;I<Sparks.Num();++I)
            if(Sparks[I]->IsVisible()) Sparks[I]->SetVisibility(false);
        // Light the underside of the jaw from the casting hand. Keep the
        // source outside the head so skin transmission stays controlled.
        const bool bReveal=Layout->cameraShot==EShot::Reveal;
        const auto Origin=bRival?Layout->boss.eyes:Layout->hero.eyes;
        const auto SpillSource=Origin-P.forward*.59f-P.right*.42f-P.up*(bSeal?.65f:bReveal?.47f:.32f);
        const float Intensity=bReveal?.42f+P.warning*1.52f:
            bGaze?.28f+.94f*rift::sstep(.055f,.31f,D.ult()):
            bSeal?.36f+.9f*rift::sstep(.43f,.55f,D.ult()):bRival?.28f:.19f;
        const auto SpillTint=bStudy?FLinearColor(1.f,.82f,.91f):bRival?Cherry:bGaze?Gold:Pearl;
        Relight(Sparks[0],SpillSource,SpillTint,bStudy?.052f*Intensity:Intensity,167.f);
    }
    else
    {
        Relight(Sparks[0],Hand,P.charge>.82f?Gold:Pearl,.37f+4.21f*P.charge+2.75f*Blade+2.31f*D.drawStrength(),335.f);
        const auto CrownTint=FMath::Lerp(FLinearColor(1.f,.74f,.57f),Cherry,.94f*P.warning);
        Relight(Sparks[1],Crown,CrownTint,(3.21f+P.warning*4.84f)*Rival,314.f);
        Relight(Sparks[2],D.enemy+rift::Y*1.16f+D.ef*.68f,Pearl,(D.heavy?10.6f:6.42f)*Hit,442.f);
        Relight(Sparks[3],D.player+rift::Y*1.39f+D.pf*.64f,Guard>Wound?Jade:Cherry,9.34f*Guard+5.33f*Wound,446.f);
        Relight(Sparks[4],D.lotus+rift::Y*.51f,Gold,8.2f*Lotus,534.f);
        // Use the two existing local sources as opposing edge lights.
        // A camera-relative heading keeps them behind the shoulders during
        // a free orbit. The radii stay above the paving under each fighter.
        const auto Behind=rift::unit(rift::flat(P.forward));
        const auto Silver=D.player+rift::Y*1.94f+Behind*.48f-P.right*.98f;
        const auto Bronze=D.enemy+rift::Y*2.14f+Behind*.53f+P.right*.95f;
        Relight(Sparks[5],Silver,FMath::Lerp(FLinearColor(.59f,.86f,1.f),Gold,Cast),18.6f+5.7f*Night-7.1f*Recovery,238.f);
        Relight(Sparks[6],Bronze,FLinearColor(1.f,.32f,.15f),(21.2f+8.1f*Night)*Rival,253.f);
    }
    // The persistent burst ledger includes contact, parry and release cues.
    // Reconstruct from its timestamps so replay seeks and hit-stop are lossless.
    if(Fx){
        const bool bPrime=Layout->cameraShot==EShot::TitleHero && D.clock<.19f;
        Fx->Present(*Layout,bPrime);
        if(bPrime)
        {
            // Submit the same vertex factory and material states on the
            // title. A zero-area triangle covers no pixels, even on a cut.
            rift::Mesh Warm;
            Warm.v.assign(3,rift::Vert{Layout->hero.eyes,rift::Y,{}});
            Warm.tri(0,1,2);
            for(auto* Component:{Fx->Silk.Get(),Fx->Lens.Get(),Fx->Mantle.Get(),Fx->Debris.Get()})
                RefreshMesh(Component,Warm,false);
        }
        else
        {
            RefreshMesh(Fx->Silk,Layout->silk,false);
            RefreshMesh(Fx->Lens,Layout->airLens,false);
            RefreshMesh(Fx->Mantle,Layout->mantle,false);
            RefreshMesh(Fx->Debris,Layout->debris,false);
        }
    }
    RefreshMesh(Wind,Layout->body,false);
    RefreshMesh(Magic,Layout->fx,true);
#if !UE_BUILD_SHIPPING
    RiftEnvPerf::Sample(D,*Layout);
#endif
    return *Layout;
}
