// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CPickups
{
public:
    static bool Save();
    static bool GivePlayerGoodiesWithPickUpMI(UInt16 MI, Int32 Player);
    static bool Load();
    static void RemovePickupObjects();
};
