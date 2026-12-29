#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "RiftFighterFace.generated.h"

namespace rift { struct Duel; }
struct FRiftFacePerformance;
struct FRiftRegalia;

/** Face copies its parent body, then the mesh's post-process AnimBP solves the DNA. */
UCLASS(Transient)
class URiftFighterFace : public UAnimInstance
{
    GENERATED_BODY()
public:
    // Game thread. Target the opponent's evaluated eye centre in world centimetres.
    void Sync(const rift::Duel& State, bool bOpponent, bool bReset = false,
              const FVector* TargetWorld = nullptr, float BreathPhase = -1.f);
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
    friend class ASkyRiftFighter;
    friend struct FRiftFaceProxy;
    TSharedPtr<FRiftRegalia> Regalia;
    TSharedPtr<FRiftFacePerformance> Performance;
};
