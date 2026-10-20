// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../RWMBR/SDK/world/baclump.h"
#include "../../RWMBR/SDK/plugin/hanim/rphanim.h"
#include "../../RWMBR/SDK/src/baframe.h"

// Defined in handy.cpp; that this header declares it is unconfirmed
RpHAnimHierarchy *GetAnimHierarchyFromSkinClump(RpClump *pClump);
RpAtomic *GetFirstAtomic(RpClump *pClump);

inline void DESTROYATOMIC(RpAtomic *pAtomic)
{
    RwFrame *pFrame = RpAtomicGetFrame(pAtomic);
    if (pFrame)
    {
        RpAtomicSetFrame(pAtomic, NULL);
        RwFrameDestroy(pFrame);
    }
    RpAtomicDestroy(pAtomic);
}
