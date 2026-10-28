// Work in progress: 19 of 20 functions match. Left: _rxOpenGLInstance (ours 864 bytes, the original 788).
// Wip sweep 1: _rxOpenGLInstance follows the original's statements; the difference is register pressure: the
//   original keeps meshModule's globals offset, RwEngineInstance and _rwOpenGLPrimConvTbl in stack slots (sp+0x24,
//   0x20, 0x1c, loaded before the loop on line 192) and reloads them in each iteration's primType lookup (line 199);
//   ours keeps them in registers, and register allocation differs throughout (ratio 0.48 with tools/idiff.py).
#include "openglpipe.h"
#include "opengllights.h"
#include "../../../../driver/mbr/barstate.h"
#include "../../../../gl2toes2/emuinternal.h"
#include "../../../../src/plcore/balibtyp.h"
#include "../../../../src/plcore/baresour.h"
#include "../../../../src/pipe/p2/p2stdcls.h"
#include "../../../baworld.h"
#include <string.h>

GLenum _rwOpenGLPrimConvTbl[7];
RwBool _rwOpenGLVertexArrayEnabled;
RwBool _rwOpenGLNormalArrayEnabled;
RwBool _rwOpenGLColorArrayEnabled;
RwBool *_rwOpenGLTexCoordArrayEnabled;

static RwUInt32 openglAllInOneInitRefCount;

static void openglResEntryDestructor(RwResEntry *resEntry);
static void openglInstanceDataDestructor(RxOpenGLMeshInstanceData *instanceData);

RwResEntry *_rxOpenGLInstance(void *object, void *owner, RwResEntry **resEntryPtr, RpMeshHeader *meshHeader,
                              const RwBool instanceDLandVA, RxOpenGLAllInOneInstanceCallBack instanceCB)
{
    RwUInt32 size;

    RwResEntry *resEntry;

    RxOpenGLResEntryHeader *resEntryHeader;

    RxOpenGLMeshInstanceData *instanceData;

    RwUInt16 numMeshes;

    RpMesh *currentMesh;

    RwUInt32 unindexedFirstVertex;

    size = sizeof(RxOpenGLResEntryHeader) + (meshHeader->numMeshes * sizeof(RxOpenGLMeshInstanceData));

    resEntry = RwResourcesAllocateResEntry(owner, resEntryPtr, size, openglResEntryDestructor);
    if (NULL == resEntry)
    {
        return NULL;
    }

    resEntryHeader = (RxOpenGLResEntryHeader *)(resEntry + 1);

    resEntryHeader->serialNumber = meshHeader->serialNum;
    resEntryHeader->numMeshes = meshHeader->numMeshes;

    instanceData = (RxOpenGLMeshInstanceData *)(resEntryHeader + 1);

    numMeshes = meshHeader->numMeshes;
    currentMesh = (RpMesh *)(meshHeader + 1);

    unindexedFirstVertex = 0;

    while (numMeshes--)
    {
        instanceData->primType = _rwOpenGLPrimConvTbl[RpMeshHeaderGetPrimType(meshHeader)];
        instanceData->vertexDesc = 0;
        instanceData->vertexStride = 0;
        instanceData->numVertices = 0;
        instanceData->vertexDataSize = 0;
        instanceData->emuArrayRef = 0;
        instanceData->minVertexIdx = 0;
        instanceData->vertexBufferRef = 0;
        instanceData->indexBufferRef = 0;
        instanceData->indexOffset = 0;
        instanceData->numIndices = 0;
        instanceData->indexData = NULL;
        instanceData->material = currentMesh->material;
        instanceData->vertexAlpha = FALSE;

        if (meshHeader->flags & rpMESHHEADERUNINDEXED)
        {
            instanceData->numIndices = 0;
            instanceData->indexData = NULL;

            instanceData->numVertices = currentMesh->numIndices;
            instanceData->minVertexIdx = unindexedFirstVertex;

            unindexedFirstVertex += instanceData->numVertices;
        }
        else
        {
            instanceData->numIndices = currentMesh->numIndices;

            if (currentMesh->indices)
            {
                _rxOpenGLMeshGetNumVerticesAndMinIndex(currentMesh->indices, currentMesh->numIndices,
                                                       &instanceData->numVertices, &instanceData->minVertexIdx);

                instanceData->indexData = (RwUInt16 *)RwMalloc(sizeof(RwUInt16) * instanceData->numIndices,
                                                               rwID_WORLDPIPEMODULE | rwMEMHINTDUR_EVENT);

                {
                    RxVertexIndex *srcIndex;

                    RwUInt16 *dstIndex;

                    RwUInt32 numIndices;

                    srcIndex = currentMesh->indices;
                    dstIndex = instanceData->indexData;
                    numIndices = instanceData->numIndices;

                    while (numIndices--)
                    {
                        *dstIndex = (RwUInt16)(*srcIndex - instanceData->minVertexIdx);

                        srcIndex++;
                        dstIndex++;
                    }
                }
            }
            else
            {
                instanceData->indexData = NULL;
                instanceData->indexBufferRef = meshHeader->indexBuffer;
                instanceData->numIndices = currentMesh->numIndices;
                instanceData->numVertices = 0;
                instanceData->indexOffset = currentMesh->indexOffset;
            }
        }

        if (NULL != instanceCB)
        {
            if (FALSE == instanceCB(object, instanceData, instanceDLandVA, FALSE))
            {
                RwResourcesFreeResEntry(resEntry);

                return NULL;
            }
        }

        currentMesh++;
        instanceData++;
    }

    return resEntry;
}

void RxOpenGLMeshInstanceData::DrawStored()
{
    if (skipBlendRender && emu_InternalGetBlend())
        return;

    if (skipNonblendRender && !emu_InternalGetBlend())
        return;

    if (vertexBufferRef)
    {
        if (indexBufferRef)
            emu_ArraysDrawStoredSeparate(indexBufferRef, vertexBufferRef, primType, indexOffset, numIndices);
        else
            emu_ArraysDrawStored(vertexBufferRef, primType);
    }
    else
    {
        emu_ArraysDrawStored(emuArrayRef, primType);
    }
}

bool skipBlendRender;
bool skipNonblendRender;

void _rpSkipBlendRender(bool doSkip)
{
    skipBlendRender = doSkip;
}

void _rpSkipNonblendRender(bool doSkip)
{
    skipNonblendRender = false;
}

RwBool _rxOpenGLReinstance(void *object, const RpMeshHeader *meshHeader, RxOpenGLMeshInstanceData *instanceData,
                           const RwBool instanceDLandVA, RxOpenGLAllInOneInstanceCallBack instanceCB)
{
    if (NULL != instanceCB)
    {
        RwUInt16 numMeshes;

        numMeshes = meshHeader->numMeshes;

        while (numMeshes--)
        {
            if (FALSE == instanceCB(object, instanceData, instanceDLandVA, TRUE))
            {
                return FALSE;
            }

            instanceData++;
        }
    }

    return TRUE;
}

void _rxOpenGLDefaultAllInOneRenderCB(RwResEntry *repEntry, void *object, const RwUInt8 type, const RwUInt32 flags)
{
    RxOpenGLResEntryHeader *resEntryHeader;

    RxOpenGLMeshInstanceData *instanceData;

    RwUInt16 numMeshes;

    resEntryHeader = (RxOpenGLResEntryHeader *)(repEntry + 1);

    instanceData = (RxOpenGLMeshInstanceData *)(resEntryHeader + 1);

    numMeshes = resEntryHeader->numMeshes;
    while (numMeshes--)
    {
        const RwRGBA *matColor;

        RwBool vertexAlphaEnabled;

        if (NULL == instanceData->material)
        {
            return;
        }

        matColor = RpMaterialGetColor(instanceData->material);

        if (instanceData->vertexAlpha || (0xFF != matColor->alpha))
        {
            vertexAlphaEnabled = TRUE;

            if (0 == matColor->alpha)
            {
                instanceData++;
                continue;
            }

            emu_EnableAlphaModulate((RwReal)matColor->alpha / 255.0f);
        }
        else
        {
            vertexAlphaEnabled = FALSE;
        }

        _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlphaEnabled);

        if (FALSE != _rwOpenGLLightingEnabled)
        {
            _rwOpenGLLightsSetMaterialProperties(instanceData->material, flags);
        }
        else
        {
            if (_rwOpenGLColorMaterialEnabled)
            {
                emu_glDisable(GL_COLOR_MATERIAL);
                _rwOpenGLColorMaterialEnabled = FALSE;
            }

            if (0 == (flags & rxGEOMETRY_PRELIT))
            {
                emu_glColor4fv(_rwOpenGLOpaqueBlack);
            }
        }

        if (flags & (rxGEOMETRY_TEXTURED | rxGEOMETRY_TEXTURED2))
        {
            RwTexture *matTexture;

            matTexture = instanceData->material->texture;
            if (NULL != matTexture)
            {
                int i;

                RwRaster *matRaster;

                matRaster = RwTextureGetRaster(matTexture);

                if (matRaster->privateFlags & 1)
                {
                    if (vertexAlphaEnabled)
                        emu_DisableAlphaModulate();
                    instanceData++;
                    continue;
                }

                _rwOpenGLSetRenderStateNoExtras(rwRENDERSTATETEXTURERASTER, (void *)matRaster);

                _rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER, (void *)RwTextureGetFilterMode(matTexture));
            }
            else
            {
                _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER, (void *)NULL);
            }
        }
        else
        {
            _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER, (void *)NULL);
        }

        instanceData->DrawStored();

        instanceData++;

        if (vertexAlphaEnabled)
        {
            emu_DisableAlphaModulate();
        }
    }
}

void _rxOpenGLMeshGetNumVerticesAndMinIndex(RxVertexIndex *indices, RwUInt32 numIndices, RwUInt32 *numVertices,
                                            RwUInt32 *minIndex)
{
    *numVertices = 0;

    if (minIndex)
        *minIndex = 0;

    if (numIndices > 0)
    {
        RwUInt32 minVertIdx;

        RwUInt32 maxVertIdx;

        minVertIdx = 0xFFFFFFFF;
        maxVertIdx = 0;

        while (numIndices--)
        {
            if (*indices < minVertIdx)
            {
                minVertIdx = *indices;
            }
            if (*indices > maxVertIdx)
            {
                maxVertIdx = *indices;
            }

            indices++;
        }

        if (minIndex)
        {
            *numVertices = (maxVertIdx - minVertIdx) + 1;
            *minIndex = minVertIdx;
        }
        else
        {
            *numVertices = maxVertIdx + 1;
        }
    }
}

RwBool _rxOpenGLAllInOnePipelineInit(RxPipelineNode *node)
{
    if (0 == openglAllInOneInitRefCount)
    {
        memset(_rwOpenGLPrimConvTbl, 0, sizeof(_rwOpenGLPrimConvTbl));
        _rwOpenGLPrimConvTbl[rwPRIMTYPELINELIST] = GL_LINES;
        _rwOpenGLPrimConvTbl[rwPRIMTYPEPOLYLINE] = GL_LINE_STRIP;
        _rwOpenGLPrimConvTbl[rwPRIMTYPETRILIST] = GL_TRIANGLES;
        _rwOpenGLPrimConvTbl[rwPRIMTYPETRISTRIP] = GL_TRIANGLE_STRIP;
        _rwOpenGLPrimConvTbl[rwPRIMTYPETRIFAN] = GL_TRIANGLE_FAN;

        if (emu_glIsEnabled(GL_VERTEX_ARRAY))
        {
            _rwOpenGLVertexArrayEnabled = TRUE;
        }
        else
        {
            _rwOpenGLVertexArrayEnabled = FALSE;
        }

        if (emu_glIsEnabled(GL_NORMAL_ARRAY))
        {
            _rwOpenGLNormalArrayEnabled = TRUE;
        }
        else
        {
            _rwOpenGLNormalArrayEnabled = FALSE;
        }

        if (emu_glIsEnabled(GL_COLOR_ARRAY))
        {
            _rwOpenGLColorArrayEnabled = TRUE;
        }
        else
        {
            _rwOpenGLColorArrayEnabled = FALSE;
        }

        _rwOpenGLTexCoordArrayEnabled =
            (RwBool *)RwMalloc(sizeof(RwBool) * 8, rwID_WORLDPIPEMODULE | rwMEMHINTDUR_GLOBAL);

        {
            _rwOpenGLSetActiveTextureUnit(0);
            if (emu_glIsEnabled(GL_TEXTURE_COORD_ARRAY))
            {
                _rwOpenGLTexCoordArrayEnabled[0] = TRUE;
            }
            else
            {
                _rwOpenGLTexCoordArrayEnabled[0] = FALSE;
            }
        }

        _rwOpenGLSetActiveTextureUnit(0);
    }

    openglAllInOneInitRefCount++;

    return TRUE;
}

void _rxOpenGLAllInOnePipelineTerm(RxPipelineNode *node)
{
    openglAllInOneInitRefCount--;

    if (0 == openglAllInOneInitRefCount)
    {
        if (_rwOpenGLColorMaterialEnabled)
        {
            emu_glDisable(GL_COLOR_MATERIAL);
            _rwOpenGLColorMaterialEnabled = FALSE;
        }

        if (_rwOpenGLLightingEnabled)
        {
            emu_glDisable(GL_LIGHTING);
            _rwOpenGLLightingEnabled = FALSE;
        }

        {
            if (FALSE != _rwOpenGLTexCoordArrayEnabled[0])
            {
                _rwOpenGLSetActiveTextureUnit(0);
            }
        }

        _rwOpenGLSetActiveTextureUnit(0);

        RwFree(_rwOpenGLTexCoordArrayEnabled);
        _rwOpenGLTexCoordArrayEnabled = NULL;
    }
}

void RxOpenGLAllInOneSetInstanceCallBack(RxPipelineNode *node, RxOpenGLAllInOneInstanceCallBack instanceCB)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    privateData->instanceCB = instanceCB;
}

RxOpenGLAllInOneInstanceCallBack RxOpenGLAllInOneGetInstanceCallBack(RxPipelineNode *node)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    return privateData->instanceCB;
}

void RxOpenGLAllInOneSetReinstanceCallBack(RxPipelineNode *node, RxOpenGLAllInOneReinstanceCallBack reinstanceCB)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    privateData->reinstanceCB = reinstanceCB;
}

RxOpenGLAllInOneReinstanceCallBack RxOpenGLAllInOneGetReinstanceCallBack(RxPipelineNode *node)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    return privateData->reinstanceCB;
}

void RxOpenGLAllInOneSetLightingCallBack(RxPipelineNode *node, RxOpenGLAllInOneLightingCallBack lightingCB)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    privateData->lightingCB = lightingCB;
}

RxOpenGLAllInOneLightingCallBack RxOpenGLAllInOneGetLightingCallBack(RxPipelineNode *node)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    return privateData->lightingCB;
}

void RxOpenGLAllInOneSetRenderCallBack(RxPipelineNode *node, RxOpenGLAllInOneRenderCallBack renderCB)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    privateData->renderCB = renderCB;
}

RxOpenGLAllInOneRenderCallBack RxOpenGLAllInOneGetRenderCallBack(RxPipelineNode *node)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    return privateData->renderCB;
}

void RxOpenGLAllInOneSetInstanceDLandVA(RxPipelineNode *node, const RwBool instanceDLandVA)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    privateData->instanceDLandVA = instanceDLandVA;
}

RwBool RxOpenGLAllInOneGetInstanceDLandVA(RxPipelineNode *node)
{
    _rxOpenGLAllInOnePrivateData *privateData;

    privateData = (_rxOpenGLAllInOnePrivateData *)node->privateData;

    return privateData->instanceDLandVA;
}

static void openglResEntryDestructor(RwResEntry *resEntry)
{
    RxOpenGLResEntryHeader *resEntryHeader;

    RxOpenGLMeshInstanceData *instanceData;

    RwUInt16 numMeshes;

    resEntryHeader = (RxOpenGLResEntryHeader *)(resEntry + 1);

    instanceData = (RxOpenGLMeshInstanceData *)(resEntryHeader + 1);

    numMeshes = resEntryHeader->numMeshes;

    while (numMeshes--)
    {
        openglInstanceDataDestructor(instanceData);

        instanceData++;
    }
}

static void openglInstanceDataDestructor(RxOpenGLMeshInstanceData *instanceData)
{
    if (instanceData->emuArrayRef)
    {
        emu_ArraysDelete(instanceData->emuArrayRef);
    }

    if (NULL != instanceData->indexData)
    {
        RwFree(instanceData->indexData);
        instanceData->indexData = NULL;
    }
}
