#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "RiftFighterChains.generated.h"

/** A skeletal costume or hair piece attached at identity to the fighter's body. */
UCLASS(Transient)
class URiftFighterChains : public UAnimInstance
{
    GENERATED_BODY()
public:
    // Use the presentation clock for replay. Zero rate holds the particles through pause.
    void SetMotionRate(float Rate, float FrameSeconds = -1.f)
    {
        MotionRate = FMath::Clamp(Rate, 0.f, 1.f);
        ExplicitDelta = FrameSeconds;
    }
    // The projected groom follows the head. Hair cards instead share this mesh's tail bones.
    void SetFaceBoundHair(bool bEnabled, float Clock = 0.f)
    {
        bFaceBoundHair = bEnabled;
        ReviewClock = Clock;
    }
    void SetFit(bool Tailored,bool Guard,bool Ascended,int32 Frame)
    {
        bTailored=Tailored; bGuardFit=Guard; bAscended=Ascended; AuditFrame=Frame;
    }
    void SetPressure(float Alpha) { Pressure = FMath::Clamp(Alpha,0.f,1.5f); }

    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
    friend struct FRiftChainsProxy;
    float MotionRate = 1.f;
    float ExplicitDelta = -1.f;
    bool bFaceBoundHair = false;
    float ReviewClock = 0.f;
    float Pressure = 0.f;
    bool bTailored=false, bGuardFit=false, bAscended=false;
    int32 AuditFrame=-1;
};
