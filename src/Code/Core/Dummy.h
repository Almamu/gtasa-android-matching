// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>
#include "Entity.h"

class CDummy : public CEntity
{
public:
    CDummy();
    virtual ~CDummy();  // vtable 0
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
};
