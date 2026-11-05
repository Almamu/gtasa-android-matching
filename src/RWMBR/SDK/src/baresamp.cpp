#include "baresamp.h"
#include "plcore/bacolor.h"

// RenderWare's fixed point helpers (macros, not in the DWARF)
#define rwFIXEDINTPART(f) ((f) >> 16)
#define rwFIXEDTOREAL(f) ((RwReal)(f) * ((RwReal)(1.0 / 65536.0)))

// ImageResampleGetSpan: nScale is assigned in each case (its arm64 location list has four ranges: nArea's register in
// the single-pixel case, then the first and the last pixel's scales, then 1 / nArea), and nPos is initialised where
// declared (line 92's column). arm64 still differs (552 bytes against 560): the loop header needs rpSpan's phi before
// nPos's (an IR edit of the -O2 output that gives the original's bytes), and LoopRotate builds the header's phis in the
// reverse of the old header's order, which has nPos's last (mem2reg's order). With nScale assigned once, an unused
// local declared after nPos (a quick-path alloca for mem2reg) reverses that, but Reassociate then ranks nPos's phi one
// lower and the tail's red fmadd swaps its operands; with nScale assigned four times the trick doesn't apply at all.
// A clue for the source: the original's arm64 location list for rpSpan has `w12 + 4` at the end of the entry block
// (then w12 again in both branches), a dbg.value LLVM 5 only writes when InstCombine erases a dead `rpSpan + 1`
// (salvageDebugInfo): the original had an `rpSpan + 1` whose dbg.value sat in the entry block (ours has none).
static void ImageResampleGetSpan(const RwImage *_image, RwFixed _nStartX, RwFixed _nEndX, RwFixed _nY,
                                 RwRGBAReal *_rrpCol)
{
    RwReal nArea;
    RwReal nScale;
    RwRGBA *rpSpan;

    nArea = rwFIXEDTOREAL(_nEndX - _nStartX);
    rpSpan = ((RwRGBA *)((rwFIXEDINTPART(_nY) * _image->stride) + _image->cpPixels)) + rwFIXEDINTPART(_nStartX);

    if (rwFIXEDINTPART(_nStartX) == rwFIXEDINTPART(_nEndX))
    {
        RwRGBARealFromRwRGBA(_rrpCol, rpSpan);
        nScale = nArea;
        RwRGBARealScale(_rrpCol, _rrpCol, nScale);
    }
    else
    {
        RwRGBAReal rrAdd;
        RwFixed nPos = (rwFIXEDINTPART(_nStartX) << 16) + 0x10000;

        RwRGBARealFromRwRGBA(_rrpCol, rpSpan);
        nScale = rwFIXEDTOREAL(nPos - _nStartX);
        RwRGBARealScale(_rrpCol, _rrpCol, nScale);

        rpSpan++;
        RwRGBARealFromRwRGBA(&rrAdd, rpSpan);
        while (rwFIXEDINTPART(nPos) != rwFIXEDINTPART(_nEndX))
        {
            RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
            rpSpan++;
            RwRGBARealFromRwRGBA(&rrAdd, rpSpan);
            nPos += 0x10000;
        }

        nScale = rwFIXEDTOREAL(_nEndX - nPos);
        RwRGBARealScale(&rrAdd, &rrAdd, nScale);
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

        while (rwFIXEDINTPART(nPos) != rwFIXEDINTPART(__nYEnd))
        {
            ImageResampleGetSpan(_image, _nXStart, _nXEnd, nPos, &rrAdd);
            RwRGBARealAdd(_rrpCol, &rrAdd, _rrpCol);

            nPos += 0x10000;
        }

        ImageResampleGetSpan(_image, _nXStart, _nXEnd, nPos, &rrAdd);
        nScale = rwFIXEDTOREAL(__nYEnd - nPos);
        RwRGBARealScale(&rrAdd, &rrAdd, nScale);
        RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
    }

    nScale = ((RwReal)1) / nArea;
    RwRGBARealScale(_rrpCol, _rrpCol, nScale);
}

RwImage *RwImageResample(RwImage *dstImage, const RwImage *srcImage)
{
    RwInt32 nX, nY;
    RwFixed nXPos;
    RwFixed nXDelta;
    RwFixed nYPos;
    RwFixed nYDelta;
    RwInt32 dstWidth, dstHeight;
    RwInt32 srcWidth, srcHeight;

    dstWidth = dstImage->width;
    dstHeight = dstImage->height;
    srcWidth = srcImage->width;
    srcHeight = srcImage->height;

    dstImage->flags |= (srcImage->flags & rwIMAGEGAMMACORRECTED);

    nXDelta = (RwInt32)(((RwReal)srcWidth / (RwReal)dstWidth) * ((RwReal)65536));
    nYDelta = (RwInt32)(((RwReal)srcHeight / (RwReal)dstHeight) * ((RwReal)65536));

    nYPos = 0;
    for (nY = 0; nY < dstHeight; nY++)
    {
        RwRGBA *const rpDstSpan = (RwRGBA *)((dstImage->stride * nY) + dstImage->cpPixels);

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
    if (!dstImage)
    {
        return NULL;
    }

    if (!RwImageAllocatePixels(dstImage))
    {
        RwImageDestroy(dstImage);
        return NULL;
    }

    if (srcImage->depth != 32)
    {
        RwImage *ipUse;

        ipUse = RwImageCreate(srcImage->width, srcImage->height, 32);
        if (!ipUse)
        {
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }

        if (!RwImageAllocatePixels(ipUse))
        {
            RwImageDestroy(ipUse);
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }

        RwImageCopy(ipUse, srcImage);
        if (!RwImageResample(dstImage, ipUse))
        {
            RwImageFreePixels(ipUse);
            RwImageDestroy(ipUse);
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }

        RwImageFreePixels(ipUse);
        RwImageDestroy(ipUse);
    }
    else
    {
        if (!RwImageResample(dstImage, srcImage))
        {
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
    }

    return dstImage;
}
