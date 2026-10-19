// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAnimBlendAssociation;

// Defined in RpAnimBlendClump.cpp; which header declares it isn't in the DWARF (this one, unconfirmed)
CAnimBlendAssociation *RpAnimBlendClumpGetAssociation(RpClump *pClump, uint32 animId);
CAnimBlendAssociation *RpAnimBlendClumpGetFirstAssociation(RpClump *pClump, uint32 flag);
