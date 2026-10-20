#pragma once

#include "../../os/mbr/ostypes.h"

typedef struct RwRGBAReal RwRGBAReal;

struct RwRGBAReal
{
    RwReal red;
    RwReal green;
    RwReal blue;
    RwReal alpha;
};

typedef struct RwRGBA RwRGBA;

struct RwRGBA_Base
{
    union
    {
        struct
        {
            RwUInt8 red;
            RwUInt8 green;
            RwUInt8 blue;
            RwUInt8 alpha;
        };
        RwUInt8 col[4];
    };
};

struct RwRGBA : public RwRGBA_Base
{
    RwRGBA() {}
};

// functions (defined in bacolor.cpp)
void *_rwColorOpen(void *instance, RwInt32 offset, RwInt32 size);

void *_rwColorClose(void *instance, RwInt32 offset, RwInt32 size);

// RenderWare's packed-colour macro (not in the DWARF)
#define RWRGBALONG(r, g, b, a) ((RwUInt32)(((a) << 24) | ((r) << 16) | ((g) << 8) | (b)))
