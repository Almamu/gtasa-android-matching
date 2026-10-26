// WIP (chunk #9): 4 of 8 functions match (OpenGLLockAndCopyRasters, _rwOpenGLRasterRenderScaled,
// _rwOpenGLRasterClear, _rwOpenGLSetRasterContext); _rwOpenGLRasterRender and _rwOpenGLRasterRenderFast only differ in
// their tail-call offset to OpenGLRasterRenderFunc. Left:
// - OpenGLRasterRenderFunc (with OpenGLRasterRenderAsTexturedQuad inlined): 1216 bytes against 1212. The block layout
//   matches once the camera case is first in the destination switch. Register allocation differs from the prologue:
//   the original keeps dstRect in r8 and spills ignoreAlpha with renderToSubRaster ([sp], [sp+4]); ours keeps
//   ignoreAlpha in r8 and dstRect in r5. The original also loads RasterExtOffset (line 438) before
//   emu_glEnable(GL_TEXTURE_2D) (439), ours after. The blit sizes only came close as floats computed up front
//   (blitw = 2w / W, blith = -2h / H); savedViewport is unused (the original passes zeros to emu_glViewport).
// - _rwOpenGLRasterClearRect: 836 bytes against 856, not compared in detail yet (the 888/8888 fill loops vectorise
//   with vst3/vst4 in both).
#include <string.h>

#include "baintogl.h"
#include "../../gl2toes2/emuinternal.h"
#include "../../os/mbr/ostypes.h"
#include "../../rq/RenderQueue.h"
#include "../../rq/RQTexture.h"
#include "../../src/baraster.h"
#include "../../src/plcore/batypes.h"

// OpenGL constants the emulation takes (not in stubbedgl.h yet)
#define GL_QUADS 0x0007
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_TEST 0x0B71
#define GL_SCISSOR_TEST 0x0C11
#define GL_COLOR_CLEAR_VALUE 0x0C22
#define GL_TEXTURE_2D 0x0DE1

// defined in gl2toes2 (EmuImmRendering.cpp, EmuRenderState.cpp, EmuRenderTarget.cpp)
void emu_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
void emu_glTexCoord2f(GLfloat s, GLfloat t);
void emu_glVertex2f(GLfloat x, GLfloat y);
void emu_glGetFloatv(GLenum pname, GLfloat *params);
void emu_glViewport(GLint x, GLint y, GLint width, GLint height);
void emu_glClear(GLuint mask);
void emu_glClearColor(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
void emu_glScissor(GLint x, GLint y, GLint width, GLint height);
// defined in baintogl.cpp
RwUInt32 _rwOpenGLNextPowerOf2(RwUInt32 value);
// defined in bawines2.cpp
RwInt32 _rwOpenGLGetEngineWindowHeight();

static RwRaster *CurrRasterTarget;

static RwBool OpenGLLockAndCopyRasters(RwRaster *srcRaster, RwRect *dstRect, RwBool scaled, RwBool ignoreAlpha)
{
    RwRaster *dstRaster;
    RwRaster *parentSrcRaster;
    RwRaster *parentDstRaster;
    RwUInt8 *srcPixelData;
    RwUInt8 *dstPixelData;
    RwRasterFormat srcRasterFormat;
    RwRasterFormat dstRasterFormat;
    RwBool success;
    RwBool rasterPaletted;
    RwUInt8 *dstPaletteData;
    RwUInt8 *srcPaletteData;

    dstRaster = CurrRasterTarget;

    parentDstRaster = dstRaster;
    while (parentDstRaster != parentDstRaster->parent)
    {
        parentDstRaster = parentDstRaster->parent;
    }

    parentSrcRaster = srcRaster;
    while (parentSrcRaster != parentSrcRaster->parent)
    {
        parentSrcRaster = parentSrcRaster->parent;
    }

    srcRasterFormat = (RwRasterFormat)(RwRasterGetFormat(srcRaster) &
                                       (rwRASTERFORMATPIXELFORMATMASK | rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8));
    dstRasterFormat = (RwRasterFormat)(RwRasterGetFormat(dstRaster) &
                                       (rwRASTERFORMATPIXELFORMATMASK | rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8));

    if (srcRasterFormat != dstRasterFormat)
    {
        return FALSE;
    }

    dstPixelData = NULL;
    if (!(parentDstRaster->privateFlags & rwRASTERLOCKREAD << 1))
    {
        dstPixelData = RwRasterLock(parentDstRaster, 0, rwRASTERLOCKWRITE);
        if (dstPixelData == NULL)
        {
            return FALSE;
        }
    }

    srcPixelData = NULL;
    if (!(parentSrcRaster->privateFlags & rwRASTERLOCKREAD))
    {
        srcPixelData = RwRasterLock(parentSrcRaster, 0, rwRASTERLOCKREAD);
        if (srcPixelData == NULL)
        {
            RwRasterUnlock(parentDstRaster);
            return FALSE;
        }
    }

    rasterPaletted = dstRasterFormat & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8);

    if (rasterPaletted)
    {
        dstPaletteData = RwRasterLockPalette(parentDstRaster, rwRASTERLOCKWRITE);
        if (dstPaletteData == NULL)
        {
            RwRasterUnlock(parentDstRaster);
            RwRasterUnlock(parentSrcRaster);
            return FALSE;
        }

        srcPaletteData = RwRasterLockPalette(parentSrcRaster, rwRASTERLOCKREAD);
        if (srcPaletteData == NULL)
        {
            RwRasterUnlockPalette(parentDstRaster);
            RwRasterUnlock(parentDstRaster);
            RwRasterUnlock(parentSrcRaster);
            return FALSE;
        }
    }

    switch (srcRasterFormat)
    {
    case rwRASTERFORMAT888:
    {
        RwUInt8 *srcPixels;
        RwUInt8 *dstPixels;
        RwUInt32 y;

        srcPixels = srcPixelData;
        dstPixels = dstPixelData + parentDstRaster->stride * srcRaster->nOffsetY +
                    (parentDstRaster->stride / parentDstRaster->width) * srcRaster->nOffsetX;

        for (y = 0; y < (RwUInt32)srcRaster->height; y++)
        {
            memcpy(dstPixels, srcPixels, srcRaster->stride);

            srcPixels += parentSrcRaster->stride;
            dstPixels += parentDstRaster->stride;
        }

        success = TRUE;
        break;
    }

    case rwRASTERFORMAT8888:
    {
        RwUInt8 *srcPixels;
        RwUInt8 *dstPixels;
        RwUInt32 y;

        srcPixels = srcPixelData;
        dstPixels = dstPixelData + parentDstRaster->stride * srcRaster->nOffsetY +
                    (parentDstRaster->stride / parentDstRaster->width) * srcRaster->nOffsetX;

        for (y = 0; y < (RwUInt32)srcRaster->height; y++)
        {
            memcpy(dstPixels, srcPixels, srcRaster->stride);

            srcPixels += parentSrcRaster->stride;
            dstPixels += parentDstRaster->stride;
        }

        success = TRUE;
        break;
    }

    default:
        success = FALSE;
        break;
    }

    if (rasterPaletted)
    {
        RwRasterUnlockPalette(parentSrcRaster);
        RwRasterUnlockPalette(parentDstRaster);
    }

    RwRasterUnlock(parentSrcRaster);
    RwRasterUnlock(parentDstRaster);

    return success;
}

static RwBool OpenGLRasterRenderAsTexturedQuad(RwRaster *srcRaster, RwRect *dstRect, RwBool scaled, RwBool ignoreAlpha)
{
    RwRaster *srcRasParent;
    RwUInt32 twoN;
    RwRaster *dstRaster;
    RwReal parActualHeight;
    RwReal parActualWidth;
    RwReal yorig;
    RwReal xorig;
    RwReal ydelta;
    RwReal xdelta;
    RwReal blitw;
    RwReal blith;
    RwReal blitx;
    RwReal blity;

    srcRasParent = srcRaster;
    while (srcRasParent != srcRasParent->parent)
    {
        srcRasParent = srcRasParent->parent;
    }

    twoN = _rwOpenGLNextPowerOf2(srcRasParent->width);
    parActualWidth = (RwReal)twoN;
    twoN = _rwOpenGLNextPowerOf2(srcRasParent->height);
    parActualHeight = (RwReal)twoN;

    dstRaster = CurrRasterTarget;

    xorig = (RwReal)srcRaster->nOffsetX / parActualWidth;
    yorig = (RwReal)srcRaster->nOffsetY / parActualHeight;
    xdelta = (RwReal)srcRaster->width / parActualWidth;
    ydelta = (RwReal)srcRaster->height / parActualHeight;

    blitx = (RwReal)dstRect->x / (RwReal)dstRaster->width;
    blitx = blitx + blitx - 1.0f;
    blity = (RwReal)dstRect->y / (RwReal)dstRaster->height;
    blity = blity + blity - 1.0f;

    if (scaled)
    {
        blitw = (RwReal)(dstRect->w * 2) / (RwReal)dstRaster->width;
        blith = -(RwReal)(dstRect->h * 2) / (RwReal)dstRaster->height;
    }
    else
    {
        blitw = (RwReal)(srcRaster->width * 2) / (RwReal)dstRaster->width;
        blith = -(RwReal)(srcRaster->height * 2) / (RwReal)dstRaster->height;
    }

    emu_glMatrixMode(GL_PROJECTION);
    emu_glLoadIdentity();
    emu_glMatrixMode(0x1703);
    emu_glLoadIdentity();
    emu_glMatrixMode(GL_MODELVIEW);
    emu_glLoadIdentity();

    emu_glEnable(GL_TEXTURE_2D);

    RASTEREXTFROMRASTER(srcRasParent)->tex->Select(0);

    renderQueue->QueueCommand(rqEnableDepthWrite);
    {
        const unsigned int send = 0;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();

    emu_glDisable(GL_DEPTH_TEST);

    renderQueue->QueueCommand(rqEnableBlend);
    if (ignoreAlpha)
    {
        {
            const unsigned int send = 0;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
    }
    else
    {
        {
            const unsigned int send = 1;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();

        renderQueue->QueueCommand(rqBlendFunc);
        {
            const unsigned int send = RBF_SrcAlpha;
            renderQueue->QueueData(&send, sizeof(send));
        }
        {
            const unsigned int send = RBF_InvSrcAlpha;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
    }

    emu_glBegin(GL_QUADS);
    emu_glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    emu_glTexCoord2f(xorig, yorig);
    emu_glVertex2f(blitx, -blity);

    emu_glTexCoord2f(xorig, yorig + ydelta);
    emu_glVertex2f(blitx, blith - blity);

    emu_glTexCoord2f(xorig + xdelta, yorig + ydelta);
    emu_glVertex2f(blitx + blitw, blith - blity);

    emu_glTexCoord2f(xorig + xdelta, yorig);
    emu_glVertex2f(blitx + blitw, -blity);

    emu_glEnd();

    return TRUE;
}

static RwBool OpenGLRasterRenderFunc(RwRaster *srcRaster, RwRect *dstRect, RwBool scaled, RwBool ignoreAlpha)
{
    RwRaster *dstRaster;
    RwRaster *dstParentRaster;
    RwBool renderToSubRaster;
    RwBool success;
    GLint savedViewport[4];

    dstRaster = CurrRasterTarget;

    dstParentRaster = dstRaster;
    while (dstParentRaster != dstParentRaster->parent)
    {
        dstParentRaster = dstParentRaster->parent;
    }

    if ((dstParentRaster->width == dstRaster->width) && (dstParentRaster->height == dstRaster->height) &&
        (dstParentRaster->nOffsetX == dstRaster->nOffsetX) && (dstParentRaster->nOffsetY == dstRaster->nOffsetY))
    {
        renderToSubRaster = FALSE;
    }
    else
    {
        renderToSubRaster = TRUE;
    }

    switch (dstRaster->cType)
    {
    case rwRASTERTYPECAMERA:
        switch (srcRaster->cType)
        {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            success = OpenGLRasterRenderAsTexturedQuad(srcRaster, dstRect, scaled, ignoreAlpha);
            break;

        case rwRASTERTYPECAMERA:
            success = OpenGLLockAndCopyRasters(srcRaster, dstRect, scaled, ignoreAlpha);
            break;

        default:
            success = FALSE;
            break;
        }
        break;

    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        success = OpenGLLockAndCopyRasters(srcRaster, dstRect, scaled, ignoreAlpha);
        break;

    default:
        success = FALSE;
        break;
    }

    if (renderToSubRaster)
    {
        emu_glViewport(0, 0, 0, 0);
        emu_glDisable(GL_SCISSOR_TEST);
    }

    return success;
}

RwBool _rwOpenGLRasterRenderScaled(void *raster, void *rect, RwInt32 flags)
{
    RwRasterFormat format;
    RwBool ignoreAlpha;

    format = (RwRasterFormat)(RwRasterGetFormat((RwRaster *)raster) & rwRASTERFORMATPIXELFORMATMASK);
    ignoreAlpha = (format == rwRASTERFORMAT888);

    return OpenGLRasterRenderFunc((RwRaster *)raster, (RwRect *)rect, TRUE, ignoreAlpha);
}

RwBool _rwOpenGLRasterRender(void *raster, void *rect, RwInt32 flags)
{
    RwRasterFormat format;
    RwBool ignoreAlpha;

    format = (RwRasterFormat)(RwRasterGetFormat((RwRaster *)raster) & rwRASTERFORMATPIXELFORMATMASK);
    ignoreAlpha = (format == rwRASTERFORMAT888);

    return OpenGLRasterRenderFunc((RwRaster *)raster, (RwRect *)rect, FALSE, ignoreAlpha);
}

RwBool _rwOpenGLRasterRenderFast(void *raster, void *rect, RwInt32 flags)
{
    return OpenGLRasterRenderFunc((RwRaster *)raster, (RwRect *)rect, FALSE, TRUE);
}

RwBool _rwOpenGLRasterClearRect(void *inOut, void *rectangle, RwInt32 value)
{
    RwRaster *raster = CurrRasterTarget;
    RwRect rect = *(RwRect *)rectangle;

    switch (raster->cType)
    {
    case rwRASTERTYPEZBUFFER:
    case rwRASTERTYPECAMERA:
        if (raster->cpPixels != NULL)
        {
            return FALSE;
        }

        emu_glEnable(GL_SCISSOR_TEST);
        emu_glScissor(rect.x, _rwOpenGLGetEngineWindowHeight() - (rect.y + rect.h), rect.w, rect.h);

        if (raster->cType == rwRASTERTYPECAMERA)
        {
            GLfloat savedCol[4];

            emu_glGetFloatv(GL_COLOR_CLEAR_VALUE, savedCol);
            emu_glClearColor(
                (RwReal)((value >> 24) & 0xFF) * (1.0f / 255.0f), (RwReal)((value >> 16) & 0xFF) * (1.0f / 255.0f),
                (RwReal)((value >> 8) & 0xFF) * (1.0f / 255.0f), (RwReal)((value) & 0xFF) * (1.0f / 255.0f));

            emu_glClear(GL_COLOR_BUFFER_BIT);

            emu_glClearColor(savedCol[0], savedCol[1], savedCol[2], savedCol[3]);
        }
        else
        {
            renderQueue->QueueCommand(rqEnableDepthWrite);
            {
                const unsigned int send = 1;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->ApplyQueued();

            emu_glClear(GL_DEPTH_BUFFER_BIT);
        }

        emu_glDisable(GL_SCISSOR_TEST);
        break;

    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
    {
        RwUInt8 *rasterData;
        RwInt32 format;

        format = RwRasterGetFormat(raster);

        if (format & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8))
        {
            return FALSE;
        }

        rasterData = RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        if (rasterData == NULL)
        {
            return FALSE;
        }

        {
            RwInt32 x;
            RwInt32 y;
            RwUInt32 stride = raster->stride;

            if ((format & rwRASTERFORMATPIXELFORMATMASK) == rwRASTERFORMAT888)
            {
                for (y = 0; y < rect.h; y++)
                {
                    for (x = rect.x; x < rect.x + rect.w; x++)
                    {
                        rasterData[(rect.y + y) * stride + x * 3 + 0] = (RwUInt8)(value >> 24);
                        rasterData[(rect.y + y) * stride + x * 3 + 1] = (RwUInt8)(value >> 16);
                        rasterData[(rect.y + y) * stride + x * 3 + 2] = (RwUInt8)(value >> 8);
                    }
                }
            }
            else if ((format & rwRASTERFORMATPIXELFORMATMASK) == rwRASTERFORMAT8888)
            {
                for (y = 0; y < rect.h; y++)
                {
                    for (x = rect.x; x < rect.x + rect.w; x++)
                    {
                        rasterData[(rect.y + y) * stride + x * 4 + 0] = (RwUInt8)(value >> 24);
                        rasterData[(rect.y + y) * stride + x * 4 + 1] = (RwUInt8)(value >> 16);
                        rasterData[(rect.y + y) * stride + x * 4 + 2] = (RwUInt8)(value >> 8);
                        rasterData[(rect.y + y) * stride + x * 4 + 3] = (RwUInt8)(value);
                    }
                }
            }
            else
            {
                RwRasterUnlock(raster);
                return FALSE;
            }
        }

        RwRasterUnlock(raster);
        break;
    }

    default:
        return FALSE;
    }

    return TRUE;
}

RwBool _rwOpenGLRasterClear(void *inOut, void *in, RwInt32 value)
{
    RwRaster *raster = CurrRasterTarget;
    RwRect area;

    area.x = 0;
    area.y = 0;
    area.w = raster->width;
    area.h = raster->height;

    return _rwOpenGLRasterClearRect(inOut, &area, value);
}

RwBool _rwOpenGLSetRasterContext(void *inOut, void *ras, RwInt32 flags)
{
    CurrRasterTarget = (RwRaster *)ras;

    return TRUE;
}
