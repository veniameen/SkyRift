#include "RiftEnvWeather.h"
#include "RiftPresentation.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

void URiftEnvWeather::InitDamage(UWorld* LevelWorld)
{
    // The tints for all the lanterns and windows are baked into the same
    // mesh sections as the buildings. Share a single material instance.
    // Wind and water use their own M_Enamel instance and remain unaffected.
    auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/Env/M_Enamel.M_Enamel"));
    auto* Boughs=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rift/Env/M_StormBoughs.M_StormBoughs"));
    if(Enamel) Lanterns=UMaterialInstanceDynamic::Create(Enamel,this);
    for(TActorIterator<AStaticMeshActor> It(LevelWorld);It;++It)
    {
        auto* Mesh=It->GetStaticMeshComponent();
        if(!Mesh || !Mesh->GetStaticMesh()) continue;
        if(Lanterns && Mesh->GetMaterial(0)==Enamel)
            Mesh->SetMaterial(0,Lanterns);
        else if(Boughs && Mesh->GetStaticMesh()->GetFName()==TEXT("SM_Orchard"))
        {
            Orchard=Mesh->CreateDynamicMaterialInstance(0,Boughs);
            Mesh->SetEvaluateWorldPositionOffset(true);
        }
    }

    // Only the eight lights on the processional stair from env/court.py.
    // The spell lights are separate components owned by ARiftWorld.
    for(TActorIterator<APointLight> It(LevelWorld);It;++It)
    {
        auto* Light=It->FindComponentByClass<UPointLightComponent>();
        if(!Light || !Light->IsVisible())continue;
        FVector P=Light->GetComponentLocation();
        P.Y=FMath::Abs(P.Y);
        for(int32 I=0;I<4;++I)
        {
            const FVector Stair(2130+402*I,I?827:635,309+131*I);
            if(P.Equals(Stair,1.)) Votives.Add(Light);
        }
    }
}

void URiftEnvWeather::Damage(float FinisherAge,float Pressure)
{
    // Derived from duel time. A pause holds the bent silhouettes, a seek
    // rebuilds the same pressure front, a retry restores the original court.
    const float Age=FMath::Clamp(FinisherAge-rift::presentation::Court,0.f,2.1f);
    // Keep bending independent of permanent damage and clock it from combat,
    // so the orchard leans in the wake of a heavy blow, even before the cut.
    if(Age==LastDamageAge && FMath::Abs(Pressure-LastWind)<.001f) return;
    const bool bBendOnly=Age==LastDamageAge;
    LastWind=Pressure;
    LastDamageAge=Age;
    const float Ruin=FMath::SmoothStep(.035f,.255f,Age);
    const float Bend=FMath::SmoothStep(.017f,.27f,Age)*
        (.76f+.24f*FMath::Cos(10.f*(Age-.27f))*FMath::Exp(-2.2f*FMath::Max(0.f,Age-.27f)));
    if(Orchard)
    {
        Orchard->SetScalarParameterValue(TEXT("Bend"),FMath::Clamp(Bend+Pressure*(1.f-Ruin),0.f,1.f));
        if(bBendOnly)return;
        Orchard->SetScalarParameterValue(TEXT("Ruin"),Ruin);
    }
    if(Lanterns) Lanterns->SetScalarParameterValue(TEXT("Ruin"),Ruin);
    if(Dais) Dais->SetScalarParameterValue(TEXT("Ruin"),Ruin);
    for(const auto& Light:Votives)
    {
        if(!Light.IsValid())continue;
        const bool bLit=Age<(Light->GetComponentLocation().X-1600.)*.000107;
        if(Light->IsVisible()!=bLit) Light->SetVisibility(bLit);
    }
}
