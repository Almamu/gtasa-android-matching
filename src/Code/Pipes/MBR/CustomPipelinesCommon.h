#pragma once

#include "../../Core/dma.h"
#include "../../../RWMBR/SDK/world/bamateri.h"

// the pass configuration is kept in the material's specular surface property
inline uint32 CARFX_GET_PASS_CFG(RpMaterial *pMAT)
{
    uint32 passMask = *(uint32 *)&pMAT->surfaceProps.specular;
    return passMask;
}

inline void CARFX_SET_PASS_CFG(RpMaterial *pMAT, uint32 passMask)
{
    *(uint32 *)&pMAT->surfaceProps.specular = passMask;
}

inline uint32 CBMATFX_GET_PASS_CFG(RpMaterial *pMAT)
{
    uint32 passMask = *(uint32 *)&pMAT->surfaceProps.specular;
    return passMask;
}

inline void CBMATFX_SET_PASS_CFG(RpMaterial *pMAT, uint32 passMask)
{
    *(uint32 *)&pMAT->surfaceProps.specular = passMask;
}
