// Not matching yet: 4 of 5 functions match. _rwOpenGLRasterSetImage (with OpenGLRasterNormalSetImage and
// OpenGLRasterPalettisedSetFromImage inlined) is 1134 bytes against 1120. The original computes both depth tests of
// the "needs quantising" condition (imageDepth != 8, then != 4, lines 666 and 665) and selects between them on
// rwRASTERFORMATPAL4 without a branch, and keeps alreadyPixelLocked in r9; ours branches. Tried: the ternary (best,
// kept), the || forms with !PAL4 / PAL4 in either order, `|` instead of ||, tests on rasterPalSize, a negated ==
// ternary, an if/else for rasterPalSize. The palQuant/palette declaration order matters for the frame (palQuant
// first puts it at r7-0x2c as in the original).

#include <string.h>

#include "../common/palquant.h"
#include "../../src/baimage.h"
#include "../../src/baraster.h"
#include "../../src/plcore/baerr.h"
#include "../../src/plcore/batypes.h"

// defined in baintogl.cpp
RwBool _rwOpenGLGetRasterFormat(void *inOut, void *ras, RwInt32 flags);
// defined in bautilgl.cpp
RwInt32 _rwOpenGLGetMaxSupportedTextureSize();

RwBool _rwOpenGLImageSetRaster(void *inImage, void *inRaster, RwInt32 num)
{
    RwRaster *raster = (RwRaster *)inRaster;
    RwImage *image = (RwImage *)inImage;
    RwBool alreadyPixelLocked = FALSE;
    RwBool alreadyPaletteLocked = FALSE;

    if (image->cpPixels)
    {
        RwInt32 x, y;
        RwUInt8 *srcPixels;
        RwUInt8 *dstPixels = image->cpPixels;
        RwRasterFormat format = (RwRasterFormat)RwRasterGetFormat(raster);

        if (image->width < raster->width || image->height < raster->height)
            return FALSE;

        if (!(format & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)))
        {
            if (image->depth != 32)
                return FALSE;
        }

        if ((format & rwRASTERFORMATPAL8) && image->depth < 8)
            return FALSE;

        alreadyPixelLocked = raster->privateFlags & rwRASTERPIXELLOCKEDREAD;
        if (!alreadyPixelLocked)
        {
            if (!RwRasterLock(raster, 0, rwRASTERLOCKREAD))
                return FALSE;
        }

        srcPixels = raster->cpPixels;

        switch (format & (rwRASTERFORMATPIXELFORMATMASK | rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8))
        {
        case rwRASTERFORMAT888:
        {
            for (y = 0; y < raster->height; y++)
            {
                RwRGBA *imageRGBAs = (RwRGBA *)dstPixels;
                RwUInt8 *rasterPixels = srcPixels;

                for (x = 0; x < raster->width; x++)
                {
                    RwUInt8 *nIn = rasterPixels;

                    imageRGBAs[x].alpha = 0xff;
                    imageRGBAs[x].red = nIn[0];
                    imageRGBAs[x].green = nIn[1];
                    imageRGBAs[x].blue = nIn[2];
                    rasterPixels += 3;
                }

                dstPixels += image->stride;
                srcPixels += raster->stride;
            }
            break;
        }
        case rwRASTERFORMAT8888:
        {
            for (y = 0; y < raster->height; y++)
            {
                RwRGBA *imageRGBAs = (RwRGBA *)dstPixels;
                RwUInt8 *rasterPixels = srcPixels;

                memcpy(imageRGBAs, rasterPixels, raster->width * sizeof(RwRGBA));

                dstPixels += image->stride;
                srcPixels += raster->stride;
            }
            break;
        }
        case rwRASTERFORMATPAL4 | rwRASTERFORMAT888:
        {
            if (image->depth == 4 || image->depth == 8)
            {
                RwRGBA *imagePalette = image->palette;
                RwUInt8 *rasterPalette = raster->palette;

                for (x = 0; x < 16; x++)
                {
                    imagePalette[x].red = rasterPalette[0];
                    imagePalette[x].green = rasterPalette[1];
                    imagePalette[x].blue = rasterPalette[2];
                    imagePalette[x].alpha = 0xff;
                    rasterPalette += 3;
                }

                for (y = 0; y < raster->height; y++)
                {
                    RwUInt8 *imagePixels = dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        imagePixels[x] = rasterPixels[x];
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else if (image->depth == 32)
            {
                RwUInt8 *rasterPalette = raster->palette;

                for (y = 0; y < raster->height; y++)
                {
                    RwRGBA *imagePixels = (RwRGBA *)dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        RwUInt8 *rasterPixel = &rasterPalette[rasterPixels[x] * 3];

                        imagePixels[x].red = rasterPixel[0];
                        imagePixels[x].green = rasterPixel[1];
                        imagePixels[x].blue = rasterPixel[2];
                        imagePixels[x].alpha = 0xff;
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else
            {
                RWERROR((E_RW_INVIMAGEDEPTH));
            }
            break;
        }
        case rwRASTERFORMATPAL4 | rwRASTERFORMAT8888:
        {
            if (image->depth == 4 || image->depth == 8)
            {
                RwRGBA *imagePalette = image->palette;
                RwRGBA *rasterPalette = (RwRGBA *)raster->palette;

                for (x = 0; x < 16; x++)
                {
                    imagePalette[x].red = rasterPalette[x].red;
                    imagePalette[x].green = rasterPalette[x].green;
                    imagePalette[x].blue = rasterPalette[x].blue;
                    imagePalette[x].alpha = rasterPalette[x].alpha;
                }

                for (y = 0; y < raster->height; y++)
                {
                    RwUInt8 *imagePixels = dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        imagePixels[x] = rasterPixels[x];
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else if (image->depth == 32)
            {
                RwRGBA *rasterPalette = (RwRGBA *)raster->palette;

                for (y = 0; y < raster->height; y++)
                {
                    RwRGBA *imagePixels = (RwRGBA *)dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        imagePixels[x] = rasterPalette[rasterPixels[x]];
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else
            {
                RWERROR((E_RW_INVIMAGEDEPTH));
            }
            break;
        }
        case rwRASTERFORMATPAL8 | rwRASTERFORMAT888:
        {
            if (image->depth == 8)
            {
                RwRGBA *imagePalette = image->palette;
                RwUInt8 *rasterPalette = raster->palette;

                for (x = 0; x < 256; x++)
                {
                    imagePalette[x].red = rasterPalette[0];
                    imagePalette[x].green = rasterPalette[1];
                    imagePalette[x].blue = rasterPalette[2];
                    imagePalette[x].alpha = 0xff;
                    rasterPalette += 3;
                }

                for (y = 0; y < raster->height; y++)
                {
                    RwUInt8 *imagePixels = dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        imagePixels[x] = rasterPixels[x];
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else if (image->depth == 32)
            {
                RwUInt8 *rasterPalette = raster->palette;

                for (y = 0; y < raster->height; y++)
                {
                    RwRGBA *imagePixels = (RwRGBA *)dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        RwUInt8 *rasterPixel = &rasterPalette[rasterPixels[x] * 3];

                        imagePixels[x].red = rasterPixel[0];
                        imagePixels[x].green = rasterPixel[1];
                        imagePixels[x].blue = rasterPixel[2];
                        imagePixels[x].alpha = 0xff;
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else
            {
                RWERROR((E_RW_INVIMAGEDEPTH));
            }
            break;
        }
        case rwRASTERFORMATPAL8 | rwRASTERFORMAT8888:
        {
            if (image->depth == 8)
            {
                RwRGBA *imagePalette = image->palette;
                RwRGBA *rasterPalette = (RwRGBA *)raster->palette;

                for (x = 0; x < 256; x++)
                {
                    imagePalette[x].red = rasterPalette[x].red;
                    imagePalette[x].green = rasterPalette[x].green;
                    imagePalette[x].blue = rasterPalette[x].blue;
                    imagePalette[x].alpha = rasterPalette[x].alpha;
                }

                for (y = 0; y < raster->height; y++)
                {
                    RwUInt8 *imagePixels = dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        imagePixels[x] = rasterPixels[x];
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else if (image->depth == 32)
            {
                RwRGBA *rasterPalette = (RwRGBA *)raster->palette;

                for (y = 0; y < raster->height; y++)
                {
                    RwRGBA *imagePixels = (RwRGBA *)dstPixels;
                    RwUInt8 *rasterPixels = srcPixels;

                    for (x = 0; x < raster->width; x++)
                    {
                        imagePixels[x] = rasterPalette[rasterPixels[x]];
                    }

                    dstPixels += image->stride;
                    srcPixels += raster->stride;
                }
            }
            else
            {
                RWERROR((E_RW_INVIMAGEDEPTH));
            }
            break;
        }
        default:
        {
            RWERROR((E_RW_INVRASTERFORMAT));
            break;
        }
        }

        if (!alreadyPixelLocked)
            RwRasterUnlock(raster);

        if (format & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8))
        {
            if (!alreadyPaletteLocked)
                RwRasterUnlockPalette(raster);
        }

        return TRUE;
    }

    return FALSE;
}

static RwBool OpenGLRasterNormalSetImage(RwRaster *raster, RwImage *image)
{
    RwRasterFormat format = (RwRasterFormat)RwRasterGetFormat(raster);

    if (image->depth == 4 || image->depth == 8)
    {
        RwUInt8 *imgPixels = image->cpPixels;
        RwRGBA *palette = image->palette;
        RwUInt8 *rasPixels = raster->cpPixels;
        RwInt32 y, x;

        switch (format & rwRASTERFORMATPIXELFORMATMASK)
        {
        case rwRASTERFORMAT888:
        {
            for (y = 0; y < image->height; y++)
            {
                for (x = 0; x < image->width; x++)
                {
                    RwUInt8 *rasPixelsCur = &rasPixels[x * 3];

                    rasPixelsCur[0] = palette[imgPixels[x]].red;
                    rasPixelsCur[1] = palette[imgPixels[x]].green;
                    rasPixelsCur[2] = palette[imgPixels[x]].blue;
                }

                rasPixels += raster->stride;
                imgPixels += image->stride;
            }
            break;
        }
        case rwRASTERFORMAT8888:
        {
            for (y = 0; y < image->height; y++)
            {
                for (x = 0; x < image->width; x++)
                {
                    RwUInt8 *rasPixelsCur = &rasPixels[x * 4];

                    rasPixelsCur[0] = palette[imgPixels[x]].red;
                    rasPixelsCur[1] = palette[imgPixels[x]].green;
                    rasPixelsCur[2] = palette[imgPixels[x]].blue;
                    rasPixelsCur[3] = palette[imgPixels[x]].alpha;
                }

                rasPixels += raster->stride;
                imgPixels += image->stride;
            }
            break;
        }
        default:
        {
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
        }
    }
    else
    {
        RwUInt8 *imgPixels = image->cpPixels;
        RwUInt8 *rasPixels = raster->cpPixels;
        RwInt32 y, x;

        switch (format & rwRASTERFORMATPIXELFORMATMASK)
        {
        case rwRASTERFORMAT888:
        {
            for (y = 0; y < image->height; y++)
            {
                for (x = 0; x < image->width; x++)
                {
                    rasPixels[x * 3 + 0] = imgPixels[x * 4 + 0];
                    rasPixels[x * 3 + 1] = imgPixels[x * 4 + 1];
                    rasPixels[x * 3 + 2] = imgPixels[x * 4 + 2];
                }

                rasPixels += raster->stride;
                imgPixels += image->stride;
            }
            break;
        }
        case rwRASTERFORMAT8888:
        {
            for (y = 0; y < image->height; y++)
            {
                for (x = 0; x < image->width; x++)
                {
                    rasPixels[x * 4 + 0] = imgPixels[x * 4 + 0];
                    rasPixels[x * 4 + 1] = imgPixels[x * 4 + 1];
                    rasPixels[x * 4 + 2] = imgPixels[x * 4 + 2];
                    rasPixels[x * 4 + 3] = imgPixels[x * 4 + 3];
                }

                rasPixels += raster->stride;
                imgPixels += image->stride;
            }
            break;
        }
        default:
        {
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
        }
    }

    return TRUE;
}

static RwBool OpenGLRasterPalettisedSetFromImage(RwRaster *raster, RwImage *image)
{
    RwInt32 imageDepth = image->depth;
    RwUInt8 *OGLpal;
    RwRasterFormat format;
    RwInt32 rasterPalSize;
    RwUInt8 *imgPixels;
    RwInt32 i;

    format = (RwRasterFormat)RwRasterGetFormat(raster);
    OGLpal = raster->palette;
    imgPixels = image->cpPixels;
    rasterPalSize = (format & rwRASTERFORMATPAL4) ? 16 : 256;

    if ((format & rwRASTERFORMATPAL4) ? (imageDepth != 4) : (imageDepth != 8))
    {
        rwPalQuant palQuant;
        RwRGBA palette[256];

        _rwPalQuantInit(&palQuant);
        _rwPalQuantAddImage(&palQuant, image, 1.0f);
        _rwPalQuantResolvePalette(palette, rasterPalSize, &palQuant);
        _rwPalQuantMatchImage(raster->cpPixels, raster->stride, raster->depth, FALSE, &palQuant, image);

        switch (format & rwRASTERFORMATPIXELFORMATMASK)
        {
        case rwRASTERFORMAT888:
        {
            for (i = 0; i < rasterPalSize; i++)
            {
                OGLpal[i * 3 + 0] = palette[i].red;
                OGLpal[i * 3 + 1] = palette[i].green;
                OGLpal[i * 3 + 2] = palette[i].blue;
            }
            break;
        }
        case rwRASTERFORMAT8888:
        {
            for (i = 0; i < rasterPalSize; i++)
            {
                OGLpal[i * 4 + 0] = palette[i].red;
                OGLpal[i * 4 + 1] = palette[i].green;
                OGLpal[i * 4 + 2] = palette[i].blue;
                OGLpal[i * 4 + 3] = palette[i].alpha;
            }
            break;
        }
        default:
        {
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
        }

        _rwPalQuantTerm(&palQuant);
    }
    else
    {
        switch (format & rwRASTERFORMATPIXELFORMATMASK)
        {
        case rwRASTERFORMAT888:
        {
            for (i = 0; i < rasterPalSize; i++)
            {
                OGLpal[i * 3 + 0] = image->palette[i].red;
                OGLpal[i * 3 + 1] = image->palette[i].green;
                OGLpal[i * 3 + 2] = image->palette[i].blue;
            }
            break;
        }
        case rwRASTERFORMAT8888:
        {
            for (i = 0; i < rasterPalSize; i++)
            {
                OGLpal[i * 4 + 0] = image->palette[i].red;
                OGLpal[i * 4 + 1] = image->palette[i].green;
                OGLpal[i * 4 + 2] = image->palette[i].blue;
                OGLpal[i * 4 + 3] = image->palette[i].alpha;
            }
            break;
        }
        default:
        {
            RWERROR((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
        }

        memcpy(raster->cpPixels, imgPixels, image->width * image->height);
    }

    return TRUE;
}

RwBool _rwOpenGLRasterSetImage(void *rasterIn, void *imageIn, RwInt32 flags)
{
    RwRaster *raster = (RwRaster *)rasterIn;
    RwImage *image = (RwImage *)imageIn;
    RwBool status;
    RwRasterFormat format;
    RwBool alreadyPixelLocked = FALSE;
    RwBool alreadyPaletteLocked = FALSE;

    format = (RwRasterFormat)RwRasterGetFormat(raster);

    alreadyPixelLocked = raster->privateFlags & rwRASTERPIXELLOCKEDWRITE;
    if (!alreadyPixelLocked)
    {
        if (!RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH))
            return FALSE;
    }

    if (format & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8))
        status = OpenGLRasterPalettisedSetFromImage(raster, image);
    else
        status = OpenGLRasterNormalSetImage(raster, image);

    if (format & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8))
    {
        if (!alreadyPaletteLocked)
            RwRasterUnlockPalette(raster);
    }

    if (!alreadyPixelLocked)
        RwRasterUnlock(raster);

    return status;
}

RwBool _rwOpenGLRGBToPixel(void *pPixel, void *pCol, RwInt32 nFormat)
{
    RwRGBA *rpCol = (RwRGBA *)pCol;
    RwInt32 *npOut = (RwInt32 *)pPixel;

    switch (nFormat & rwRASTERFORMATPIXELFORMATMASK)
    {
    case rwRASTERFORMATDEFAULT:
    case rwRASTERFORMAT8888:
        *npOut = (rpCol->red << 24) | (rpCol->green << 16) | (rpCol->blue << 8) | rpCol->alpha;
        break;
    case rwRASTERFORMAT888:
        *npOut = (rpCol->red << 24) | (rpCol->green << 16) | (rpCol->blue << 8) | 0xff;
        break;
    default:
        RWERROR((E_RW_INVRASTERFORMAT));
        return FALSE;
    }

    return TRUE;
}

RwBool _rwOpenGLPixelToRGB(void *pRGB, void *pPixel, RwInt32 nFormat)
{
    RwRGBA *rpRGB = (RwRGBA *)pRGB;
    RwInt32 nPixel = *(RwInt32 *)pPixel;

    switch (nFormat & rwRASTERFORMATPIXELFORMATMASK)
    {
    case rwRASTERFORMATDEFAULT:
    case rwRASTERFORMAT8888:
        rpRGB->red = (RwUInt8)(nPixel >> 24);
        rpRGB->green = (RwUInt8)(nPixel >> 16);
        rpRGB->blue = (RwUInt8)(nPixel >> 8);
        rpRGB->alpha = (RwUInt8)nPixel;
        break;
    case rwRASTERFORMAT888:
        rpRGB->red = (RwUInt8)(nPixel >> 24);
        rpRGB->green = (RwUInt8)(nPixel >> 16);
        rpRGB->blue = (RwUInt8)(nPixel >> 8);
        rpRGB->alpha = 0xff;
        break;
    default:
        RWERROR((E_RW_INVRASTERFORMAT));
        return FALSE;
    }

    return TRUE;
}

static RwInt32 OpenGLFindMSB(RwInt32 nInt)
{
    RwInt32 nPos = -1;

    while (nInt)
    {
        nPos++;
        nInt >>= 1;
    }

    return nPos;
}

static void OpenGLImageFindFormat(RwImage *image, RwInt32 *format)
{
    RwInt32 width = image->width;
    RwInt32 height = image->height;
    RwInt32 depth = image->depth;
    RwInt32 stride = image->stride;
    RwUInt8 *pixels = image->cpPixels;
    RwInt32 x, y;

    if (depth == 4 || depth == 8)
    {
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            for (x = 0; x < width; x++)
            {
                if (palette[pixels[x]].alpha != 0xff)
                {
                    *format = rwRASTERFORMAT8888;
                    return;
                }
            }
            pixels += stride;
        }
    }
    else
    {
        for (y = 0; y < height; y++)
        {
            for (x = 0; x < width; x++)
            {
                RwRGBA *currPixel = &((RwRGBA *)pixels)[x];

                if (currPixel->alpha != 0xff)
                {
                    *format = rwRASTERFORMAT8888;
                    return;
                }
            }
            pixels += stride;
        }
    }

    *format = rwRASTERFORMAT888;
}

RwBool _rwOpenGLImageFindRasterFormat(void *pRaster, void *pImage, RwInt32 flags)
{
    RwRaster *rpRas = (RwRaster *)pRaster;
    RwImage *ipImage = (RwImage *)pImage;

    rpRas->width = ipImage->width;
    rpRas->height = ipImage->height;
    rpRas->depth = 0;

    if (!_rwOpenGLGetRasterFormat(NULL, rpRas, flags))
        return FALSE;

    switch (rpRas->cType)
    {
    case rwRASTERTYPETEXTURE:
    {
        RwInt32 format;
        RwInt32 maxTexSize = _rwOpenGLGetMaxSupportedTextureSize();

        if (rpRas->width > maxTexSize)
            rpRas->width = maxTexSize;
        if (rpRas->height > maxTexSize)
            rpRas->height = maxTexSize;

        rpRas->width = 1 << OpenGLFindMSB(rpRas->width);
        rpRas->height = 1 << OpenGLFindMSB(rpRas->height);

        OpenGLImageFindFormat(ipImage, &format);
        rpRas->cFormat = (RwUInt8)((format | (flags & (rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP))) >> 8);

        return TRUE;
    }
    case rwRASTERTYPENORMAL:
    {
        RwInt32 maxTexSize = _rwOpenGLGetMaxSupportedTextureSize();

        if (rpRas->width > maxTexSize)
            rpRas->width = maxTexSize;
        if (rpRas->height > maxTexSize)
            rpRas->height = maxTexSize;

        return TRUE;
    }
    case rwRASTERTYPEZBUFFER:
    case rwRASTERTYPECAMERA:
        return TRUE;
    default:
        RWERROR((E_RW_INVRASTERFORMAT));
        return FALSE;
    }
}
