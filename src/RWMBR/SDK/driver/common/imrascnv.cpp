// Image and raster pixel conversions shared by the drivers.
#include "imrascnv.h"
#include "../../src/plcore/batypes.h"

void _rwRGBAFromImage8(RwRGBA *colOut, const RwUInt8 *pixel, const RwImage *image, RwInt32 size)
{
    RwInt32 red, green, blue, alpha;
    RwInt32 y, x;
    RwRGBA *palette = image->palette;
    RwInt32 useSize = 1 << size;
    // Lines 109-112 of the original: the four sums are zeroed as statements (no rows of their own).
    red = 0;
    green = 0;
    blue = 0;
    alpha = 0;
    for (y = 0; y < useSize; y++)
    {
        const RwUInt8 *cur = pixel;

        for (x = 0; x < useSize; x++)
        {
            // cur is bumped (LSR folds it into pixel + x, so it keeps no location); indexing it with x gives
            // other phis and registers for the four sums.
            const RwRGBA *colIn = &palette[*cur++];

            red += colIn->red;
            green += colIn->green;
            blue += colIn->blue;
            alpha += colIn->alpha;
        }

        pixel += image->stride;
    }

    size *= 2;

    colOut->red = (RwUInt8)(red >> size);
    colOut->green = (RwUInt8)(green >> size);
    colOut->blue = (RwUInt8)(blue >> size);
    colOut->alpha = (RwUInt8)(alpha >> size);
}

void _rwRGBAFromImage32(RwRGBA *colOut, const RwUInt8 *pixel, const RwImage *image, RwInt32 size)
{
    RwInt32 red = 0, green = 0, blue = 0, alpha = 0;
    RwInt32 x, y;

    for (y = 0; y < (1 << size); y++)
    {
        for (x = 0; x < (1 << size); x++)
        {
            const RwRGBA *col = &((const RwRGBA *)pixel)[x];

            red += col->red;
            green += col->green;
            blue += col->blue;
            alpha += col->alpha;
        }
        pixel += image->stride;
    }

    colOut->red = (RwUInt8)(red >> (size * 2));
    colOut->green = (RwUInt8)(green >> (size * 2));
    colOut->blue = (RwUInt8)(blue >> (size * 2));
    colOut->alpha = (RwUInt8)(alpha >> (size * 2));
}

static const mipmapPixFn mipmapPixFns[32] = {
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, _rwRGBAFromImage8,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, _rwRGBAFromImage32,
};

rwImageAlphaType _rwImageFindAlphaType(RwImage *image)
{
    // Locals as the DWARF declares them (y, x; masked; width, height, stride); the loops walk pointers (cpInCur,
    // rpInCur), so the counters stay 32-bit on arm64
    RwInt32 y, x;
    RwBool masked = FALSE;
    RwInt32 width, height, stride;

    width = image->width;
    height = image->height;
    stride = image->stride;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwUInt8 *imagePixels = image->cpPixels;
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            RwUInt8 *cpInCur = imagePixels;

            for (x = 0; x < width; x++)
            {
                RwUInt8 alpha = palette[*cpInCur].alpha;

                if (alpha < 0xf0)
                {
                    if (alpha > 0x0f)
                        return rwIMAGEALPHA_SMOOTH;
                    masked = TRUE;
                }
                cpInCur++;
            }
            imagePixels += stride;
        }
        break;
    }
    case 32:
    {
        RwUInt8 *imagePixels = image->cpPixels;

        for (y = 0; y < height; y++)
        {
            RwRGBA *rpInCur = (RwRGBA *)imagePixels;

            for (x = 0; x < width; x++)
            {
                RwUInt8 alpha = rpInCur->alpha;

                if (alpha != 0xff)
                {
                    if (alpha > 0x0f)
                        return rwIMAGEALPHA_SMOOTH;
                    masked = TRUE;
                }
                rpInCur++;
            }
            imagePixels += stride;
        }
        break;
    }
    }

    if (masked)
        return rwIMAGEALPHA_MASKED;

    return rwIMAGEALPHA_OPAQUE;
}

RwInt32 _rwImageFindNearestPaletteColor(RwRGBA *palette, RwRGBA *color, RwInt32 palSize)
{
    RwInt32 i;
    RwInt32 nearestDist = 0x7fffffff;
    RwInt32 nearest = 0;

    for (i = 0; i < palSize; i++)
    {
        RwRGBA diff;
        RwInt32 dist;

        diff.red = color->red - palette[i].red;
        diff.green = color->green - palette[i].green;
        diff.blue = color->blue - palette[i].blue;
        diff.alpha = color->alpha - palette[i].alpha;

        dist = diff.red * diff.red * 30 + diff.green * diff.green * 59 + diff.blue * diff.blue * 11 +
               diff.alpha * diff.alpha * 50;
        if (dist < nearestDist)
        {
            nearest = i;
            nearestDist = dist;
        }
    }

    return nearest;
}

RwImage *_rwImageSetFromRaster8888(RwImage *image, RwUInt8 *rasPixels, RwInt32 rasStride)
{
    RwInt32 x, y, width, height;
    RwUInt8 *imagePixels;
    RwInt32 imageStride;

    width = image->width;
    height = image->height;
    imagePixels = image->cpPixels;
    imageStride = image->stride;

    for (y = 0; y < height; y++)
    {
        RwRGBA *rpOut = (RwRGBA *)imagePixels;
        RwUInt32 *npIn = (RwUInt32 *)rasPixels;

        for (x = 0; x < width; x++)
        {
            RwUInt32 pixel = *npIn++;

            rpOut->alpha = (RwUInt8)(pixel >> 16);
            rpOut->red = (RwUInt8)(pixel >> 8);
            rpOut->green = (RwUInt8)(pixel >> 8);
            rpOut->blue = (RwUInt8)(pixel);
            rpOut++;
        }

        imagePixels += imageStride;
        rasPixels += rasStride;
    }

    return image;
}

RwImage *_rwImageSetFromRaster888(RwImage *image, RwUInt8 *rasPixels, RwInt32 rasStride)
{
    RwInt32 x, y, width, height;
    RwUInt8 *imagePixels;
    RwInt32 imageStride;

    width = image->width;
    height = image->height;
    imagePixels = image->cpPixels;
    imageStride = image->stride;

    for (y = 0; y < height; y++)
    {
        RwRGBA *rpOut = (RwRGBA *)imagePixels;
        RwUInt32 *npIn = (RwUInt32 *)rasPixels;

        for (x = 0; x < width; x++)
        {
            RwUInt32 pixel = *npIn++;

            rpOut->alpha = (RwUInt8)(0xff);
            rpOut->red = (RwUInt8)(pixel >> 8);
            rpOut->green = (RwUInt8)(pixel >> 8);
            rpOut->blue = (RwUInt8)(pixel);
            rpOut++;
        }

        imagePixels += imageStride;
        rasPixels += rasStride;
    }

    return image;
}

RwImage *_rwImageSetFromRaster4444(RwImage *image, RwUInt8 *rasPixels, RwInt32 rasStride)
{
    RwInt32 x, y, width, height;
    RwUInt8 *imagePixels;
    RwInt32 imageStride;

    width = image->width;
    height = image->height;
    imagePixels = image->cpPixels;
    imageStride = image->stride;

    for (y = 0; y < height; y++)
    {
        RwRGBA *rpOut = (RwRGBA *)imagePixels;
        RwUInt16 *npIn = (RwUInt16 *)rasPixels;

        for (x = 0; x < width; x++)
        {
            RwUInt16 inPixel = *npIn++;
            RwUInt32 pixelAs8888;

            rpOut->blue = (RwUInt8)(inPixel << 4);
            rpOut->red = (RwUInt8)(inPixel & 0xf0);
            rpOut->green = (RwUInt8)(inPixel & 0xf0);
            rpOut->alpha = (RwUInt8)((inPixel >> 4) & 0xf0);
            rpOut++;
        }

        imagePixels += imageStride;
        rasPixels += rasStride;
    }

    return image;
}

RwImage *_rwImageSetFromRaster1555(RwImage *image, RwUInt8 *rasPixels, RwInt32 rasStride)
{
    RwInt32 x, y, width, height;
    RwUInt8 *imagePixels;
    RwInt32 imageStride;

    width = image->width;
    height = image->height;
    imagePixels = image->cpPixels;
    imageStride = image->stride;

    for (y = 0; y < height; y++)
    {
        RwRGBA *rpOut = (RwRGBA *)imagePixels;
        RwUInt16 *npIn = (RwUInt16 *)rasPixels;

        for (x = 0; x < width; x++)
        {
            RwUInt16 pixel = *npIn++;

            rpOut->blue = (RwUInt8)(pixel << 3);
            rpOut->red = (RwUInt8)((pixel >> 7) & 0xf8);
            rpOut->alpha = (RwUInt8)((pixel & 0x8000) ? 0xff : 0x00);
            rpOut->green = (RwUInt8)((pixel >> 2) & 0xf8);
            rpOut++;
        }

        imagePixels += imageStride;
        rasPixels += rasStride;
    }

    return image;
}

RwImage *_rwImageSetFromRaster565(RwImage *image, RwUInt8 *rasPixels, RwInt32 rasStride)
{
    RwInt32 x, y, width, height;
    RwUInt8 *imagePixels;
    RwInt32 imageStride;

    width = image->width;
    height = image->height;
    imagePixels = image->cpPixels;
    imageStride = image->stride;

    for (y = 0; y < height; y++)
    {
        RwRGBA *rpOut = (RwRGBA *)imagePixels;
        RwUInt16 *npIn = (RwUInt16 *)rasPixels;

        for (x = 0; x < width; x++)
        {
            RwUInt16 pixel = *npIn++;

            rpOut->blue = (RwUInt8)(pixel << 3);
            rpOut->red = (RwUInt8)((pixel >> 8) & 0xf8);
            rpOut->green = (RwUInt8)((pixel >> 3) & 0xfc);
            rpOut->alpha = (RwUInt8)(0xff);
            rpOut++;
        }

        imagePixels += imageStride;
        rasPixels += rasStride;
    }

    return image;
}

RwBool _rwMipmapRasterSetFromImage8888(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image, RwInt32 level)
{
    mipmapPixFn getMipmapTexel;
    RwUInt8 *imagePixels;
    RwInt32 x, y, targetWidth, targetHeight, xStep, yStep;

    getMipmapTexel = mipmapPixFns[image->depth - 1];
    imagePixels = image->cpPixels;
    targetHeight = image->height >> level;
    targetWidth = image->width >> level;
    yStep = image->stride << level;
    xStep = 1 << level;

    for (y = 0; y < targetHeight; y++)
    {
        RwUInt8 *inCur = imagePixels;
        RwUInt32 *outCur = (RwUInt32 *)rasPixels;

        for (x = 0; x < targetWidth; x++)
        {
            RwRGBA colOut;

            getMipmapTexel(&colOut, inCur, image, level);
            *outCur++ = (RwUInt32)((colOut.alpha << 24) | (colOut.red << 16) | (colOut.green << 8) | colOut.blue);
            inCur += xStep;
        }

        imagePixels += yStep;
        rasPixels += rasStride;
    }

    return TRUE;
}

RwBool _rwMipmapRasterSetFromImage888(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image, RwInt32 level)
{
    mipmapPixFn getMipmapTexel;
    RwUInt8 *imagePixels;
    RwInt32 x, y, targetWidth, targetHeight, xStep, yStep;

    getMipmapTexel = mipmapPixFns[image->depth - 1];
    imagePixels = image->cpPixels;
    targetHeight = image->height >> level;
    targetWidth = image->width >> level;
    yStep = image->stride << level;
    xStep = 1 << level;

    for (y = 0; y < targetHeight; y++)
    {
        RwUInt8 *inCur = imagePixels;
        RwUInt32 *outCur = (RwUInt32 *)rasPixels;

        for (x = 0; x < targetWidth; x++)
        {
            RwRGBA colOut;

            getMipmapTexel(&colOut, inCur, image, level);
            *outCur++ = (RwUInt32)((colOut.red << 16) | (colOut.green << 8) | colOut.blue | 0xff000000);
            inCur += xStep;
        }

        imagePixels += yStep;
        rasPixels += rasStride;
    }

    return TRUE;
}

RwBool _rwMipmapRasterSetFromImage4444(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image, RwInt32 level)
{
    mipmapPixFn getMipmapTexel;
    RwUInt8 *imagePixels;
    RwInt32 x, y, targetWidth, targetHeight, xStep, yStep;

    getMipmapTexel = mipmapPixFns[image->depth - 1];
    imagePixels = image->cpPixels;
    targetHeight = image->height >> level;
    targetWidth = image->width >> level;
    yStep = image->stride << level;
    xStep = 1 << level;

    for (y = 0; y < targetHeight; y++)
    {
        RwUInt8 *inCur = imagePixels;
        RwUInt16 *outCur = (RwUInt16 *)rasPixels;

        for (x = 0; x < targetWidth; x++)
        {
            RwRGBA colOut;

            getMipmapTexel(&colOut, inCur, image, level);
            *outCur++ = (RwUInt16)(((colOut.alpha << 8) & 0xf000) | ((colOut.red << 4) & 0xf00) |
                                   (colOut.green & 0xf0) | (colOut.blue >> 4));
            inCur += xStep;
        }

        imagePixels += yStep;
        rasPixels += rasStride;
    }

    return TRUE;
}

RwBool _rwMipmapRasterSetFromImage1555(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image, RwInt32 level)
{
    mipmapPixFn getMipmapTexel;
    RwUInt8 *imagePixels;
    RwInt32 x, y, targetWidth, targetHeight, xStep, yStep;

    getMipmapTexel = mipmapPixFns[image->depth - 1];
    imagePixels = image->cpPixels;
    targetHeight = image->height >> level;
    targetWidth = image->width >> level;
    yStep = image->stride << level;
    xStep = 1 << level;

    for (y = 0; y < targetHeight; y++)
    {
        RwUInt8 *inCur = imagePixels;
        RwUInt16 *outCur = (RwUInt16 *)rasPixels;

        for (x = 0; x < targetWidth; x++)
        {
            RwRGBA colOut;

            getMipmapTexel(&colOut, inCur, image, level);
            *outCur++ = (RwUInt16)(((colOut.alpha << 8) & 0x8000) | ((colOut.red << 7) & 0x7c00) |
                                   ((colOut.green << 2) & 0x3e0) | (colOut.blue >> 3));
            inCur += xStep;
        }

        imagePixels += yStep;
        rasPixels += rasStride;
    }

    return TRUE;
}

RwBool _rwMipmapRasterSetFromImage565(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image, RwInt32 level)
{
    mipmapPixFn getMipmapTexel;
    RwUInt8 *imagePixels;
    RwInt32 x, y, targetWidth, targetHeight, xStep, yStep;

    getMipmapTexel = mipmapPixFns[image->depth - 1];
    imagePixels = image->cpPixels;
    targetHeight = image->height >> level;
    targetWidth = image->width >> level;
    yStep = image->stride << level;
    xStep = 1 << level;

    for (y = 0; y < targetHeight; y++)
    {
        RwUInt8 *inCur = imagePixels;
        RwUInt16 *outCur = (RwUInt16 *)rasPixels;

        for (x = 0; x < targetWidth; x++)
        {
            RwRGBA colOut;

            getMipmapTexel(&colOut, inCur, image, level);
            *outCur++ = (RwUInt16)(((colOut.red << 8) & 0xf800) | ((colOut.green << 3) & 0x7e0) | (colOut.blue >> 3));
            inCur += xStep;
        }

        imagePixels += yStep;
        rasPixels += rasStride;
    }

    return TRUE;
}

RwBool _rwRasterSetFromImage8888(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image)
{
    RwInt32 width = image->width, height = image->height, y, x;
    RwUInt8 *imagePixels = image->cpPixels;
    RwInt32 imageStride = image->stride;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            RwUInt32 *npOut = (RwUInt32 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                RwRGBA *rpIn = &palette[imagePixels[x]];

                npOut[x] = (RwUInt32)((rpIn->alpha << 24) | (rpIn->red << 16) | (rpIn->green << 8) | rpIn->blue);
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    case 32:
    {
        for (y = 0; y < height; y++)
        {
            RwRGBA *rpIn = (RwRGBA *)imagePixels;
            RwUInt32 *npOut = (RwUInt32 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                *npOut++ = (RwUInt32)((rpIn->alpha << 24) | (rpIn->red << 16) | (rpIn->green << 8) | rpIn->blue);
                rpIn++;
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    default:
    {
        return FALSE;
    }
    }

    return TRUE;
}

RwBool _rwRasterSetFromImage888(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image)
{
    RwInt32 width = image->width, height = image->height, y, x;
    RwUInt8 *imagePixels = image->cpPixels;
    RwInt32 imageStride = image->stride;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            RwUInt32 *npOut = (RwUInt32 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                RwRGBA *rpIn = &palette[imagePixels[x]];

                npOut[x] = (RwUInt32)((rpIn->red << 16) | (rpIn->green << 8) | rpIn->blue | 0xff000000);
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    case 32:
    {
        for (y = 0; y < height; y++)
        {
            RwRGBA *rpIn = (RwRGBA *)imagePixels;
            RwUInt32 *npOut = (RwUInt32 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                *npOut++ = (RwUInt32)((rpIn->red << 16) | (rpIn->green << 8) | rpIn->blue | 0xff000000);
                rpIn++;
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    default:
    {
        return FALSE;
    }
    }

    return TRUE;
}

RwBool _rwRasterSetFromImage4444(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image)
{
    RwInt32 width = image->width, height = image->height, y, x;
    RwUInt8 *imagePixels = image->cpPixels;
    RwInt32 imageStride = image->stride;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            RwUInt16 *npOut = (RwUInt16 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                RwRGBA *rpIn = &palette[imagePixels[x]];

                npOut[x] = (RwUInt16)(((rpIn->alpha << 8) & 0xf000) | ((rpIn->red << 4) & 0xf00) |
                                      (rpIn->green & 0xf0) | (rpIn->blue >> 4));
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    case 32:
    {
        for (y = 0; y < height; y++)
        {
            RwRGBA *rpIn = (RwRGBA *)imagePixels;
            RwUInt16 *npOut = (RwUInt16 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                *npOut++ = (RwUInt16)(((rpIn->alpha << 8) & 0xf000) | ((rpIn->red << 4) & 0xf00) |
                                      (rpIn->green & 0xf0) | (rpIn->blue >> 4));
                rpIn++;
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    default:
    {
        return FALSE;
    }
    }

    return TRUE;
}

RwBool _rwRasterSetFromImage1555(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image)
{
    RwInt32 width = image->width, height = image->height, y, x;
    RwUInt8 *imagePixels = image->cpPixels;
    RwInt32 imageStride = image->stride;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            RwUInt16 *npOut = (RwUInt16 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                RwRGBA *rpIn = &palette[imagePixels[x]];

                npOut[x] = (RwUInt16)(((rpIn->alpha << 8) & 0x8000) | ((rpIn->red << 7) & 0x7c00) |
                                      ((rpIn->green << 2) & 0x3e0) | (rpIn->blue >> 3));
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    case 32:
    {
        for (y = 0; y < height; y++)
        {
            RwRGBA *rpIn = (RwRGBA *)imagePixels;
            RwUInt16 *npOut = (RwUInt16 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                *npOut++ = (RwUInt16)(((rpIn->alpha << 8) & 0x8000) | ((rpIn->red << 7) & 0x7c00) |
                                      ((rpIn->green << 2) & 0x3e0) | (rpIn->blue >> 3));
                rpIn++;
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    default:
    {
        return FALSE;
    }
    }

    return TRUE;
}

RwBool _rwRasterSetFromImage565(RwUInt8 *rasPixels, RwInt32 rasStride, RwImage *image)
{
    RwInt32 width = image->width, height = image->height, y, x;
    RwUInt8 *imagePixels = image->cpPixels;
    RwInt32 imageStride = image->stride;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++)
        {
            RwUInt16 *npOut = (RwUInt16 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                RwRGBA *rpIn = &palette[imagePixels[x]];

                npOut[x] = (RwUInt16)(((rpIn->red << 8) & 0xf800) | ((rpIn->green << 3) & 0x7e0) | (rpIn->blue >> 3));
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    case 32:
    {
        for (y = 0; y < height; y++)
        {
            RwRGBA *rpIn = (RwRGBA *)imagePixels;
            RwUInt16 *npOut = (RwUInt16 *)rasPixels;

            for (x = 0; x < width; x++)
            {
                *npOut++ = (RwUInt16)(((rpIn->red << 8) & 0xf800) | ((rpIn->green << 3) & 0x7e0) | (rpIn->blue >> 3));
                rpIn++;
            }

            rasPixels += rasStride;
            imagePixels += imageStride;
        }
        break;
    }
    default:
    {
        return FALSE;
    }
    }

    return TRUE;
}
