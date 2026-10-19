// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CTxdStore
{
public:
    static void RemoveTxdSlot(int32 index);
    static int32 FindTxdSlot(const char *pName);
};
