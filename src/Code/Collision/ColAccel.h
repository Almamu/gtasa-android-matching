// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Buildings/IplStore.h"
#include "../Core/Endianness.h"

class CColAccel
{
public:
    static bool isCacheLoading();
    static void setIplDef(int32 index, IplDef rect);
    static IplDef getIplDef(int32 index);
};
