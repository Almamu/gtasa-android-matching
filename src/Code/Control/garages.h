// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CGarages
{
public:
    static void TriggerMessage(char *pMessageID, Int16 NumberInString, UInt16 Duration, Int16 NumberInString2);
    static bool IsModelIndexADoor(Int32 MI);
    static char MessageIDString[8];
    static bool Save();
    static bool Load();
};
