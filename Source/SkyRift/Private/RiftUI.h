#pragma once

#include "Templates/UniquePtr.h"

class AHUD;
class UCanvas;
namespace rift { struct Duel; }

class FRiftUI final
{
public:
    FRiftUI();
    ~FRiftUI();
    void Draw(AHUD* HUD, UCanvas* Canvas, const rift::Duel& D, const char* LabelsRoot);
private:
    struct FNative;
    TUniquePtr<FNative> Native;
};
