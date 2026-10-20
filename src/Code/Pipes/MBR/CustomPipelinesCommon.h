#pragma once

#include "../../Core/dma.h"
#include "../../../RWMBR/SDK/world/bamateri.h"

uint32 CARFX_GET_PASS_CFG(RpMaterial *pMAT);

void CARFX_SET_PASS_CFG(RpMaterial *pMAT, uint32 passMask);

// the pass configuration is kept in the material's specular surface property
inline uint32 CBMATFX_GET_PASS_CFG(RpMaterial *pMAT)
{
    uint32 passMask = *(uint32 *)&pMAT->surfaceProps.specular;
    return passMask;
}

inline void CBMATFX_SET_PASS_CFG(RpMaterial *pMAT, uint32 passMask)
{
    *(uint32 *)&pMAT->surfaceProps.specular = passMask;
}
