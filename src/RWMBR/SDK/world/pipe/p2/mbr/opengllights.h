// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../../../os/mbr/ostypes.h"
#include "../../../../src/plcore/bacolor.h"
#include "../../../balight.h"
#include "../../../bamateri.h"

typedef struct RpOpenGLLightAttentuation RpOpenGLLightAttentuation;

struct RpOpenGLLightAttentuation
{
    RwReal constant;
    RwReal linear;
    RwReal quadratic;
};

// RenderWare's (macros, not in the DWARF)
// The plugin ID RpLightRegisterPlugin gets (name ours, value from the call)
#define rwID_OPENGLLIGHTPLUGIN 0x505

// functions (defined in opengllights.cpp)
extern "C" RwUInt32 openglLightApplied[8];
extern "C" RwRGBAReal openglAmbientLight;
int GetNextLightApplied();
void ClearLightApplied();
extern "C" RwReal _rwOpenGLOpaqueBlack[4];
extern "C" RwBool _rwOpenGLLightingEnabled;
extern "C" RwBool _rwOpenGLColorMaterialEnabled;
extern "C" RwBool _rwOpenGLNormalizeEnabled;
RwBool _rpOpenGLLightPluginAttach();
RwBool _rwOpenGLLightsOpen();
RwBool _rwOpenGLLightsClose();
void _rwOpenGLLightsEnable(const RwBool enableLighting);
RwBool _rwOpenGLLightsGlobalLightsEnable(const RpLightFlag lightFlags);
RwBool _rwOpenGLLightsLocalLightEnable(const RpLight *const localLight);
void _rwOpenGLLightsSetMaterialProperties(const RpMaterial *material, const RwUInt32 flags);
void RpOpenGLLightSetAttenuationParams(void *const voidLight, const RpOpenGLLightAttentuation *params);
RpOpenGLLightAttentuation RpOpenGLLightGetAttenuationParams(const void *const voidLight);
void RpOpenGLLightSetSoftSpotExponent(void *const voidLight, const RwReal exponent);
RwReal RpOpenGLLightGetSoftSpotExponent(const void *const voidLight);
