// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CMessages
{
public:
    static void AddMessage(const char *Label, GxtChar *pText, UInt32 Duration, UInt16 Colour, bool bAddToPrevBriefs);
    static void AddBigMessage(GxtChar *pText, UInt32 Duration, UInt16 Row);
};
