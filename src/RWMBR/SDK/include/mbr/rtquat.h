// RenderWare quaternions. Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../os/mbr/ostypes.h"
#include "../../src/plcore/batypes.h"

typedef struct RtQuat RtQuat;
struct RtQuat
{
    RwV3d imag;
    RwReal real;
};
