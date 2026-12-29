#pragma once

#include "Templates/UniquePtr.h"

class UWorld;
namespace rift { struct Duel; }

class FRiftSound final
{
public:
    FRiftSound();
    ~FRiftSound();
    // Call once after each Duel::step so the cue list is consumed before it is cleared.
    void Update(UWorld* World, const rift::Duel& D);
    void Stop();
private:
    struct FNative;
    TUniquePtr<FNative> Native;
};
