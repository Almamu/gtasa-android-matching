// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/world/baclump.h"
#include "../../RWMBR/SDK/include/mbr/rtquat.h"

struct RpHAnimBlendInterpFrame
{
    RtQuat q;
    RwV3d t;
};

class CAnimBlendAssociation;

// Defined in RpAnimBlendClump.cpp; which header declares it isn't in the DWARF (this one, unconfirmed)
CAnimBlendAssociation *RpAnimBlendClumpGetAssociation(RpClump *pClump, uint32 animId);
void RpAnimBlendClumpInit(RpClump *pClump);

// Defined in RpAnimBlend.cpp; that this header declares it is unconfirmed
extern RwInt32 ClumpOffset;
CAnimBlendAssociation *RpAnimBlendClumpGetFirstAssociation(RpClump *pClump, uint32 flag);
