// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CVector;

class CGrassRenderer
{
public:
    static bool Initialise();
    static void Shutdown();
    static void SetGlobalCameraPos(const CVector &camPos);
    static void SetGlobalWindBending(float bending);
    static void SetCurrentScanCode(uint16 currScanCode);
};
