#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "RiftEnvWeather.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class URectLightComponent;

// Per-world weather state. Neither the material clock nor the camera owner
// survives a level change. Keep the two separate from the additive FX pass.
UCLASS(Transient)
class URiftEnvWeather final : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Dais;
    UPROPERTY(Transient) TArray<TObjectPtr<URectLightComponent>> Panels;
    UPROPERTY(Transient) TWeakObjectPtr<APlayerController> Viewer;

    void InitDamage(UWorld* LevelWorld);
    void Damage(float FinisherAge,float Pressure);

private:
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Lanterns;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Orchard;
    UPROPERTY(Transient) TArray<TWeakObjectPtr<UPointLightComponent>> Votives;
    float LastDamageAge=-1.f;
    float LastWind=-1.f;
};
