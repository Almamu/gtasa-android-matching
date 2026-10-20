// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class C_PcSave
{
    int ErrorCode;
public:
    // inline: the original has no out-of-line copy and PcSaveHelper no static initialiser (body unconfirmed)
    C_PcSave()
        : ErrorCode(0)
    {
    }
    Int8 SaveSlot(int8 SlotNum, bool QuickSave);
    void PopulateSlotInfo();
    bool DeleteSlot(int8 SlotNumber);
    static void SetSaveDirectory(const char *pDirName);
    // inline (PCSave.h:49 and 50 in the line table of their users)
    int GetErrorCode() { return ErrorCode; }
    void SetErrorCode(int err) { ErrorCode = err; }
    void GenerateGameFilename(int SlotIndex, char *pString);
};

// defined in PCSave.cpp
extern C_PcSave PcSaveHelper;
extern char DefaultPCSaveFileName[260];
extern char MarketingPCSaveFileName[260];
