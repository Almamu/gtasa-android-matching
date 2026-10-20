// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CVector;

class CEntryExitManager
{
public:
    static int32 ms_exitEnterState;
    static bool Save();
    static bool Load();
    static void GetPositionRelativeToOutsideWorld(CVector &posn);
    static int32 GetEnterState() { return ms_exitEnterState; }
};
