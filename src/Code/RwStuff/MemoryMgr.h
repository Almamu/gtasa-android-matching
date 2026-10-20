// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>

class CMemoryMgr
{
public:
    static void *Malloc(size_t size);
    static void *Calloc(size_t numObj, size_t sizeObj);
    static void *Realloc(void *pMem, size_t size);
    static void Free(void *pMem);
    static void Shutdown();
};
