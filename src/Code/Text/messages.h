// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CMessages
{
public:
    static void ReloadPreviousBriefArray();
    static void InsertNumberInString(GxtChar *pOriginalString, Int32 NumberToInsert, Int32 NumberToInsert2, Int32 NumberToInsert3, Int32 NumberToInsert4, Int32 NumberToInsert5, Int32 NumberToInsert6, GxtChar *pNewString);
    static void AddMessage(const char *Label, GxtChar *pText, UInt32 Duration, UInt16 Colour, bool bAddToPrevBriefs);
    static void AddBigMessage(GxtChar *pText, UInt32 Duration, UInt16 Row);
};
