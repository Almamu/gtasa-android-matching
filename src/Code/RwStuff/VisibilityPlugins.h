// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../RWMBR/SDK/world/baclump.h"

class CVisibilityPlugins
{
public:
    typedef void (*RenderFunction)(void *, float);
    struct AlphaObjectInfo
    {
        void *pObj;
        CVisibilityPlugins::RenderFunction RenderFn;
        float dist;
    };
    static void SetupVehicleVariables(RpClump *pClump);
    static RpAtomic *RenderVehicleReallyLowDetailCB(RpAtomic *pAtomic);
    static void SetClumpAlpha(RpClump *pClump, int alpha);
};
