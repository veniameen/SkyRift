#pragma once

#if !UE_BUILD_SHIPPING
#include "SkyDuel.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

// Inject only into this controller. Observe the same read-only duel as the HUD,
// one completed tick at a time, with no replay or fixed frame-rate assumption.
struct FRiftInternalCheck
{
    enum class EStep
    {
        Title, Start, Walk, RiseJump, TouchDown, Ascend, Land, Lock, Turn, Aim, Draw, Miss,
        Pause, Frozen, Resume, Retry, Done
    };
    EStep Step = EStep::Title;
    float Age = 0.f;
    float StartZ = 0.f;
    float PauseTime = 0.f;
    float PauseClock = 0.f;
    int32 FrozenFrames = 0;

    void Drive(APlayerController& PC, const rift::Duel& D, float DeltaSeconds)
    {
        if (Step == EStep::Done) return;
        Age += DeltaSeconds;
        auto Fail = [&](const TCHAR* Reason)
        {
            UE_LOG(LogTemp, Display, TEXT("Rift internal FAIL %s step=%d age=%.3f t=%.3f paused=%d y=%.3f z=%.3f locked=%d err=%.3f fired=%d misses=%d"),
                Reason, int32(Step), Age, D.t, int32(D.paused), D.player.y, D.player.z,
                int32(D.locked), D.targetError(), D.fired, D.misses);
            Step = EStep::Done;
            FPlatformMisc::RequestExit(false, TEXT("Rift internal check failed"));
        };
        if (Age > 30.f) return Fail(TEXT("timeout"));
        if (DeltaSeconds <= 0.f) return;

        auto Key = [&](const FKey& K, EInputEvent Event)
        {
            FInputKeyEventArgs Args = FInputKeyEventArgs::CreateSimulated(K, Event, Event == IE_Pressed ? 1.f : 0.f);
            Args.DeltaTime = DeltaSeconds;
            PC.InputKey(Args);
        };
        auto Tap = [&](const FKey& K)
        {
            Key(K, IE_Pressed);
            Key(K, IE_Released);
        };
        auto Advance = [&](EStep Next)
        {
            Step = Next;
            Age = 0.f;
        };

        switch (Step)
        {
        case EStep::Title:
            if (!PC.GetHUD() || D.clock < .25f) break;
            if (D.state != rift::State::Title) return Fail(TEXT("expected title"));
            UE_LOG(LogTemp, Display, TEXT("Rift internal title clock=%.3f"), D.clock);
            Tap(EKeys::Enter);
            Advance(EStep::Start);
            break;
        case EStep::Start:
            if (D.state != rift::State::Fight || D.paused || D.t <= 0.f) break;
            StartZ = D.player.z;
            UE_LOG(LogTemp, Display, TEXT("Rift internal Enter fight t=%.3f z=%.3f"), D.t, StartZ);
            Key(EKeys::W, IE_Pressed);
            Advance(EStep::Walk);
            break;
        case EStep::Walk:
            if (StartZ - D.player.z < .8f) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal W forward=%.3f"), StartZ - D.player.z);
            Key(EKeys::W, IE_Released);
            Key(EKeys::SpaceBar, IE_Pressed);
            Advance(EStep::RiseJump);
            break;
        case EStep::RiseJump:
            if(!D.jumping || D.player.y<1.14f)break;
            if(D.airborne)return Fail(TEXT("jump toggled flight"));
            UE_LOG(LogTemp, Display, TEXT("Rift internal jump apex y=%.3f"), D.player.y);
            Key(EKeys::SpaceBar, IE_Released);
            Advance(EStep::TouchDown);
            break;
        case EStep::TouchDown:
            if(D.jumping || D.player.y>0 || D.landAt<0)break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal landed y=%.3f"), D.player.y);
            Tap(EKeys::F);
            Advance(EStep::Ascend);
            break;
        case EStep::Ascend:
            if (!D.airborne || D.player.y < 1.6f || PC.IsInputKeyDown(EKeys::W)) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal F airborne y=%.3f"), D.player.y);
            Tap(EKeys::F);
            Advance(EStep::Land);
            break;
        case EStep::Land:
            if (D.airborne || D.player.y > 0.f) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal F grounded y=%.3f"), D.player.y);
            Tap(EKeys::Tab);
            Advance(EStep::Lock);
            break;
        case EStep::Lock:
            if (!D.locked || !D.lined() || Age < .2f) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal Tab locked err=%.3f"), D.targetError());
            Key(EKeys::Right, IE_Pressed);
            Advance(EStep::Turn);
            break;
        case EStep::Turn:
            if (D.locked || D.yaw < .45f || D.targetError() < 4.f) break;
            Key(EKeys::Right, IE_Released);
            Advance(EStep::Aim);
            break;
        case EStep::Aim:
            if (PC.IsInputKeyDown(EKeys::Right) || Age < .12f) break;
            if (D.locked || D.targetError() < 4.f) return Fail(TEXT("aim recentered"));
            UE_LOG(LogTemp, Display, TEXT("Rift internal Right unlocked yaw=%.3f err=%.3f"), D.yaw, D.targetError());
            Key(EKeys::LeftMouseButton, IE_Pressed);
            Advance(EStep::Draw);
            break;
        case EStep::Draw:
            if (!D.charging || D.t - D.holdAt < .06f) break;
            Key(EKeys::LeftMouseButton, IE_Released);
            Advance(EStep::Miss);
            break;
        case EStep::Miss:
            if (D.hits || D.seal != 100.f || D.fired > 1) return Fail(TEXT("unexpected shot result"));
            if (D.fired != 1 || D.misses != 1 || !D.darts.empty()) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal LMB fired=%d misses=%d hits=%d seal=%.1f"), D.fired, D.misses, D.hits, D.seal);
            PauseTime = D.t;
            PauseClock = D.clock;
            Tap(EKeys::P);
            Advance(EStep::Pause);
            break;
        case EStep::Pause:
            if (!D.paused) return Fail(TEXT("P did not pause"));
            Advance(EStep::Frozen);
            break;
        case EStep::Frozen:
            if (!D.paused || D.t != PauseTime || D.clock != PauseClock) return Fail(TEXT("pause advanced"));
            ++FrozenFrames;
            if (Age < .35f || FrozenFrames < 3) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal P frozen t=%.3f for %.3fs frames=%d"), D.t, Age, FrozenFrames);
            Tap(EKeys::P);
            Advance(EStep::Resume);
            break;
        case EStep::Resume:
            if (D.paused || D.t < PauseTime + .15f || D.clock <= PauseClock) break;
            UE_LOG(LogTemp, Display, TEXT("Rift internal P resumed t=%.3f"), D.t);
            Tap(EKeys::R);
            Advance(EStep::Retry);
            break;
        case EStep::Retry:
            if (D.state != rift::State::Fight || D.paused || D.engaged || D.t >= PauseTime ||
                D.fired || D.misses || D.hp != 100.f || D.seal != 100.f || D.player.z != StartZ)
                return Fail(TEXT("R failed to reset fight"));
            UE_LOG(LogTemp, Display, TEXT("Rift internal PASS R reset t=%.3f z=%.3f fired=%d hp=%.1f"), D.t, D.player.z, D.fired, D.hp);
            Advance(EStep::Done);
            FPlatformMisc::RequestExit(false, TEXT("Rift internal check complete"));
            break;
        case EStep::Done:
            break;
        }
    }
};
#endif
