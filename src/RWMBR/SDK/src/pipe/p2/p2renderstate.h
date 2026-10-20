#pragma once

#include "../../../os/mbr/ostypes.h"
#include "../../baraster.h"
#include "../../plcore/bacolor.h"
#include "../../plcore/baimmedi.h"

enum RxRenderStateFlag
{
    rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE = 1,
    rxRENDERSTATEFLAG_ZTESTENABLE,
    rxRENDERSTATEFLAG_ZWRITEENABLE = 4,
    rxRENDERSTATEFLAG_VERTEXALPHAENABLE = 8,
    rxRENDERSTATEFLAG_FOGENABLE = 16,
    rxRENDERSTATEFLAGFORCEENUMSIZEINT = 2147483647,
};

typedef struct RxRenderStateVector RxRenderStateVector;

struct RxRenderStateVector
{
    RwUInt32 Flags;
    RwShadeMode ShadeMode;
    RwBlendFunction SrcBlend;
    RwBlendFunction DestBlend;
    RwRaster *TextureRaster;
    RwTextureAddressMode AddressModeU;
    RwTextureAddressMode AddressModeV;
    RwTextureFilterMode FilterMode;
    RwRGBA BorderColor;
    RwFogType FogType;
    RwRGBA FogColor;
};
