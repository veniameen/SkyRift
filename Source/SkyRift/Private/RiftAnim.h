#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "RiftAnimPlan.h"
#include "RiftAnim.generated.h"

class UAnimSequence;

UCLASS(Transient)
class URiftAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    void Sync(const rift::Duel& State, bool bOpponent, bool bReset);
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

    rift::anim::Plan Input;
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Sequences;
};
