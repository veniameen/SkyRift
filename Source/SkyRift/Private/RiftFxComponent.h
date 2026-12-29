#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RiftFxComponent.generated.h"

class UProceduralMeshComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class UMaterialInstanceDynamic;
namespace rift { struct Stage; }
struct FRiftFxReview;

// The world owns a single effect director. No Niagara component is spawned from
// input or advanced by real time. All layer ages come from the current Stage.
UCLASS(Transient)
class URiftFxComponent final : public UActorComponent
{
    GENERATED_BODY()
public:
    void Init(APlayerController* OwnerPC);
    void ReadHands(rift::Stage& Stage) const;
    void Present(const rift::Stage& Stage, bool bPrime);

    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Silk;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Lens;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Mantle;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Debris;
private:
    UPROPERTY(Transient) TObjectPtr<APlayerController> Player;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraSystem>> Effects;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraComponent>> Pool;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Animated;
#if !UE_BUILD_SHIPPING
    TSharedPtr<FRiftFxReview> Review;
#endif
};
