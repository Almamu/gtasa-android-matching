// Work in progress: 1 of 2 functions match (RtTileDefaultArchive). Left:
// - RtTileRender (with _tkTileRender and _tkImageTileSetUpGlobals inlined): ours is 1288 bytes, the original 1292;
//   the code is the same up to register allocation. The original keeps rwProjection in r11 through the tile loops
//   and reloads tileCamera from its spill slot, ours does the opposite; and the original jump-threads the
//   rasWidth/rasHeight failure past the `if (tileCamera)` test before RwCameraDestroy (two `ldr r0, [sp, #0x28]`
//   at the end), which LazyValueInfo only allows if RwCameraCreate's call isn't in the block that dereferences
//   tileCamera. No source shape tried splits that block.
#include "../../include/mbr/rttilerd.h"
#include <string.h>
#include "../../src/baframe.h"
#include "../../src/baimras.h"
#include "../../src/baraster.h"
#include "../../src/plcore/balibtyp.h"
#include "../../src/plcore/bamatrix.h"
#include "../../src/plcore/bastream.h"
#include "../../src/plcore/batypes.h"

// HEADER-TEMP: RenderWare's camera macros, for src/bacamera.h
#define RwCameraSetZRaster(_camera, _zRaster) (((_camera)->zBuffer = (_zRaster)), (_camera))
#define RwCameraGetProjection(_camera) ((_camera)->projectionType)
#define RwCameraGetViewWindow(_camera) (&((_camera)->viewWindow))
#define RwCameraGetViewOffset(_camera) (&((_camera)->viewOffset))

// The tile render type RtTileRender asks for, which RtTileDefaultArchive clips the image to (the name is ours)
#define rtTILERENDERSCALE 1

typedef struct RwSunRasterHeader RwSunRasterHeader;

struct RwSunRasterHeader
{
    RwInt32 magic;
    RwInt32 width;
    RwInt32 height;
    RwInt32 bitsPerPixel;
    RwInt32 imageLength;
    RwInt32 type;
    RwInt32 mapType;
    RwInt32 mapLength;
};

typedef struct RtTileGlobalVars RtTileGlobalVars;

struct RtTileGlobalVars
{
    RwInt32 tileRenderType;
    RwChar *imageFilename;
    RwStream *imageStream;
    RwInt32 imageWidth;
    RwInt32 imageHeight;
    RwInt32 tileWidth;
    RwInt32 tileHeight;
    RwInt32 imageTileX;
    RwInt32 imageTileY;
    RwInt32 imageBufferSize;
    RwInt32 scaleOldWidth;
    RwInt32 scaleOldHeight;
    RwInt32 *imageBuffer;
};

static RtTileGlobalVars *_tkImageTileSetUpGlobals(RtTileGlobalVars *tkGlobals, RwInt32 iWidth, RwInt32 iHeight,
                                                  RwInt32 tWidth, RwInt32 tHeight, void *pData)
{
    RwSunRasterHeader header;
    RwInt32 i;
    RwInt32 stride;

    stride = ((iWidth * 24) + 7) / 8;
    stride = (stride + 1) & ~1;

    header.magic = 0x59a66a95;
    header.width = iWidth;
    header.height = iHeight;
    header.bitsPerPixel = 24;
    header.imageLength = stride * iHeight;
    header.type = 1;
    header.mapType = 1;
    header.mapLength = 0;

    for (i = (RwInt32)(sizeof(header) / sizeof(RwUInt32)) - 1; i >= 0; i--)
    {
        RwUInt32 value = ((RwUInt32 *)&header)[i];

        ((RwUInt32 *)&header)[i] = (value >> 24) | ((value >> 8) & 0xff00) | ((value << 8) & 0xff0000) | (value << 24);
    }

    tkGlobals->imageWidth = iWidth;
    tkGlobals->imageHeight = iHeight;
    tkGlobals->tileWidth = tWidth;
    tkGlobals->tileHeight = tHeight;
    tkGlobals->imageTileX = iWidth / tWidth;
    tkGlobals->imageTileY = iHeight / tHeight;

    tkGlobals->imageFilename = (RwChar *)pData;

    tkGlobals->imageStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMWRITE, tkGlobals->imageFilename);

    if (tkGlobals->imageStream)
    {
        RwStreamWrite(tkGlobals->imageStream, &header, sizeof(header));

        tkGlobals->imageBufferSize = tWidth * tHeight * tkGlobals->imageTileX * 3;

        tkGlobals->imageBuffer = (RwInt32 *)RwMalloc(tkGlobals->imageBufferSize, 0);

        memset(tkGlobals->imageBuffer, 0, tkGlobals->imageBufferSize);
    }
    else
    {
        tkGlobals->imageBuffer = NULL;
    }

    return tkGlobals;
}

static RwCamera *_tkTileRender(RwCamera *camera, RwInt32 iWidth, RwInt32 iHeight, RwInt32 tWidth, RwInt32 tHeight,
                               RtTileRenderCallBack renderCallBack, RtTileArchiveCallBack archiveCallBack, void *pData,
                               RwInt32 tileRenderType)
{
    RwCamera *tileCamera, *result;
    RwImage *imageTile;
    RwRaster *camRaster, *camZRaster, *subRaster, *subZRaster;
    RwCameraProjection rwProjection;
    RwFrame *oldFrame, *newFrame;
    RwMatrix *oldLTM, *newMatrix;
    RwV2d oldWindow, newWindow, oldOffset, newOffset;
    RwV2d tmpWindow;
    RwRect tileRect;
    RwInt32 nX, nY, tileScaleX, tileScaleY;
    RwReal imageScaleX, imageScaleY;
    RwReal invTileScaleX, invTileScaleY;
    RwReal imageXProgress, imageYProgress;
    RwReal oldRatio, newRatio;
    const RwV2d *oldView;
    RwInt32 rasWidth, rasHeight;
    RtTileGlobalVars tkGlobals;
    void *usePData;

    result = NULL;

    if ((tHeight <= 0) || (tWidth <= 0) || (iHeight <= 0) || (iWidth <= 0) || (iWidth < tWidth))
        return NULL;

    if ((iHeight < tHeight) || (camera == NULL))
        return NULL;

    if (((iWidth % tWidth) > 0) || ((iHeight % tHeight) > 0))
        return NULL;

    {
        tkGlobals.tileRenderType = tileRenderType;
        tkGlobals.imageStream = NULL;
        tkGlobals.imageBuffer = NULL;

        tileCamera = RwCameraCreate();

        rwProjection = RwCameraGetProjection(camera);

        camRaster = RwCameraGetRaster(camera);
        camZRaster = RwCameraGetZRaster(camera);

        oldFrame = RwCameraGetFrame(camera);
        oldLTM = RwFrameGetLTM(oldFrame);

        oldView = RwCameraGetViewOffset(camera);
        oldOffset.x = oldView->x;
        oldOffset.y = oldView->y;

        oldView = RwCameraGetViewWindow(camera);
        oldWindow.x = oldView->x;
        oldWindow.y = oldView->y;

        tileCamera->beginUpdate = camera->beginUpdate;
        tileCamera->endUpdate = camera->endUpdate;

        RwCameraSetNearClipPlane(tileCamera, RwCameraGetNearClipPlane(camera));

        RwCameraSetFarClipPlane(tileCamera, RwCameraGetFarClipPlane(camera));

        RwCameraSetProjection(tileCamera, rwProjection);

        rasWidth = RwRasterGetWidth(camRaster);
        rasHeight = RwRasterGetHeight(camRaster);

        if ((rasWidth >= tWidth) && (rasHeight >= tHeight))
        {
            tileRect.x = 0;
            tileRect.y = 0;
            tileRect.w = tWidth;
            tileRect.h = tHeight;

            subRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERA);

            if (subRaster)
            {
                RwRasterSubRaster(subRaster, camRaster, &tileRect);
                RwCameraSetRaster(tileCamera, subRaster);
            }

            subZRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPEZBUFFER);

            if (subRaster)
            {
                RwRasterSubRaster(subZRaster, camZRaster, &tileRect);
                RwCameraSetZRaster(tileCamera, subZRaster);

                imageTile = RwImageCreate(tWidth, tHeight, 32);

                if (imageTile)
                {
                    if (RwImageAllocatePixels(imageTile))
                    {
                        newFrame = RwFrameCreate();

                        if (newFrame)
                        {
                            newMatrix = RwFrameGetMatrix(newFrame);
                            RwMatrixCopy(newMatrix, oldLTM);

                            RwCameraSetFrame(tileCamera, newFrame);

                            tileScaleX = iWidth / tWidth;
                            tileScaleY = iHeight / tHeight;

                            imageScaleX = (RwReal)tileScaleX;
                            imageScaleY = (RwReal)tileScaleY;

                            if (iWidth <= iHeight)
                            {
                                newWindow.x = oldWindow.x / imageScaleX;
                                newWindow.y = newWindow.x * (RwReal)tHeight / (RwReal)tWidth;
                            }
                            else
                            {
                                newWindow.y = oldWindow.y / imageScaleY;
                                newWindow.x = newWindow.y * (RwReal)tWidth / (RwReal)tHeight;
                            }

                            oldRatio = oldWindow.y / oldWindow.x;
                            newRatio = (RwReal)iHeight / (RwReal)iWidth;

                            if (oldRatio > newRatio)
                            {
                                tkGlobals.scaleOldWidth = (RwInt32)((newRatio / oldRatio) * (RwReal)iWidth);
                                tkGlobals.scaleOldHeight = iHeight;
                            }
                            else
                            {
                                tkGlobals.scaleOldWidth = iWidth;
                                tkGlobals.scaleOldHeight = (RwInt32)((oldRatio / newRatio) * (RwReal)iHeight);
                            }

                            RwCameraSetViewWindow(tileCamera, &newWindow);

                            tmpWindow = newWindow;

                            newWindow.x = tmpWindow.x * 2.0f;
                            newWindow.y = tmpWindow.y * 2.0f;

                            if ((archiveCallBack == RtTileDefaultArchive) && pData)
                            {
                                _tkImageTileSetUpGlobals(&tkGlobals, iWidth, iHeight, tWidth, tHeight, pData);
                                usePData = &tkGlobals;
                            }
                            else
                            {
                                usePData = pData;
                            }

                            result = camera;

                            imageYProgress = -(oldWindow.y - newWindow.y * 0.5f);
                            invTileScaleY = oldWindow.y;

                            for (nY = 0; nY < tileScaleY; nY++)
                            {
                                tmpWindow.x = newWindow.x * 0.5f;
                                invTileScaleX = oldWindow.x;
                                imageXProgress = oldWindow.x - tmpWindow.x;

                                for (nX = 0; nX < tileScaleX; nX++)
                                {
                                    if ((tmpWindow.y > 0.0f) && (tmpWindow.x > 0.0f))
                                    {
                                        RwV2d tmpV2d;
                                        RwV3d tmpV3d;

                                        RwV3dScale(&tmpV3d, &oldLTM->right, imageXProgress);
                                        RwV3dAdd(&newMatrix->pos, &tmpV3d, &oldLTM->pos);

                                        RwV3dScale(&tmpV3d, &oldLTM->up, -imageYProgress);
                                        RwV3dAdd(&newMatrix->pos, &newMatrix->pos, &tmpV3d);

                                        RwMatrixOptimize(newMatrix, NULL);

                                        if (rwProjection == rwPERSPECTIVE)
                                        {
                                            tmpV2d.x = oldOffset.x + imageXProgress;
                                            tmpV2d.y = oldOffset.y + imageYProgress;

                                            RwCameraSetViewOffset(tileCamera, &tmpV2d);
                                        }

                                        RwFrameUpdateObjects(newFrame);

                                        if (renderCallBack(tileCamera, nX, nY, pData) != tileCamera)
                                        {
                                            result = NULL;
                                            break;
                                        }
                                    }
                                    else
                                    {
                                        nX = tileScaleX;
                                    }

                                    RwImageSetFromRaster(imageTile, subRaster);

                                    if (!archiveCallBack(imageTile, nX, nY, usePData))
                                    {
                                        result = NULL;
                                        break;
                                    }

                                    invTileScaleX -= newWindow.x * 0.5f;
                                    tmpWindow.x = newWindow.x * 0.5f;
                                    tmpWindow.x = (invTileScaleX < tmpWindow.x) ? invTileScaleX : tmpWindow.x;

                                    imageXProgress -= newWindow.x;
                                }

                                if (!result)
                                    break;

                                invTileScaleY -= newWindow.y * 0.5f;
                                tmpWindow.y = newWindow.y * 0.5f;
                                tmpWindow.y = (invTileScaleY < tmpWindow.y) ? invTileScaleY : tmpWindow.y;

                                imageYProgress += newWindow.y;
                            }

                            RwFrameDestroy(newFrame);
                        }
                    }

                    RwImageDestroy(imageTile);
                }

                RwRasterDestroy(subRaster);
            }

            if (subZRaster)
                RwRasterDestroy(subZRaster);
        }

        if (tileCamera)
            RwCameraDestroy(tileCamera);

        if (tkGlobals.imageStream)
            RwStreamClose(tkGlobals.imageStream, NULL);
        if (tkGlobals.imageBuffer)
            RwFree(tkGlobals.imageBuffer);
    }

    return result;
}

RwCamera *RtTileRender(RwCamera *camera, RwInt32 iWidth, RwInt32 iHeight, RwInt32 tWidth, RwInt32 tHeight,
                       RtTileRenderCallBack renderCallBack, RtTileArchiveCallBack archiveCallBack, void *pData)
{
    RwCamera *result;

    result = _tkTileRender(camera, iWidth, iHeight, tWidth, tHeight, renderCallBack, archiveCallBack, pData,
                           rtTILERENDERSCALE);

    return result;
}

RwImage *RtTileDefaultArchive(RwImage *image, RwInt32 x, RwInt32 y, void *pData)
{
    if (pData)
    {
        RwInt32 i, j, iX, iY, inStride, outStride;
        RwChar *in, *out, *outPix;
        RwRGBA *inPix;
        RtTileGlobalVars *tkGlobals = (RtTileGlobalVars *)pData;

        if (x < tkGlobals->imageTileX)
        {
            iY = y * tkGlobals->tileHeight;

            in = (RwChar *)image->cpPixels;
            inStride = image->stride;

            out = (RwChar *)tkGlobals->imageBuffer + x * tkGlobals->tileWidth * 3;
            outStride = tkGlobals->imageWidth * 3;

            for (j = 0; j < tkGlobals->tileHeight; j++)
            {
                iX = x * tkGlobals->tileWidth;
                outPix = out;
                inPix = (RwRGBA *)in;

                for (i = 0; i < tkGlobals->tileWidth; i++)
                {
                    outPix[0] = inPix->blue;
                    outPix[1] = inPix->green;
                    outPix[2] = inPix->red;

                    if (tkGlobals->tileRenderType == rtTILERENDERSCALE)
                    {
                        if (iX > tkGlobals->scaleOldWidth)
                            break;
                    }

                    outPix += 3;
                    inPix++;

                    iX++;
                }

                out += outStride;
                in += inStride;

                if (tkGlobals->tileRenderType == rtTILERENDERSCALE)
                {
                    if (iY > tkGlobals->scaleOldHeight)
                        break;
                }

                iY++;
            }
        }

        if (x >= tkGlobals->imageTileX - 1)
        {
            RwStreamWrite(tkGlobals->imageStream, tkGlobals->imageBuffer, tkGlobals->imageBufferSize);

            memset(tkGlobals->imageBuffer, 0, tkGlobals->imageBufferSize);
        }
    }

    return image;
}
