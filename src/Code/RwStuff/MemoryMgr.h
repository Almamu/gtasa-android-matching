// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>

class CMemoryMgr
{
public:
    static void *Malloc(size_t size);
    static void Free(void *pMem);
};
