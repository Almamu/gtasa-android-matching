// Doesn't match yet: ImageResampleGetSpan matches.
// - RwImageResample is the right size; in the inlined ImageResampleGetAvgPixel loop the original adds
//   rrAdd + rrpCol (vadd q5, q7, q5) where ours adds rrpCol + rrAdd; writing RwRGBARealAdd(_rrpCol, &rrAdd, _rrpCol)
//   there changes the whole function's vectorization instead.
// - RwImageCreateResample is 130 bytes against 132: the original tests the resample result twice (once per path,
//   both on the destination image's register); ours merges the two tests.
#include "baresamp.h"
#include "plcore/bacolor.h"

// RenderWare's fixed point helpers (macros, not in the DWARF)
#define rwFIXEDINTPART(f) ((f) >> 16)
#define rwFIXEDTOREAL(f) ((RwReal)(f) * ((RwReal)(1.0 / 65536.0)))

static void ImageResampleGetSpan(const RwImage *_image, RwFixed _nStartX, RwFixed _nEndX, RwFixed _nY,
                                 RwRGBAReal *_rrpCol)
{
    RwReal nArea;
    RwReal nScale;
    RwRGBA *rpSpan;

    nArea = rwFIXEDTOREAL(_nEndX - _nStartX);
    rpSpan = ((RwRGBA *)(_image->cpPixels + (_image->stride * rwFIXEDINTPART(_nY)))) + rwFIXEDINTPART(_nStartX);

    if (rwFIXEDINTPART(_nStartX) == rwFIXEDINTPART(_nEndX))
    {
        RwRGBARealFromRwRGBA(_rrpCol, rpSpan);
        RwRGBARealScale(_rrpCol, _rrpCol, nArea);
    }
    else
    {
        RwRGBAReal rrAdd;
        RwFixed nPos;

        nPos = (rwFIXEDINTPART(_nStartX) << 16) + 0x10000;
        RwRGBARealFromRwRGBA(_rrpCol, rpSpan);
        RwRGBARealScale(_rrpCol, _rrpCol, rwFIXEDTOREAL(nPos - _nStartX));

        rpSpan++;
        RwRGBARealFromRwRGBA(&rrAdd, rpSpan);
        while (rwFIXEDINTPART(nPos) != rwFIXEDINTPART(_nEndX))
        {
            RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
            nPos += 0x10000;
            rpSpan++;
            RwRGBARealFromRwRGBA(&rrAdd, rpSpan);
        }

        RwRGBARealScale(&rrAdd, &rrAdd, rwFIXEDTOREAL(_nEndX - nPos));
        RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
    }

    nScale = ((RwReal)1) / nArea;
    RwRGBARealScale(_rrpCol, _rrpCol, nScale);
}

static void ImageResampleGetAvgPixel(const RwImage *_image, RwFixed _nXStart, RwFixed _nXEnd, RwFixed _nYStart,
                                     RwFixed __nYEnd, RwRGBAReal *_rrpCol)
{
    RwReal nArea;
    RwReal nScale;

    nArea = rwFIXEDTOREAL(__nYEnd - _nYStart);

    if (rwFIXEDINTPART(_nYStart) == rwFIXEDINTPART(__nYEnd))
    {
        ImageResampleGetSpan(_image, _nXStart, _nXEnd, _nYStart, _rrpCol);
        RwRGBARealScale(_rrpCol, _rrpCol, nArea);
    }
    else
    {
        RwRGBAReal rrAdd;
        RwFixed nPos;

        ImageResampleGetSpan(_image, _nXStart, _nXEnd, _nYStart, _rrpCol);
        nPos = (rwFIXEDINTPART(_nYStart) << 16) + 0x10000;
        RwRGBARealScale(_rrpCol, _rrpCol, rwFIXEDTOREAL(nPos - _nYStart));

        ImageResampleGetSpan(_image, _nXStart, _nXEnd, nPos, &rrAdd);
        while (rwFIXEDINTPART(nPos) != rwFIXEDINTPART(__nYEnd))
        {
            RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
            nPos += 0x10000;
            ImageResampleGetSpan(_image, _nXStart, _nXEnd, nPos, &rrAdd);
        }

        RwRGBARealScale(&rrAdd, &rrAdd, rwFIXEDTOREAL(__nYEnd - nPos));
        RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
    }

    nScale = ((RwReal)1) / nArea;
    RwRGBARealScale(_rrpCol, _rrpCol, nScale);
}

RwImage *RwImageResample(RwImage *dstImage, const RwImage *srcImage)
{
    RwInt32 nX, nY;
    RwFixed nXPos, nYPos;
    RwFixed nXDelta, nYDelta;
    RwInt32 dstWidth, dstHeight;
    RwInt32 srcWidth, srcHeight;

    dstWidth = dstImage->width;
    dstHeight = dstImage->height;
    srcWidth = srcImage->width;
    srcHeight = srcImage->height;

    dstImage->flags |= (srcImage->flags & rwIMAGEGAMMACORRECTED);

    nXDelta = (RwFixed)(((RwReal)srcWidth / (RwReal)dstWidth) * ((RwReal)65536));
    nYDelta = (RwFixed)(((RwReal)srcHeight / (RwReal)dstHeight) * ((RwReal)65536));

    nYPos = 0;
    for (nY = 0; nY < dstHeight; nY++)
    {
        RwRGBA *const rpDstSpan = (RwRGBA *)(dstImage->cpPixels + (dstImage->stride * nY));

        nXPos = 0;
        for (nX = 0; nX < dstWidth; nX++)
        {
            RwRGBAReal rrCol;

            ImageResampleGetAvgPixel(srcImage, nXPos, nXPos + nXDelta - 1, nYPos, nYPos + nYDelta - 1, &rrCol);

            {
                RwInt32 quantize;

                quantize = (RwInt32)(rrCol.red * ((RwReal)255) + ((RwReal)0.5));
                rpDstSpan[nX].red = (RwUInt8)quantize;
                quantize = (RwInt32)(rrCol.green * ((RwReal)255) + ((RwReal)0.5));
                rpDstSpan[nX].green = (RwUInt8)quantize;
                quantize = (RwInt32)(rrCol.blue * ((RwReal)255) + ((RwReal)0.5));
                rpDstSpan[nX].blue = (RwUInt8)quantize;
                quantize = (RwInt32)(rrCol.alpha * ((RwReal)255) + ((RwReal)0.5));
                rpDstSpan[nX].alpha = (RwUInt8)quantize;
            }

            nXPos += nXDelta;
        }

        nYPos += nYDelta;
    }

    return dstImage;
}

RwImage *RwImageCreateResample(const RwImage *srcImage, RwInt32 width, RwInt32 height)
{
    RwImage *dstImage;

    dstImage = RwImageCreate(width, height, 32);
    if (dstImage)
    {
        if (RwImageAllocatePixels(dstImage))
        {
            if (srcImage->depth == 32)
            {
                if (RwImageResample(dstImage, srcImage))
                {
                    return dstImage;
                }
            }
            else
            {
                RwImage *ipUse;

                ipUse = RwImageCreate(srcImage->width, srcImage->height, 32);
                if (ipUse)
                {
                    if (RwImageAllocatePixels(ipUse))
                    {
                        RwImage *result;

                        RwImageCopy(ipUse, srcImage);
                        result = RwImageResample(dstImage, ipUse);
                        RwImageFreePixels(ipUse);
                        RwImageDestroy(ipUse);

                        if (result)
                        {
                            return result;
                        }

                        RwImageFreePixels(dstImage);
                        RwImageDestroy(dstImage);
                        return NULL;
                    }

                    RwImageDestroy(ipUse);
                }
            }

            RwImageFreePixels(dstImage);
        }

        RwImageDestroy(dstImage);
    }

    return NULL;
}
