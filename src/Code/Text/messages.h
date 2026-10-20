// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CMessages
{
public:
    static void ReloadPreviousBriefArray();
    static UInt16 GetGxtStringLength(GxtChar *pString);
    static void GxtStringCopy(GxtChar *pDest, GxtChar *pSrc, UInt16 MaxLength);
    static Bool8 GxtStringCompare(GxtChar *pString1, GxtChar *pString2, UInt16 NumOfCharsToCompare);
    static void InsertNumberInString(GxtChar *pOriginalString, Int32 NumberToInsert, Int32 NumberToInsert2,
                                     Int32 NumberToInsert3, Int32 NumberToInsert4, Int32 NumberToInsert5,
                                     Int32 NumberToInsert6, GxtChar *pNewString);
    static void AddMessage(const char *Label, GxtChar *pText, UInt32 Duration, UInt16 Colour, bool bAddToPrevBriefs);
    static void AddBigMessage(GxtChar *pText, UInt32 Duration, UInt16 Row);
    static void AddToPreviousBriefArray(const char *Label, GxtChar *pText, Int32 NumToInsert, Int32 NumToInsert2,
                                        Int32 NumToInsert3, Int32 NumToInsert4, Int32 NumToInsert5, Int32 NumToInsert6,
                                        GxtChar *pShortText);
};
