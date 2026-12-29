#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RiftWorld.generated.h"

namespace rift {struct Duel;struct Stage;struct FighterSockets;}
class ACameraActor;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UPointLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class URiftSiteData;

UCLASS()
class ARiftWorld : public AActor
{
    GENERATED_BODY()
public:
    ARiftWorld();
    void Start(APlayerController* OwnerPC);
    const rift::Stage& Frame(const rift::Duel& Duel,float Aspect,
        const rift::FighterSockets& Hero,const rift::FighterSockets& Boss);

    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lights") TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lights") TObjectPtr<UDirectionalLightComponent> Bounce;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lights") TObjectPtr<USkyLightComponent> Sky;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lights") TObjectPtr<UExponentialHeightFogComponent> Haze;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Sky") TObjectPtr<UStaticMeshComponent> Firmament;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Movement") TObjectPtr<UProceduralMeshComponent> Wind;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Movement") TObjectPtr<UProceduralMeshComponent> Magic;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Lights") TArray<TObjectPtr<UPointLightComponent>> Sparks;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Lights",meta=(ClampMin="0.0")) float DayLux=5.1f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Lights",meta=(ClampMin="0.0")) float NightLux=1.55f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Lights",meta=(ClampMin="0.0")) float Halo=0.46f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Lights",meta=(ClampMin="0.0")) float SkyPower=1.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Lights",meta=(ClampMin="0.0")) float ArcEnergy=1.7f;
private:
    UPROPERTY(Transient) TObjectPtr<ACameraActor> Shot;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Cosmos;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Plasma;
    TSharedPtr<rift::Stage> Layout;
    uint64 SkyCaptureAfter=0;
};
