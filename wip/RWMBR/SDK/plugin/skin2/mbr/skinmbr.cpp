// WIP: partial first draft. Compiled on its own, 8 of the 10 drafted functions match: UseSkinning,
// _rpSkinPipelinesDestroy, _rpSkinDeinitialize, _rpSkinGeometryNativeSize/Write/Read,
// _rpSkinOpenGLPrepareAtomicMatrix and _rpSkinOpenGLSkinPlatformGetMaxWeights. Left:
// - Not drafted: openglSkinAllInOneAtomicInstanceCB (1404 bytes, at 0x3c8 in the piece) and
//   openglSkinAllInOneAtomicReinstanceCB (472 bytes, at 0x944). SetBones is drafted but not emitted until
//   the instance callback uses it.
// - _rpSkinOpenGLPipelineCreate (156 vs 152): only the callbacks' address loads differ, likely because the two
//   callbacks aren't defined yet.
// - _rpSkinInitialize (264 vs 212): the weight sort compares the weights as integers (signed compares of their
//   bits, and w0 against 0x3f800000); the draft reads them through an RwInt32 view, but the DWARF's tempf locals
//   are RwReal, so the original's form is unconfirmed and the loop's shape differs.
#include <stdlib.h>
#include <string.h>

#include "../../../os/mbr/ostypes.h"
#include "../../../src/pipe/p2/p2core.h"
#include "../../../src/pipe/p2/p2define.h"
#include "../../../include/mbr/rpskin.h"
#include "../../hanim/rphanim.h"
#include "../../../rq/es2/RQES2.h"
#include "../../../src/plcore/babinary.h"
#include "../../../src/plcore/baerr.h"
#include "../../../src/plcore/bamatrix.h"
#include "../../../src/plcore/baresour.h"
#include "../../../src/plcore/bastream.h"
#include "../../../world/baclump.h"
#include "../../../world/bageomet.h"
#include "../../../world/bamesh.h"
#include "../../../world/pipe/p2/mbr/nodeOpenGLAtomicAllInOne.h"
#include "../../../world/pipe/p2/mbr/openglpipe.h"
#include "../skin.h"
#include "skinmbr.h"

void emu_SkinSetMatrices(float *matrices, int count);
RwMatrix *_rpSkinPrepareAtomicMatrix(RpAtomic *atomic, RpSkin *skin, RpHAnimHierarchy *hierarchy);

extern "C" int UseGpuSkinning = 1;

extern "C" SkinGlobals _rpSkinGlobals;
SkinGlobals _rpSkinGlobals;

static RxOpenGLAllInOneReinstanceCallBack openglDefaultReinstanceCB;

bool UseSkinning(const RpGeometry *geometry)
{
    RpSkin *skin;

    skin = RpSkinGeometryGetSkin((RpGeometry *)geometry);

    if (skin == NULL || (RwInt32)skin->boneData.numBones > RQMaxBones)
        return false;

    return UseGpuSkinning != 0;
}

RwBool _rpSkinPipelinesDestroy()
{
    {
        RwUInt32 pipeline;

        for (pipeline = 0; pipeline < rpSKINOPENGLPIPELINEMAX - 1; pipeline++)
        {
            if (_rpSkinGlobals.platform.pipelines[pipeline])
            {
                _rxPipelineDestroy(_rpSkinGlobals.platform.pipelines[pipeline]);
                _rpSkinGlobals.platform.pipelines[pipeline] = NULL;
            }
        }
    }

    return TRUE;
}

extern "C" RpGeometry *_rpSkinInitialize(RpGeometry *geometry)
{
    RpSkin *skin;

    skin = *RPSKINGEOMETRYGETDATA(geometry);

    if (skin && !(RpGeometryGetFlags(geometry) & rpGEOMETRYNATIVE))
    {
        RwMatrixWeights *matrixWeights;
        RwUInt32 *matrixIndexMap;
        RwInt32 idx;

        matrixWeights = skin->vertexMaps.matrixWeights;
        matrixIndexMap = skin->vertexMaps.matrixIndices;

        skin->platformData.maxWeights = 1;

        for (idx = 0; idx < geometry->numVertices; idx++)
        {
            RwInt32 *weights = (RwInt32 *)&matrixWeights[idx];

            if (weights[0] < 0x3F800000)
            {
                RwBool bCheck;

                do
                {
                    bCheck = FALSE;

                    if (weights[0] < weights[1])
                    {
                        RwUInt8 *indices = (RwUInt8 *)&matrixIndexMap[idx];
                        const RwUInt8 temp = indices[0];
                        const RwInt32 tempf = weights[0];

                        indices[0] = indices[1];
                        indices[1] = temp;
                        weights[0] = weights[1];
                        weights[1] = tempf;
                        bCheck = TRUE;
                    }

                    if (weights[1] < weights[2])
                    {
                        RwUInt8 *indices = (RwUInt8 *)&matrixIndexMap[idx];
                        const RwUInt8 temp = indices[1];
                        const RwInt32 tempf = weights[1];

                        indices[1] = indices[2];
                        indices[2] = temp;
                        weights[1] = weights[2];
                        weights[2] = tempf;
                        bCheck = TRUE;
                    }

                    if (weights[2] < weights[3])
                    {
                        RwUInt8 *indices = (RwUInt8 *)&matrixIndexMap[idx];
                        const RwUInt8 temp = indices[2];
                        const RwInt32 tempf = weights[2];

                        indices[2] = indices[3];
                        indices[3] = temp;
                        weights[2] = weights[3];
                        weights[3] = tempf;
                        bCheck = TRUE;
                    }
                } while (bCheck);

                if (weights[3] > 0)
                    skin->platformData.maxWeights = 4;
                else if (weights[2] > 0)
                {
                    if (skin->platformData.maxWeights < 3)
                        skin->platformData.maxWeights = 3;
                }
                else if (skin->platformData.maxWeights < 2)
                    skin->platformData.maxWeights = 2;
            }
        }
    }

    return geometry;
}

extern "C" RpGeometry *_rpSkinDeinitialize(RpGeometry *geometry)
{
    if (RpGeometryGetFlags(geometry) & rpGEOMETRYNATIVE)
    {
        RpSkin *skin;

        skin = *RPSKINGEOMETRYGETDATA(geometry);

        free(skin->boneData.invBoneToSkinMat);
        skin->boneData.invBoneToSkinMat = NULL;
    }

    return geometry;
}

RwInt32 _rpSkinGeometryNativeSize(const RpGeometry *geometry)
{
    RwInt32 size;
    const RpSkin *skin;

    skin = *RPSKINGEOMETRYGETCONSTDATA(geometry);

    size = rwCHUNKHEADERSIZE + sizeof(RwPlatformID) + sizeof(RwUInt32) + sizeof(RwMatrix) * skin->boneData.numBones;

    return size;
}

RwStream *_rpSkinGeometryNativeWrite(RwStream *stream, const RpGeometry *geometry)
{
    RwPlatformID id = rwID_PCOGL;
    RwInt32 size;
    const RpSkin *skin;

    size = _rpSkinGeometryNativeSize(geometry) - rwCHUNKHEADERSIZE;

    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, size, 0x36003, 0xFFFF))
        return NULL;

    if (!RwStreamWriteInt32(stream, (RwInt32 *)&id, sizeof(RwPlatformID)))
        return NULL;

    skin = *RPSKINGEOMETRYGETCONSTDATA(geometry);

    if (!RwStreamWriteInt32(stream, (const RwInt32 *)&skin->boneData.numBones, sizeof(RwUInt32)))
        return NULL;

    if (!RwStreamWrite(stream, skin->boneData.invBoneToSkinMat, sizeof(RwMatrix) * skin->boneData.numBones))
        return NULL;

    return stream;
}

RwStream *_rpSkinGeometryNativeRead(RwStream *stream, RpGeometry *geometry)
{
    RwUInt32 version;
    RwUInt32 size;
    RwPlatformID id;
    RpSkin *skin;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version))
        return NULL;

    if (version < 0x34000 || version > 0x36003)
    {
        RWERROR((E_RW_BADVERSION));
        return NULL;
    }

    if (!RwStreamReadInt32(stream, (RwInt32 *)&id, sizeof(RwPlatformID)))
        return NULL;

    if (id != rwID_PCOGL)
        return NULL;

    skin = (RpSkin *)RwFreeListAlloc(_rpSkinGlobals.freeList, 0);
    memset(skin, 0, sizeof(RpSkin));

    if (!RwStreamReadInt32(stream, (RwInt32 *)&skin->boneData.numBones, sizeof(RwUInt32)))
        return NULL;

    skin->boneData.invBoneToSkinMat = (RwMatrix *)malloc(sizeof(RwMatrix) * skin->boneData.numBones);

    if (!RwStreamRead(stream, skin->boneData.invBoneToSkinMat, sizeof(RwMatrix) * skin->boneData.numBones))
        return NULL;

    RwMemNative32(skin->boneData.invBoneToSkinMat, sizeof(RwMatrix) * skin->boneData.numBones);

    RpSkinGeometrySetSkin(geometry, skin);

    return stream;
}

RxPipeline *_rpSkinOpenGLPipelineCreate(const RpSkinType type, RxOpenGLAllInOneRenderCallBack renderCB)
{
    RxPipeline *pipe;

    pipe = RxPipelineCreate();

    if (pipe)
    {
        RxLockedPipe *lockedPipe;

        pipe->pluginId = rwID_SKINPLUGIN;
        pipe->pluginData = type;

        lockedPipe = RxPipelineLock(pipe);

        if (lockedPipe)
        {
            RxNodeDefinition *allinoneNodeDef;

            allinoneNodeDef = RxNodeDefinitionGetOpenGLAtomicAllInOne();

            lockedPipe = RxLockedPipeAddFragment(lockedPipe, NULL, allinoneNodeDef, NULL);
            lockedPipe = RxLockedPipeUnlock(lockedPipe);

            if (lockedPipe)
            {
                RxPipelineNode *pipeNode;

                pipeNode = RxPipelineFindNodeByName(pipe, allinoneNodeDef->name, NULL, NULL);

                RxOpenGLAllInOneSetInstanceCallBack(pipeNode, openglSkinAllInOneAtomicInstanceCB);

                openglDefaultReinstanceCB = RxOpenGLAllInOneGetReinstanceCallBack(pipeNode);
                RxOpenGLAllInOneSetReinstanceCallBack(pipeNode, openglSkinAllInOneAtomicReinstanceCB);

                if (renderCB)
                    RxOpenGLAllInOneSetRenderCallBack(pipeNode, renderCB);

                return pipe;
            }
        }

        _rxPipelineDestroy(pipe);
        pipe = NULL;
    }

    return pipe;
}

RwMatrix *_rpSkinOpenGLPrepareAtomicMatrix(RpAtomic *atomic, RpSkin *skin, RpHAnimHierarchy *hierarchy)
{
    if (_rpSkinGlobals.platform.lastHierarchyUsed != hierarchy ||
        _rpSkinGlobals.platform.lastRenderFrame != RWSRCGLOBAL(renderFrame))
    {
        RwInt32 i;
        RwMatrix *matrix;

        _rpSkinPrepareAtomicMatrix(atomic, skin, hierarchy);

        matrix = _rpSkinGlobals.matrixCache.aligned;

        for (i = 0; i < hierarchy->numNodes; i++)
        {
            matrix->flags = 0;
            matrix++;
        }

        _rpSkinGlobals.platform.lastHierarchyUsed = hierarchy;
        _rpSkinGlobals.platform.lastRenderFrame = RWSRCGLOBAL(renderFrame);
    }

    return _rpSkinGlobals.matrixCache.aligned;
}

RwUInt32 _rpSkinOpenGLSkinPlatformGetMaxWeights(const RpSkin *skin)
{
    return skin->platformData.maxWeights;
}

static void SetBones(const RpHAnimHierarchy *hierarchy, const RwMatrix *matrixArray)
{
    static float staticMatrices[128][12];

    {
        RwInt32 i;

        for (i = 0; i < hierarchy->numNodes; i++)
        {
            staticMatrices[i][0] = matrixArray[i].right.x;
            staticMatrices[i][1] = matrixArray[i].up.x;
            staticMatrices[i][2] = matrixArray[i].at.x;
            staticMatrices[i][3] = matrixArray[i].pos.x;
            staticMatrices[i][4] = matrixArray[i].right.y;
            staticMatrices[i][5] = matrixArray[i].up.y;
            staticMatrices[i][6] = matrixArray[i].at.y;
            staticMatrices[i][7] = matrixArray[i].pos.y;
            staticMatrices[i][8] = matrixArray[i].right.z;
            staticMatrices[i][9] = matrixArray[i].up.z;
            staticMatrices[i][10] = matrixArray[i].at.z;
            staticMatrices[i][11] = matrixArray[i].pos.z;
        }
    }

    emu_SkinSetMatrices(&staticMatrices[0][0], hierarchy->numNodes);
}
