// WIP (chunk #9): 11 of the 12 drafted functions match. Left:
// - Not drafted yet: _rwOpenGLSetRenderState (1972 bytes; a switch on the render state with the RQ blend, depth and
//   cull commands, SrcBlendModes/DstBlendModes in its constant island and the static local `filters`),
//   _rwOpenGLSetInitialRenderState (1556 bytes), and the weak HandleDecalZ, HandleForceZOff and
//   HandleTextureEnhancements (each in its own COMDAT section in the piece), plus the .rodata cModes table and the
//   constant {0, 0, 0, 1.0f}.
// - _rwOpenGLGetRenderState: the original's size; only its literal pool order differs (cull mode first, then the
//   texture filter, depth test, ...). Reordering the cases to that order moves the jump table instead.
#include "baintogl.h"
#include "barstate.h"
#include "../common/barwtyp.h"
#include "../../gl2toes2/emuinternal.h"
#include "../../os/mbr/ostypes.h"
#include "../../rq/RQEnums.h"
#include "../../rq/RQTexture.h"
#include "../../src/baraster.h"
#include "../../src/plcore/bacolor.h"
#include "../../src/plcore/baimmedi.h"
#include "../../src/texdb/batexdb.h"

// OpenGL constants the emulation takes (not in stubbedgl.h yet)
#define GL_ALPHA_TEST 0x0BC0
#define GL_BLEND 0x0BE2
#define GL_TEXTURE_2D 0x0DE1

// defined in gl2toes2/EmuRenderState.cpp
void emu_glClearStencil(GLint s);

typedef struct
{
    RwShadeMode shadeMode;
    RwUInt8 activeTexUnit;
    RwRaster **texRaster;
    RwTextureFilterMode *texFilterMode;
    RwTextureAddressMode *texAddressModeU;
    RwTextureAddressMode *texAddressModeV;
    RwBool lastTextureHadAlpha;
    RwBool depthTestOn;
    RwBool depthWriteOn;
    RwBlendFunction srcBlend;
    RwBlendFunction destBlend;
    RwBool alphaBlendingOn;
    RwBool fogOn;
    RwRGBA fogColor;
    RwFogType fogType;
    RwReal fogDensity;
    RwReal fogStart;
    RwReal fogEnd;
    RwBool stencilOn;
    RwStencilFunction stencilFunction;
    RwInt32 stencilReference;
    RwUInt32 stencilMask;
    RwUInt32 stencilWriteMask;
    RwStencilOperation stencilFail;
    RwStencilOperation stencilZFail;
    RwStencilOperation stencilZPass;
    RwUInt32 stencilClearVal;
    RwCullMode cullMode;
} rwOGlRenderState;

static rwOGlRenderState RenderState;

void HandleTextureEnhancements(RwRaster *texRaster);

bool rwIsDepthWriteOn()
{
    return RenderState.depthWriteOn;
}

bool rwIsAlphaBlendOn()
{
    return RenderState.alphaBlendingOn;
}

extern "C"
{
    int textureEnhanced;
    int textureDetail;
    int textureCameraNormals;
    int textureForceZOff;
    int textureDecalZ;
    int gNoDetailTextures;
}

void _rwOpenGLRenderStateClose()
{
    if (RenderState.texRaster)
    {
        RwDriverFree(RenderState.texRaster);
        RenderState.texRaster = NULL;
    }

    if (RenderState.texFilterMode)
    {
        RwDriverFree(RenderState.texFilterMode);
        RenderState.texFilterMode = NULL;
    }

    if (RenderState.texAddressModeU)
    {
        RwDriverFree(RenderState.texAddressModeU);
        RenderState.texAddressModeU = NULL;
    }

    if (RenderState.texAddressModeV)
    {
        RwDriverFree(RenderState.texAddressModeV);
        RenderState.texAddressModeV = NULL;
    }
}

void _rwOpenGLInvalidateRStateCachedTexture()
{
    RenderState.texRaster[RenderState.activeTexUnit] = NULL;
}

RwUInt8 _rwOpenGLSetActiveTextureUnit(const RwUInt8 textureUnit)
{
    RenderState.activeTexUnit = 0;

    return 0;
}

RwUInt8 _rwOpenGLGetActiveTextureUnit()
{
    return RenderState.activeTexUnit;
}

void _rwGLHandleBlend(RwRaster *raster)
{
    bool useBlend;
    bool useAT;

    if ((raster != NULL) && (raster->dbEntry != NULL))
    {
        useAT = raster->dbEntry->alphaFormat != 0;
        useBlend = raster->dbEntry->alphaFormat == 2;
    }
    else
    {
        useBlend = useAT = (RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) != rwRASTERFORMAT888;
    }

    if (useBlend)
    {
        if (!RenderState.alphaBlendingOn)
        {
            emu_glEnable(GL_BLEND);
        }
    }
    else
    {
        if (!RenderState.alphaBlendingOn)
        {
            emu_glDisable(GL_BLEND);
        }
    }

    RenderState.lastTextureHadAlpha = useBlend;

    if (useAT == true)
    {
        emu_glEnable(GL_ALPHA_TEST);
    }
    else
    {
        emu_glDisable(GL_ALPHA_TEST);
    }
}

RwBool _rwOpenGLSetRenderStateNoExtras(RwRenderState state, void *param)
{
    if (state == rwRENDERSTATETEXTURERASTER)
    {
        RwRaster *texRaster = (RwRaster *)param;

        if (texRaster != NULL)
        {
            _rwGlRasterExt *rasExt;

            if (RenderState.texRaster[RenderState.activeTexUnit] == NULL)
            {
                emu_glEnable(GL_TEXTURE_2D);
            }

            if (RenderState.texRaster[RenderState.activeTexUnit] != texRaster)
            {
                rasExt = RASTEREXTFROMRASTER(texRaster);

                RenderState.texRaster[RenderState.activeTexUnit] = texRaster;

                _rwGLHandleBlend(texRaster);

                if (rasExt->tex)
                {
                    if (texRaster->dbEntry)
                    {
                        if (!emu_ArraysGetShareResource())
                        {
                            TextureDatabaseRuntime::RenderingTextureEntry(texRaster->dbEntry);
                        }
                    }

                    RQWrapMode mode = (RenderState.texAddressModeU[RenderState.activeTexUnit] == rwTEXTUREADDRESSCLAMP)
                                          ? WM_Clamp
                                          : WM_Repeat;

                    rasExt->tex->Select(0);
                    rasExt->tex->SetWrap(mode, mode);
                }

                HandleTextureEnhancements(texRaster);
            }
        }
        else if (RenderState.texRaster[RenderState.activeTexUnit] != NULL)
        {
            emu_glDisable(GL_TEXTURE_2D);
            emu_glDisable(GL_ALPHA_TEST);

            if (RenderState.lastTextureHadAlpha)
            {
                RenderState.lastTextureHadAlpha = FALSE;

                if (!RenderState.alphaBlendingOn)
                {
                    emu_glDisable(GL_BLEND);
                }
            }

            RenderState.texRaster[RenderState.activeTexUnit] = NULL;

            HandleTextureEnhancements(NULL);
        }
    }

    return TRUE;
}

extern "C" RwTextureAddressMode curGlobalMode = rwTEXTUREADDRESSWRAP;

void ResetBlend()
{
    RenderState.srcBlend = rwBLENDZERO;
    RenderState.destBlend = rwBLENDZERO;
}

RwBool _rwOpenGLGetRenderState(RwRenderState state, void *param)
{
    switch (state)
    {
    case rwRENDERSTATETEXTURERASTER:
        *(RwRaster **)param = RenderState.texRaster[RenderState.activeTexUnit];
        break;

    case rwRENDERSTATETEXTUREADDRESS:
        if (RenderState.texAddressModeU[RenderState.activeTexUnit] ==
            RenderState.texAddressModeV[RenderState.activeTexUnit])
        {
            *(RwTextureAddressMode *)param = RenderState.texAddressModeU[RenderState.activeTexUnit];
        }
        else
        {
            *(RwTextureAddressMode *)param = rwTEXTUREADDRESSNATEXTUREADDRESS;
        }
        break;

    case rwRENDERSTATETEXTUREPERSPECTIVE:
        *(RwBool *)param = TRUE;
        break;

    case rwRENDERSTATEZTESTENABLE:
        *(RwBool *)param = RenderState.depthTestOn;
        break;

    case rwRENDERSTATESHADEMODE:
        *(RwShadeMode *)param = RenderState.shadeMode;
        break;

    case rwRENDERSTATEZWRITEENABLE:
        *(RwBool *)param = RenderState.depthWriteOn;
        break;

    case rwRENDERSTATETEXTUREFILTER:
        *(RwTextureFilterMode *)param = RenderState.texFilterMode[RenderState.activeTexUnit];
        break;

    case rwRENDERSTATESRCBLEND:
        *(RwBlendFunction *)param = RenderState.srcBlend;
        break;

    case rwRENDERSTATEDESTBLEND:
        *(RwBlendFunction *)param = RenderState.destBlend;
        break;

    case rwRENDERSTATEVERTEXALPHAENABLE:
        *(RwBool *)param = RenderState.alphaBlendingOn;
        break;

    case rwRENDERSTATEFOGENABLE:
        *(RwBool *)param = RenderState.fogOn;
        break;

    case rwRENDERSTATEFOGCOLOR:
        *(RwRGBA *)param = RenderState.fogColor;
        break;

    case rwRENDERSTATEFOGTYPE:
        *(RwFogType *)param = RenderState.fogType;
        break;

    case rwRENDERSTATECULLMODE:
        *(RwCullMode *)param = RenderState.cullMode;
        break;

    default:
        return FALSE;
    }

    return TRUE;
}

void RwOpenGLSetStencilClear(RwUInt32 stencilValue)
{
    if (RenderState.stencilClearVal != stencilValue)
    {
        RenderState.stencilClearVal = stencilValue;
        emu_glClearStencil(stencilValue);
    }
}

RwUInt32 RwOpenGLGetStencilClear()
{
    return RenderState.stencilClearVal;
}
