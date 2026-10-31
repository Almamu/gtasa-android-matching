// Doesn't match yet: 35 of 37 functions match (with their data).
// - RwImageCopy is 356 bytes against 354 (360 before the wip sweep of 2026-10-28, which wrote ImageStraightCopy's
//   palette test over two lines, `dest->palette && source->palette &&` / `(depth <= 8)`, as the line table has it:
//   2209 for both palettes, 2210 for the depth). What's left: the original keeps the source image in r9 (ours in r12, spilled) and
//   doesn't reload the destination height inside ImageStraightCopy's row loop; its flags update is two statements
//   (`&= ~rwIMAGEGAMMACORRECTED` then `|= source & rwIMAGEGAMMACORRECTED`, as here).
// - ImagePathForAllFullNames is the same size; only register allocation differs (the error code lives in r8, and
//   the original spills `filename` right after the _rwpathisabsolute call). Its double rwstrchr call is what the
//   original does (the first result is unused).
#include "baimage.h"
#include "plcore/babinary.h"
#include "plcore/baerr.h"
#include "plcore/balibtyp.h"
#include "plcore/batype.h"
#include <math.h>
#include <string.h>

// defined in the OS layer
RwBool _rwpathisabsolute(const RwChar *path);

#define RWIMAGEGLOBAL(var) (RWPLUGINOFFSET(rwImageGlobals, RwEngineInstance, imageModule.globalsOffset)->var)

static RwInt32 _rwImageFreeListBlockSize = 128;
static RwInt32 _rwImageFreeListPreallocBlocks = 1;
static RwFreeList _rwImageFreeList;

static RwInt32 _rwImageFormatFreeListPreallocBlocks = 1;
static RwFreeList _rwImageFormatFreeList;

static RwPluginRegistry imageTKList = {sizeof(RwImage), sizeof(RwImage), 0, 0, NULL, NULL};

static RwModuleInfo imageModule;

void RwImageSetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rwImageFreeListBlockSize = blockSize;
    _rwImageFreeListPreallocBlocks = numBlocksToPrealloc;
}

void RwImageFormatSetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rwImageFormatFreeListPreallocBlocks = numBlocksToPrealloc;
}

void *_rwImageOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    imageModule.globalsOffset = offset;

    RWIMAGEGLOBAL(imageFreeList) =
        RwFreeListCreateAndPreallocateSpace(imageTKList.sizeOfStruct, _rwImageFreeListBlockSize, sizeof(RwUInt32),
                                            _rwImageFreeListPreallocBlocks, &_rwImageFreeList);
    if (!RWIMAGEGLOBAL(imageFreeList))
    {
        return NULL;
    }

    RWIMAGEGLOBAL(imageFormatFreeList) =
        RwFreeListCreateAndPreallocateSpace(sizeof(rwImageFormat), _rwImageFreeListBlockSize, sizeof(RwUInt32),
                                            _rwImageFormatFreeListPreallocBlocks, &_rwImageFormatFreeList);
    if (!RWIMAGEGLOBAL(imageFormatFreeList))
    {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }

    RWIMAGEGLOBAL(imagePathSize) = 256;
    RWIMAGEGLOBAL(imagePath) = (RwChar *)RwMalloc(RWIMAGEGLOBAL(imagePathSize), 0);
    if (!RWIMAGEGLOBAL(imagePath))
    {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }

    RWIMAGEGLOBAL(imagePath)[0] = '\0';

    imageModule.numInstances++;

    RwImageSetGamma((RwReal)1);

    RWIMAGEGLOBAL(imageFormats) = NULL;

    RWIMAGEGLOBAL(scratchMemSize) = 256;
    RWIMAGEGLOBAL(scratchMem) = (RwUInt8 *)RwMalloc(RWIMAGEGLOBAL(scratchMemSize), 0);
    if (!RWIMAGEGLOBAL(scratchMem))
    {
        RwFree(RWIMAGEGLOBAL(imagePath));
        RWIMAGEGLOBAL(imagePath) = NULL;
        RWIMAGEGLOBAL(imagePathSize) = 0;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }

    return instance;
}

void *_rwImageClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWIMAGEGLOBAL(scratchMem))
    {
        RwFree(RWIMAGEGLOBAL(scratchMem));
        RWIMAGEGLOBAL(scratchMem) = NULL;
        RWIMAGEGLOBAL(scratchMemSize) = 0;
    }

    if (RWIMAGEGLOBAL(imagePath))
    {
        RwFree(RWIMAGEGLOBAL(imagePath));
        RWIMAGEGLOBAL(imagePath) = NULL;
        RWIMAGEGLOBAL(imagePathSize) = 0;
    }

    while (RWIMAGEGLOBAL(imageFormats))
    {
        rwImageFormat *format = RWIMAGEGLOBAL(imageFormats);

        RWIMAGEGLOBAL(imageFormats) = format->nextFormat;
        RwFreeListFree(RWIMAGEGLOBAL(imageFormatFreeList), format);
    }

    if (RWIMAGEGLOBAL(imageFormatFreeList))
    {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
    }

    if (RWIMAGEGLOBAL(imageFreeList))
    {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
    }

    imageModule.numInstances--;

    return instance;
}

static RwUInt8 *ImageGetScratchMem(RwInt32 size)
{
    if (size > RWIMAGEGLOBAL(scratchMemSize))
    {
        RwUInt8 *newBuf;

        if (RWIMAGEGLOBAL(scratchMem))
        {
            newBuf = (RwUInt8 *)RwRealloc(RWIMAGEGLOBAL(scratchMem), size, 0);
        }
        else
        {
            newBuf = (RwUInt8 *)RwMalloc(size, 0);
        }

        if (!newBuf)
        {
            RWERROR((E_RW_NOMEM, size));
            return NULL;
        }

        RWIMAGEGLOBAL(scratchMem) = newBuf;
        RWIMAGEGLOBAL(scratchMemSize) = size;
    }

    return RWIMAGEGLOBAL(scratchMem);
}

void _rwImageGammaUnCorrectArrayOfRGBA(RwRGBA *rgbaOut, RwRGBA *rgbaIn, RwInt32 numEls)
{
    const RwUInt8 *invGammaTab = RWIMAGEGLOBAL(invGammaTable);

    while (numEls--)
    {
        rgbaOut->red = invGammaTab[rgbaIn->red];
        rgbaOut->green = invGammaTab[rgbaIn->green];
        rgbaOut->blue = invGammaTab[rgbaIn->blue];
        rgbaOut->alpha = rgbaIn->alpha;

        rgbaIn++;
        rgbaOut++;
    }
}

void _rwImageGammaCorrectArrayOfRGBA(RwRGBA *rgbaOut, RwRGBA *rgbaIn, RwInt32 numEls)
{
    const RwUInt8 *gammaTab = RWIMAGEGLOBAL(gammaTable);

    while (numEls--)
    {
        rgbaOut->red = gammaTab[rgbaIn->red];
        rgbaOut->green = gammaTab[rgbaIn->green];
        rgbaOut->blue = gammaTab[rgbaIn->blue];
        rgbaOut->alpha = rgbaIn->alpha;

        rgbaIn++;
        rgbaOut++;
    }
}

RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth)
{
    RwImage *image;

    image = (RwImage *)RwFreeListAlloc(RWIMAGEGLOBAL(imageFreeList), 0);
    if (!image)
    {
        return NULL;
    }

    image->cpPixels = NULL;
    image->palette = NULL;
    image->flags = 0;
    image->width = width;
    image->height = height;
    image->depth = depth;

    _rwPluginRegistryInitObject(&imageTKList, image);

    return image;
}

RwBool RwImageDestroy(RwImage *image)
{
    if (image->flags & rwIMAGEALLOCATED)
    {
        RwImageFreePixels(image);
    }

    _rwPluginRegistryDeInitObject(&imageTKList, image);

    RwFreeListFree(RWIMAGEGLOBAL(imageFreeList), image);

    return TRUE;
}

RwImage *RwImageAllocatePixels(RwImage *image)
{
    const RwInt32 imageDepth = image->depth;
    RwUInt32 paletteSize;
    RwUInt32 pixelsSize;
    RwUInt32 totalSize;

    image->stride = ((image->width * ((imageDepth + 7) >> 3)) + 3) & ~3;

    paletteSize = 0;
    if (imageDepth == 4)
    {
        paletteSize = 16 * sizeof(RwRGBA);
    }
    if (imageDepth == 8)
    {
        paletteSize = 256 * sizeof(RwRGBA);
    }
    pixelsSize = image->stride * image->height;
    totalSize = pixelsSize + paletteSize;

    image->cpPixels = (RwUInt8 *)RwMalloc(totalSize, 0);
    if (!image->cpPixels)
    {
        RWERROR((E_RW_NOMEM, totalSize));
        return NULL;
    }

    if ((imageDepth == 4) || (imageDepth == 8))
    {
        image->palette = (RwRGBA *)(image->cpPixels + pixelsSize);
    }
    else
    {
        image->palette = NULL;
    }

    image->flags |= rwIMAGEALLOCATED;

    return image;
}

RwImage *RwImageFreePixels(RwImage *image)
{
    RwFree(image->cpPixels);

    image->cpPixels = NULL;
    image->palette = NULL;
    image->flags &= ~rwIMAGEALLOCATED;

    return image;
}

RwImage *RwImageResize(RwImage *image, RwInt32 width, RwInt32 height)
{
    if ((image->flags & rwIMAGEALLOCATED) && image->cpPixels)
    {
        RwInt32 i;
        RwInt32 minWidth;
        RwInt32 minHeight;
        RwInt32 spanLength;
        RwUInt8 *cpNewPixels;
        RwRGBA *newPalette;
        RwInt32 stride;
        const RwUInt8 *cpSrc;
        RwUInt8 *cpDst;
        RwUInt32 pixelsSize;
        RwUInt32 totalSize;
        const RwBool imagePalette = (image->depth == 4) || (image->depth == 8);

        stride = ((width * ((image->depth + 7) >> 3)) + 3) & ~3;
        pixelsSize = stride * height;

        {
            const RwUInt32 paletteSize = imagePalette ? (sizeof(RwRGBA) << image->depth) : 0;

            totalSize = pixelsSize + paletteSize;

            cpNewPixels = (RwUInt8 *)RwMalloc(totalSize, 0);
            if (!cpNewPixels)
            {
                RWERROR((E_RW_NOMEM, totalSize));
                return NULL;
            }

            newPalette = imagePalette ? (RwRGBA *)(cpNewPixels + pixelsSize) : NULL;

            if (imagePalette)
            {
                memcpy(newPalette, image->palette, paletteSize);
            }
        }

        minWidth = (image->width > width) ? width : image->width;
        minHeight = (image->height > height) ? height : image->height;

        spanLength = minWidth * ((image->depth + 7) >> 3);
        cpSrc = image->cpPixels;
        cpDst = cpNewPixels;
        for (i = 0; i < minHeight; i++)
        {
            memcpy(cpDst, cpSrc, spanLength);
            cpDst += stride;
            cpSrc += image->stride;
        }

        RwFree(image->cpPixels);

        image->stride = stride;
        image->cpPixels = cpNewPixels;
        image->palette = newPalette;
    }

    image->width = width;
    image->height = height;

    return image;
}

RwImage *RwImageMakeMask(RwImage *image)
{
    RwInt32 i;

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwInt32 palSize = 1 << image->depth;
        RwRGBA *rpPal = image->palette;

        for (i = 0; i < palSize; i++)
        {
            RwInt32 nOpacity;

            nOpacity = rpPal[i].red;
            if (rpPal[i].green > nOpacity)
            {
                nOpacity = rpPal[i].green;
            }
            if (rpPal[i].blue > nOpacity)
            {
                nOpacity = rpPal[i].blue;
            }

            rpPal[i].alpha = (RwUInt8)nOpacity;
        }

        break;
    }
    case 32:
    {
        RwUInt8 *cpSpan = image->cpPixels;
        RwInt32 j;

        for (i = 0; i < image->height; i++)
        {
            for (j = 0; j < image->width; j++)
            {
                RwRGBA *rpCur = &((RwRGBA *)cpSpan)[j];

                {
                    RwInt32 nOpacity;

                    nOpacity = rpCur->red;
                    if (rpCur->green > nOpacity)
                    {
                        nOpacity = rpCur->green;
                    }
                    if (rpCur->blue > nOpacity)
                    {
                        nOpacity = rpCur->blue;
                    }

                    rpCur->alpha = (RwUInt8)nOpacity;
                }
            }

            cpSpan += image->stride;
        }

        break;
    }
    }

    return image;
}

RwImage *RwImageApplyMask(RwImage *image, const RwImage *mask)
{
    if ((image->width != mask->width) || (image->height != mask->height))
    {
        RWERROR((E_RW_INVIMAGEMASK));
        return NULL;
    }

    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwImage *tempImage;

        tempImage = RwImageCreate(image->width, image->height, image->depth);
        if (!tempImage)
        {
            return NULL;
        }

        if (!RwImageAllocatePixels(tempImage))
        {
            RwImageDestroy(tempImage);
            return NULL;
        }

        RwImageCopy(tempImage, image);

        if (image->flags & rwIMAGEALLOCATED)
        {
            RwImageFreePixels(image);
        }

        image->depth = 32;
        RwImageAllocatePixels(image);

        RwImageCopy(image, tempImage);

        RwImageFreePixels(tempImage);
        RwImageDestroy(tempImage);
    }
    case 32:
    {
        RwInt32 i, j;
        const RwUInt8 *cpSrc = mask->cpPixels;
        const RwRGBA *rpPal = mask->palette;
        RwUInt8 *cpDst = image->cpPixels;

        for (i = 0; i < image->height; i++)
        {
            RwRGBA *dstRGB = (RwRGBA *)cpDst;

            switch (mask->depth)
            {
            case 4:
            case 8:
            {
                const RwUInt8 *srcInd = cpSrc;

                for (j = 0; j < image->width; j++)
                {
                    dstRGB[j].alpha = rpPal[srcInd[j]].alpha;
                }

                break;
            }
            case 32:
            {
                const RwRGBA *srcRGB = (const RwRGBA *)cpSrc;

                for (j = 0; j < image->width; j++)
                {
                    dstRGB[j].alpha = srcRGB[j].alpha;
                }

                break;
            }
            }

            cpDst += image->stride;
            cpSrc += mask->stride;
        }

        return image;
    }
    default:
    {
        RWERROR((E_RW_INVIMAGEFORMAT));
        return NULL;
    }
    }
}

const RwChar *RwImageSetPath(const RwChar *path)
{
    RwInt32 newPathLength;

    newPathLength = rwstrlen(path) + 1;

    if (newPathLength > RWIMAGEGLOBAL(imagePathSize))
    {
        RwChar *newPath;

        newPath = (RwChar *)RwRealloc(RWIMAGEGLOBAL(imagePath), newPathLength, 0);
        if (!newPath)
        {
            RWERROR((E_RW_NOMEM, newPathLength));
            return NULL;
        }

        RWIMAGEGLOBAL(imagePath) = newPath;
        RWIMAGEGLOBAL(imagePathSize) = newPathLength;
    }

    memcpy(RWIMAGEGLOBAL(imagePath), path, newPathLength);

    return path;
}

RwChar *RwImageGetPath()
{
    return RWIMAGEGLOBAL(imagePath);
}

void _rwImageSwapPath(RwChar **path, RwInt32 *size)
{
    *path = RWIMAGEGLOBAL(imagePath);
    *size = RWIMAGEGLOBAL(imagePathSize);

    RWIMAGEGLOBAL(imagePath) = *path;
    RWIMAGEGLOBAL(imagePathSize) = *size;
}

static const RwChar *ImagePathForAllFullNames(const RwChar *filename, RwInt32 extraBytes, rwPathCallBack *callBack,
                                              void *data)
{
    RwInt32 pathsize;
    RwChar *fullname;
    RwChar *pathElement = RWIMAGEGLOBAL(imagePath);

    if (!_rwpathisabsolute(filename) && pathElement && pathElement[0])
    {
        while (pathElement && pathElement[0])
        {
            RwChar *nextPathElement;
            RwInt32 pathElementLength;

            nextPathElement = rwstrchr(pathElement, ';');
            nextPathElement = rwstrchr(pathElement, ';');
            if (nextPathElement)
            {
                pathElementLength = nextPathElement - pathElement;
                nextPathElement++;
            }
            else
            {
                pathElementLength = rwstrlen(pathElement);
                nextPathElement = NULL;
            }

            pathsize = pathElementLength + extraBytes + rwstrlen(filename);

            fullname = (RwChar *)ImageGetScratchMem(pathsize);
            if (!fullname)
            {
                return NULL;
            }

            memcpy(fullname, pathElement, pathElementLength);
            rwstrcpy(&fullname[pathElementLength], filename);

            if (!callBack(fullname, data))
            {
                return NULL;
            }

            pathElement = nextPathElement;
        }

        return NULL;
    }

    pathsize = rwstrlen(filename) + extraBytes;

    fullname = (RwChar *)ImageGetScratchMem(pathsize);
    if (fullname)
    {
        rwstrcpy(fullname, filename);
        return callBack(fullname, data);
    }

    return NULL;
}

static RwChar *ImageAttempRead(RwChar *pathname, void *data)
{
    imageReadData *ird = (imageReadData *)data;

    if (RwFexist(pathname))
    {
        ird->image = ird->readImage(pathname);
        if (ird->image)
        {
            return NULL;
        }
    }

    return pathname;
}

RwImage *RwImageRead(const RwChar *imageName)
{
    const RwChar *lastSeparator;
    const RwChar *testSeparator;
    const RwChar *extender;

    lastSeparator = rwstrrchr(imageName, ':');
    if (!lastSeparator)
    {
        lastSeparator = imageName;
    }

    testSeparator = rwstrrchr(lastSeparator, '/');
    if (testSeparator)
    {
        lastSeparator = testSeparator;
    }

    testSeparator = rwstrrchr(lastSeparator, '\\');
    if (testSeparator)
    {
        lastSeparator = testSeparator;
    }

    extender = rwstrrchr(lastSeparator, '.');
    if (extender)
    {
        rwImageFormat *imageFormat = RWIMAGEGLOBAL(imageFormats);

        while (imageFormat)
        {
            if (!rwstrcmp(imageFormat->lcExtension, extender) || !rwstrcmp(imageFormat->ucExtension, extender))
            {
                if (imageFormat->readImage)
                {
                    imageReadData imageData;

                    imageData.readImage = imageFormat->readImage;
                    imageData.image = NULL;

                    ImagePathForAllFullNames(imageName, 5, ImageAttempRead, &imageData);

                    return imageData.image;
                }

                return NULL;
            }

            imageFormat = imageFormat->nextFormat;
        }
    }

    return NULL;
}

static RwChar *ImageDetermineExtender(RwChar *pathname, void *data)
{
    RwInt32 length = rwstrlen(pathname);
    rwImageFormat *imageFormat = RWIMAGEGLOBAL(imageFormats);

    while (imageFormat)
    {
        rwstrcpy(&pathname[length], imageFormat->lcExtension);
        if (RwFexist(pathname))
        {
            *(RwChar **)data = imageFormat->lcExtension;
            return NULL;
        }

        rwstrcpy(&pathname[length], imageFormat->ucExtension);
        if (RwFexist(pathname))
        {
            *(RwChar **)data = imageFormat->ucExtension;
            return NULL;
        }

        imageFormat = imageFormat->nextFormat;
    }

    return pathname;
}

const RwChar *RwImageFindFileType(const RwChar *imageName)
{
    const RwChar *extender = NULL;

    ImagePathForAllFullNames(imageName, 20, ImageDetermineExtender, &extender);

    return extender;
}

RwBool RwImageRegisterImageFormat(const RwChar *extension, RwImageCallBackRead imageRead,
                                  RwImageCallBackWrite imageWrite)
{
    RwChar lcExtension[20];
    rwImageFormat *imageFormat;
    rwImageFormat *newFormat;

    lcExtension[0] = '.';
    rwstrncpy(&lcExtension[1], extension, 18);
    lcExtension[19] = '\0';
    rwstrlwr(lcExtension);

    imageFormat = RWIMAGEGLOBAL(imageFormats);
    newFormat = NULL;
    while (imageFormat && !newFormat)
    {
        if (!rwstrcmp(imageFormat->lcExtension, lcExtension))
        {
            newFormat = imageFormat;
        }
        else
        {
            imageFormat = imageFormat->nextFormat;
        }
    }

    if (!newFormat)
    {
        newFormat = (rwImageFormat *)RwFreeListAlloc(RWIMAGEGLOBAL(imageFormatFreeList), 0);
        if (!newFormat)
        {
            return FALSE;
        }

        memcpy(newFormat->lcExtension, lcExtension, sizeof(lcExtension));

        newFormat->ucExtension[0] = '.';
        rwstrncpy(&newFormat->ucExtension[1], extension, 18);
        newFormat->ucExtension[19] = '\0';
        rwstrupr(newFormat->ucExtension);

        newFormat->readImage = NULL;
        newFormat->writeImage = NULL;

        newFormat->nextFormat = RWIMAGEGLOBAL(imageFormats);
        RWIMAGEGLOBAL(imageFormats) = newFormat;
    }

    if (imageRead)
    {
        newFormat->readImage = imageRead;
    }

    if (imageWrite)
    {
        newFormat->writeImage = imageWrite;
    }

    return TRUE;
}

RwImage *RwImageWrite(RwImage *image, const RwChar *imageName)
{
    const RwChar *extender;

    extender = rwstrrchr(imageName, '.');
    if (extender)
    {
        rwImageFormat *imageFormat = RWIMAGEGLOBAL(imageFormats);

        while (imageFormat)
        {
            if (!rwstrcmp(imageFormat->lcExtension, extender) || !rwstrcmp(imageFormat->ucExtension, extender))
            {
                if (imageFormat->writeImage)
                {
                    return imageFormat->writeImage(image, imageName);
                }
            }

            imageFormat = imageFormat->nextFormat;
        }
    }

    return NULL;
}

RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskName)
{
    RwImage *image;

    image = RwImageRead(imageName);
    if (!image)
    {
        return NULL;
    }

    if (maskName && maskName[0])
    {
        RwImage *mask;

        mask = RwImageRead(maskName);
        if (!mask)
        {
            RwImageDestroy(image);
            return NULL;
        }

        if (!RwImageMakeMask(mask))
        {
            RwImageDestroy(image);
            RwImageDestroy(mask);
            return NULL;
        }

        if (!RwImageApplyMask(image, mask))
        {
            RwImageDestroy(image);
            RwImageDestroy(mask);
            return NULL;
        }

        RwImageDestroy(mask);
    }

    return image;
}

RwUInt32 RwRGBAToPixel(RwRGBA *rgbIn, RwInt32 rasterFormat)
{
    RwUInt32 pixelValue;

    RWSRCGLOBAL(stdFunc[rwSTANDARDRGBTOPIXEL])(&pixelValue, rgbIn, rasterFormat);

    return pixelValue;
}

RwRGBA *RwRGBASetFromPixel(RwRGBA *rgbOut, RwUInt32 pixelValue, RwInt32 rasterFormat)
{
    RWSRCGLOBAL(stdFunc[rwSTANDARDPIXELTORGB])(rgbOut, &pixelValue, rasterFormat);

    return rgbOut;
}

static RwBool ImageStraightCopy(RwImage *ipDestin, const RwImage *ipSource)
{
    RwInt32 i;
    RwInt32 nSpanLength;
    const RwUInt8 *cpSrc;
    RwUInt8 *cpDst;

    if (ipDestin->palette && ipSource->palette && (ipDestin->depth <= 8))
    {
        memcpy(ipDestin->palette, ipSource->palette, sizeof(RwRGBA) << ipDestin->depth);
    }

    nSpanLength = ipDestin->width * ((ipDestin->depth + 7) >> 3);
    cpSrc = ipSource->cpPixels;
    cpDst = ipDestin->cpPixels;
    for (i = 0; i < ipDestin->height; i++)
    {
        memcpy(cpDst, cpSrc, nSpanLength);
        cpDst += ipDestin->stride;
        cpSrc += ipSource->stride;
    }

    return TRUE;
}

static RwBool ImageConvertDepth(RwImage *ipDestin, const RwImage *ipSource)
{
    RwBool result = TRUE;
    RwInt32 height = ipDestin->height;
    RwInt32 width = ipDestin->width;
    const RwRGBA *rpSrcPalette = ipSource->palette;
    const RwUInt8 *cpSrc = ipSource->cpPixels;
    RwUInt8 *cpDst = ipDestin->cpPixels;
    RwInt32 switchKey = (ipSource->depth << 8) | ipDestin->depth;
    RwInt32 i, j;

    switch (switchKey)
    {
    case 0x404:
    case 0x808:
    case 0x2020:
        break;
    case 0x408:
        for (i = 0; i < height; i++)
        {
            memcpy(cpDst, cpSrc, width);
            cpDst += ipDestin->stride;
            cpSrc += ipSource->stride;
        }
        break;
    case 0x420:
    case 0x820:
        for (i = 0; i < height; i++)
        {
            for (j = 0; j < width; j++)
            {
                ((RwRGBA *)cpDst)[j] = rpSrcPalette[cpSrc[j]];
            }
            cpDst += ipDestin->stride;
            cpSrc += ipSource->stride;
        }
        break;
    default:
        RWERROR((E_RW_INVIMAGEFORMAT));
        result = FALSE;
        break;
    }

    return result;
}

RwImage *RwImageCopy(RwImage *destImage, const RwImage *sourceImage)
{
    if (destImage->depth == sourceImage->depth)
    {
        ImageStraightCopy(destImage, sourceImage);
    }
    else
    {
        ImageConvertDepth(destImage, sourceImage);
    }

    destImage->flags &= ~rwIMAGEGAMMACORRECTED;
    destImage->flags |= (sourceImage->flags & rwIMAGEGAMMACORRECTED);

    return destImage;
}

RwInt32 RwImageRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    RwInt32 plug;

    plug = _rwPluginRegistryAddPlugin(&imageTKList, size, pluginID, constructCB, destructCB, copyCB);

    return plug;
}

RwInt32 RwImageGetPluginOffset(RwUInt32 pluginID)
{
    RwInt32 offset;

    offset = _rwPluginRegistryGetPluginOffset(&imageTKList, pluginID);

    return offset;
}

RwBool RwImageValidatePlugins(const RwImage *image)
{
    return TRUE;
}

RwInt32 RwImageStreamGetSize(const RwImage *image)
{
    RwInt32 size;

    size = sizeof(_rwImage) + rwCHUNKHEADERSIZE + (image->height * image->stride);
    if (image->depth <= 8)
    {
        size += sizeof(RwRGBA) << image->depth;
    }

    return size;
}

RwImage *RwImageStreamRead(RwStream *stream)
{
    RwImage *image;
    _rwImage imageDesc;
    RwUInt32 size;
    RwUInt32 version;
    RwInt32 newStride;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version))
    {
        return NULL;
    }

    RwStreamRead(stream, &imageDesc, sizeof(imageDesc));
    RwMemNative32(&imageDesc, sizeof(imageDesc));

    image = RwImageCreate(imageDesc.width, imageDesc.height, imageDesc.depth);
    RwImageAllocatePixels(image);

    newStride = image->stride;
    if (newStride == imageDesc.stride)
    {
        RwStreamRead(stream, image->cpPixels, image->height * newStride);
    }
    else
    {
        RwInt32 y;

        for (y = 0; y < imageDesc.height; y++)
        {
            if (newStride > imageDesc.stride)
            {
                RwStreamRead(stream, image->cpPixels + (y * newStride), imageDesc.stride);
            }
            else
            {
                RwStreamRead(stream, image->cpPixels + (y * newStride), newStride);
                RwStreamSkip(stream, imageDesc.stride - newStride);
            }
        }
    }

    if (image->depth <= 8)
    {
        RwStreamRead(stream, image->palette, sizeof(RwRGBA) << image->depth);
    }

    return image;
}

const RwImage *RwImageStreamWrite(const RwImage *image, RwStream *stream)
{
    _rwImage imageDesc;

    if (!RwStreamWriteChunkHeader(stream, rwID_IMAGE, RwImageStreamGetSize(image)))
    {
        return NULL;
    }

    if (!RwStreamWriteChunkHeader(stream, rwID_STRUCT, sizeof(imageDesc)))
    {
        return NULL;
    }

    imageDesc.width = image->width;
    imageDesc.height = image->height;
    imageDesc.depth = image->depth;
    imageDesc.stride = image->stride;
    RwMemLittleEndian32(&imageDesc, sizeof(imageDesc));
    RwStreamWrite(stream, &imageDesc, sizeof(imageDesc));

    RwStreamWrite(stream, image->cpPixels, image->height * image->stride);

    if (image->depth <= 8)
    {
        RwStreamWrite(stream, image->palette, sizeof(RwRGBA) << image->depth);
    }

    return image;
}

RwRGBA *RwRGBAGammaCorrect(RwRGBA *rgb)
{
    rgb->red = RWIMAGEGLOBAL(gammaTable)[rgb->red];
    rgb->green = RWIMAGEGLOBAL(gammaTable)[rgb->green];
    rgb->blue = RWIMAGEGLOBAL(gammaTable)[rgb->blue];

    return rgb;
}

RwImage *RwImageGammaCorrect(RwImage *image)
{
    switch (image->depth)
    {
    case 4:
    case 8:
    {
        RwRGBA *pal = image->palette;
        RwUInt32 palSize = 1 << image->depth;

        if (!pal)
        {
            RWERROR((E_RW_NULLP));
            return NULL;
        }

        _rwImageGammaCorrectArrayOfRGBA(pal, pal, palSize);
        break;
    }
    case 32:
    {
        RwUInt8 *curLine = image->cpPixels;
        RwInt32 width;
        RwInt32 height;
        RwInt32 y;

        if (!curLine)
        {
            RWERROR((E_RW_NULLP));
            return NULL;
        }

        width = image->width;
        height = image->height;
        for (y = 0; y < height; y++)
        {
            _rwImageGammaCorrectArrayOfRGBA((RwRGBA *)curLine, (RwRGBA *)curLine, width);
            curLine += image->stride;
        }
        break;
    }
    default:
    {
        RWERROR((E_RW_INVIMAGEDEPTH));
        return NULL;
    }
    }

    image->flags |= rwIMAGEGAMMACORRECTED;

    return image;
}

RwReal RwImageGetGamma()
{
    return RWIMAGEGLOBAL(gammaVal);
}

RwBool RwImageSetGamma(RwReal gammaValue)
{
    RwReal nGammaExp;
    RwReal nGammaInv;
    RwInt32 i;

    RWIMAGEGLOBAL(gammaVal) = gammaValue;

    nGammaExp = gammaValue;
    nGammaInv = ((RwReal)1) / gammaValue;

    RWIMAGEGLOBAL(gammaTable)[0] = 0;
    RWIMAGEGLOBAL(invGammaTable)[0] = 0;

    for (i = 1; i < 256; i++)
    {
        RwReal nT = ((RwReal)i) / ((RwReal)255);
        RwReal scaled;
        RwInt32 quantize;

        scaled = pow(nT, nGammaInv) * ((RwReal)255);
        quantize = (RwInt32)(scaled + ((RwReal)0.5));
        RWIMAGEGLOBAL(gammaTable)[i] = (RwUInt8)quantize;

        scaled = pow(nT, nGammaExp) * ((RwReal)255);
        quantize = (RwInt32)(scaled + ((RwReal)0.5));
        RWIMAGEGLOBAL(invGammaTable)[i] = (RwUInt8)quantize;
    }

    return TRUE;
}
