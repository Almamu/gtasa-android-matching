// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CGarages
{
public:
    static bool IsModelIndexADoor(Int32 MI);
    static char MessageIDString[8];
    static bool Save();
    static bool Load();
};
