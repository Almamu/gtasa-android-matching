// RenderWare base types. Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../os/mbr/ostypes.h"

typedef struct RwV2d RwV2d;
struct RwV2d
{
    RwReal x;
    RwReal y;
};

typedef struct RwV3d RwV3d;
struct RwV3d
{
    RwReal x;
    RwReal y;
    RwReal z;
};
