// rphanim.cpp: all 27 functions drafted, 25 match (funcdiff). Left:
// - RpHAnimHierarchyUpdateMatrices (with HAnimHierarchyUpdateFramesOnly inlined): 2320 bytes against 2244, 737
//   instructions against 721. The structure follows the original's line table (the frames-only path first, then the
//   hierarchy LTM, the dirty-list add and the node loop); what's left is register allocation and the matrix copies'
//   NEON shapes, mostly in the frames-only push/pop switch (84 instructions against 79) and the entry, where the
//   original spills parentMatrix (`&hierarchyLTM`) to the stack and ours keeps it in r12. Tried: the push and pop
//   written as one or two statements.
// - RpHAnimHierarchyCreateSubHierarchy is 4-12 bytes short depending on the shape of its node-count loop; the rest of
//   the function (the parent stack walk and the stores) matches. The original computes the first node's pop bit
//   (`and r0, r0, #1; cmp r0, #0`), skips to numNodes = 1 when it is set, and otherwise `eor`s it with 1 and, behind
//   an `it eq; addeq r1, #0x10`, walks the next nodes adding push - pop until the count is 0 (`bne`). Tried: do/while
//   and while loops with `framesOnStack` starting at 1, 1 - pop, !pop or a ternary, `> 0` and `!= 0` conditions, the
//   pop test before or after the next node's push, and an index-based `for`. The closest is the current shape
//   (matches up to +0x20). Lines (tools/lines.py): pNodeInfo at 1213, the pop test at 1214, the loop at 1219, push at
//   1221, pop at 1225, numNodes++ at 1229.
#include "rphanim.h"
#include <string.h>
#include "../../src/babinfrm.h"
#include "../../src/plcore/babinary.h"
#include "../../src/plcore/badevice.h"
#include "../../src/plcore/balibtyp.h"

typedef struct FrameLinkToHierarchyData FrameLinkToHierarchyData;

struct FrameLinkToHierarchyData
{
    RpHAnimHierarchy *pHierarchy;
    RwInt32 id;
};

// RenderWare's (macros, not in the DWARF)
#define FRAMEEXT(frame) RWPLUGINOFFSET(RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.engineOffset)
#define FRAMEEXTCONST(frame) RWPLUGINOFFSET(const RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.engineOffset)

RpHAnimAtomicGlobalVars RpHAnimAtomicGlobals;

static RwFrame *HAnimFramesLinkToHierarchy(RwFrame *rootFrame, void *pData)
{
    RpHAnimHierarchy *pHierarchy = (RpHAnimHierarchy *)pData;
    RwInt32 i;

    for (i = 0; i < pHierarchy->numNodes; i++)
    {
        if (RpHAnimFrameGetID(rootFrame) == pHierarchy->pNodeInfo[i].nodeID)
        {
            pHierarchy->pNodeInfo[i].pFrame = rootFrame;
        }
    }

    RwFrameUpdateObjects(rootFrame);

    RwFrameForAllChildren(rootFrame, HAnimFramesLinkToHierarchy, pData);

    return rootFrame;
}

static RwFrame *HAnimFrameLinkToHierarchy(RwFrame *rootFrame, void *pData)
{
    FrameLinkToHierarchyData *fdata = (FrameLinkToHierarchyData *)pData;
    RwInt32 i;
    RpHAnimHierarchy *pHierarchy;

    if (RpHAnimFrameGetID(rootFrame) == fdata->id)
    {
        pHierarchy = fdata->pHierarchy;

        for (i = 0; i < pHierarchy->numNodes; i++)
        {
            if (pHierarchy->pNodeInfo[i].nodeID == fdata->id)
            {
                pHierarchy->pNodeInfo[i].pFrame = rootFrame;
            }
        }
    }

    RwFrameUpdateObjects(rootFrame);

    RwFrameForAllChildren(rootFrame, HAnimFrameLinkToHierarchy, pData);

    return rootFrame;
}

static RwInt32 _rpHAnimHierarchyFreeListBlockSize = 128;
static RwInt32 _rpHAnimHierarchyFreeListPreallocBlocks = 1;
static RwFreeList _rpHAnimHierarchyFreeList;

void RpHAnimHierarchySetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rpHAnimHierarchyFreeListBlockSize = blockSize;
    _rpHAnimHierarchyFreeListPreallocBlocks = numBlocksToPrealloc;
}

static void *HAnimOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    RtAnimInterpolatorInfo interpInfo;

    RpHAnimAtomicGlobals.HAnimFreeList =
        RwFreeListCreateAndPreallocateSpace(sizeof(RpHAnimHierarchy), _rpHAnimHierarchyFreeListBlockSize, 4,
                                            _rpHAnimHierarchyFreeListPreallocBlocks, &_rpHAnimHierarchyFreeList);

    if (!RpHAnimAtomicGlobals.HAnimFreeList)
    {
        instance = NULL;
    }

    interpInfo.typeID = rpHANIMSTDKEYFRAMETYPEID;
    interpInfo.interpKeyFrameSize = sizeof(RpHAnimInterpFrame);
    interpInfo.animKeyFrameSize = sizeof(RpHAnimKeyFrame);
    interpInfo.keyFrameApplyCB = RpHAnimKeyFrameApply;
    interpInfo.keyFrameBlendCB = RpHAnimKeyFrameBlend;
    interpInfo.keyFrameInterpolateCB = RpHAnimKeyFrameInterpolate;
    interpInfo.keyFrameAddCB = RpHAnimKeyFrameAdd;
    interpInfo.keyFrameMulRecipCB = RpHAnimKeyFrameMulRecip;
    interpInfo.keyFrameStreamReadCB = RpHAnimKeyFrameStreamRead;
    interpInfo.keyFrameStreamWriteCB = RpHAnimKeyFrameStreamWrite;
    interpInfo.keyFrameStreamGetSizeCB = RpHAnimKeyFrameStreamGetSize;
    interpInfo.customDataSize = 0;

    RtAnimRegisterInterpolationScheme(&interpInfo);

    return instance;
}

static void *HAnimClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RpHAnimAtomicGlobals.HAnimFreeList)
    {
        RwFreeListDestroy(RpHAnimAtomicGlobals.HAnimFreeList);
        RpHAnimAtomicGlobals.HAnimFreeList = NULL;
    }

    return instance;
}

static void *HAnimConstructor(void *object, RwInt32 offset, RwInt32 size)
{
    RpHAnimFrameExtension *frameExt = FRAMEEXT(object);

    frameExt->id = -1;
    frameExt->hierarchy = NULL;

    return object;
}

static void *HAnimDestructor(void *object, RwInt32 offset, RwInt32 size)
{
    RpHAnimFrameExtension *frameExt = FRAMEEXT(object);

    if (frameExt->hierarchy)
    {
        RpHAnimHierarchy *pHierarchy = frameExt->hierarchy;
        RwInt32 frameNum;

        for (frameNum = 0; frameNum < pHierarchy->numNodes; frameNum++)
        {
            pHierarchy->pNodeInfo[frameNum].pFrame = NULL;
        }

        if (pHierarchy->parentFrame == object)
        {
            RpHAnimHierarchyDestroy(pHierarchy);
        }

        frameExt->hierarchy = NULL;
    }

    frameExt->id = -1;

    return object;
}

static void *HAnimCopy(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    const RpHAnimFrameExtension *srcFrameExt;
    RpHAnimFrameExtension *dstFrameExt;

    srcFrameExt = FRAMEEXTCONST(srcObject);
    dstFrameExt = FRAMEEXT(dstObject);

    dstFrameExt->id = srcFrameExt->id;

    if (srcFrameExt->hierarchy && !(srcFrameExt->hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
    {
        RpHAnimHierarchy *srcHierarchy = srcFrameExt->hierarchy;

        {
            RpHAnimHierarchy *dstHierarchy;
            RwInt32 i;

            dstHierarchy =
                RpHAnimHierarchyCreate(srcHierarchy->numNodes, NULL, NULL, (RpHAnimHierarchyFlag)srcHierarchy->flags,
                                       srcHierarchy->currentAnim->maxInterpKeyFrameSize);

            for (i = 0; i < dstHierarchy->numNodes; i++)
            {
                dstHierarchy->pNodeInfo[i].pFrame = NULL;
                dstHierarchy->pNodeInfo[i].flags = srcHierarchy->pNodeInfo[i].flags;
                dstHierarchy->pNodeInfo[i].nodeIndex = srcHierarchy->pNodeInfo[i].nodeIndex;
                dstHierarchy->pNodeInfo[i].nodeID = srcHierarchy->pNodeInfo[i].nodeID;
            }

            dstFrameExt->hierarchy = dstHierarchy;
            dstHierarchy->parentFrame = (RwFrame *)dstObject;
        }
    }

    return dstObject;
}

static RwStream *HAnimWrite(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offsetInObject,
                            RwInt32 sizeInObject)
{
    RwInt32 i;
    const RpHAnimFrameExtension *frameExt;
    RpHAnimNodeInfo *pNodeInfo;
    RpHAnimHierarchy *animHierarchy;
    RwInt32 streamVersion = rpHANIMSTREAMCURRENTVERSION;

    if (!RwStreamWriteInt32(stream, &streamVersion, sizeof(RwInt32)))
    {
        return NULL;
    }

    frameExt = FRAMEEXTCONST(object);

    if (!RwStreamWriteInt32(stream, &frameExt->id, sizeof(RwInt32)))
    {
        return NULL;
    }

    animHierarchy = frameExt->hierarchy;

    if (animHierarchy && !(animHierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
    {
        if (!RwStreamWriteInt32(stream, &animHierarchy->numNodes, sizeof(RwInt32)))
        {
            return NULL;
        }

        if (!RwStreamWriteInt32(stream, &animHierarchy->flags, sizeof(RwInt32)))
        {
            return NULL;
        }

        if (!RwStreamWriteInt32(stream, &animHierarchy->currentAnim->maxInterpKeyFrameSize, sizeof(RwInt32)))
        {
            return NULL;
        }

        pNodeInfo = animHierarchy->pNodeInfo;

        for (i = 0; i < animHierarchy->numNodes; i++)
        {
            if (!RwStreamWriteInt32(stream, &pNodeInfo->nodeID, sizeof(RwInt32)))
            {
                return NULL;
            }

            if (!RwStreamWriteInt32(stream, &pNodeInfo->nodeIndex, sizeof(RwInt32)))
            {
                return NULL;
            }

            if (!RwStreamWriteInt32(stream, &pNodeInfo->flags, sizeof(RwInt32)))
            {
                return NULL;
            }

            pNodeInfo++;
        }
    }
    else
    {
        RwInt32 numNodes = 0;

        if (!RwStreamWriteInt32(stream, &numNodes, sizeof(RwInt32)))
        {
            return NULL;
        }
    }

    return stream;
}

static RwStream *HAnimRead(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                           RwInt32 sizeInObject)
{
    RwInt32 i;
    RwInt32 numNodes;
    RwInt32 streamVersion;
    RpHAnimNodeInfo *pNodeInfo;
    RpHAnimHierarchy *pHierarchy;
    RpHAnimFrameExtension *frameExt = FRAMEEXT(object);

    if (!RwStreamReadInt32(stream, &streamVersion, sizeof(RwInt32)))
    {
        return NULL;
    }

    if (streamVersion != rpHANIMSTREAMCURRENTVERSION)
    {
        return NULL;
    }

    if (!RwStreamReadInt32(stream, &frameExt->id, sizeof(RwInt32)))
    {
        return NULL;
    }

    if (!RwStreamReadInt32(stream, &numNodes, sizeof(RwInt32)))
    {
        return NULL;
    }

    if (numNodes > 0)
    {
        RpHAnimHierarchyFlag flags;
        RwInt32 maxInterpKeyFrameSize;

        if (!RwStreamReadInt32(stream, (RwInt32 *)&flags, sizeof(RwInt32)))
        {
            return NULL;
        }

        if (!RwStreamReadInt32(stream, &maxInterpKeyFrameSize, sizeof(RwInt32)))
        {
            return NULL;
        }

        pHierarchy = (RpHAnimHierarchy *)RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, 0);
        memset(pHierarchy, 0, sizeof(RpHAnimHierarchy));

        if (pHierarchy)
        {
            pHierarchy->currentAnim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);
            pHierarchy->flags = flags;
            pHierarchy->numNodes = numNodes;
            pHierarchy->parentFrame = (RwFrame *)object;
            pHierarchy->parentHierarchy = pHierarchy;

            if (!(pHierarchy->flags & rpHANIMHIERARCHYNOMATRICES))
            {
                void *ptr = RwMalloc(sizeof(RwMatrix) * numNodes + 15, 0);

                memset(ptr, 0, sizeof(RwMatrix) * numNodes + 15);
                pHierarchy->pMatrixArray = (RwMatrix *)(((RwUInt32)ptr + 15) & ~15);
                pHierarchy->pMatrixArrayUnaligned = ptr;
            }
            else
            {
                pHierarchy->pMatrixArray = NULL;
                pHierarchy->pMatrixArrayUnaligned = NULL;
            }

            pHierarchy->pNodeInfo = (RpHAnimNodeInfo *)RwMalloc(sizeof(RpHAnimNodeInfo) * numNodes, 0);
            memset(pHierarchy->pNodeInfo, 0, sizeof(RpHAnimNodeInfo) * numNodes);

            pNodeInfo = pHierarchy->pNodeInfo;

            for (i = 0; i < pHierarchy->numNodes; i++)
            {
                if (!RwStreamReadInt32(stream, &pNodeInfo->nodeID, sizeof(RwInt32)))
                {
                    return NULL;
                }

                if (!RwStreamReadInt32(stream, &pNodeInfo->nodeIndex, sizeof(RwInt32)))
                {
                    return NULL;
                }

                if (!RwStreamReadInt32(stream, &pNodeInfo->flags, sizeof(RwInt32)))
                {
                    return NULL;
                }

                pNodeInfo->pFrame = NULL;
                pNodeInfo++;
            }
        }

        frameExt->hierarchy = pHierarchy;
    }
    else
    {
        // FAKEMATCH (#501): the same return as below; without it the numNodes <= 0 exit gets its own block in the middle
        return stream;
    }

    return stream;
}

static RwInt32 HAnimSize(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    RwBool needToStream;
    const RpHAnimFrameExtension *frameExt = FRAMEEXTCONST(object);

    needToStream = (frameExt->id != -1) || (frameExt->hierarchy != NULL);

    if (needToStream)
    {
        RwInt32 size;

        size = sizeof(RwInt32) * 3;

        if (frameExt->hierarchy && !(frameExt->hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
        {
            size += sizeof(RwInt32) * 2;
            size += frameExt->hierarchy->numNodes * sizeof(RwInt32) * 3;
        }

        return size;
    }

    return 0;
}

RwBool RpHAnimPluginAttach()
{
    RwInt32 success;

    success = RwEngineRegisterPlugin(0, rwID_HANIMPLUGIN, HAnimOpen, HAnimClose);

    if (success < 0)
    {
        return FALSE;
    }

    RpHAnimAtomicGlobals.engineOffset = RwFrameRegisterPlugin(sizeof(RpHAnimFrameExtension), rwID_HANIMPLUGIN,
                                                              HAnimConstructor, HAnimDestructor, HAnimCopy);

    success = RwFrameRegisterPluginStream(rwID_HANIMPLUGIN, HAnimRead, HAnimWrite, HAnimSize);

    if (RpHAnimAtomicGlobals.engineOffset < 0 || success < 0)
    {
        return FALSE;
    }

    return TRUE;
}

RpHAnimHierarchy *RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32 *nodeFlags, RwInt32 *nodeIDs,
                                         RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize)
{
    RpHAnimHierarchy *pHierarchy;
    void *ptr;
    RwInt32 node;

    pHierarchy = (RpHAnimHierarchy *)RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, 0);

    pHierarchy->currentAnim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);
    pHierarchy->flags = flags;
    pHierarchy->numNodes = numNodes;
    pHierarchy->parentFrame = NULL;

    if (!(flags & rpHANIMHIERARCHYNOMATRICES))
    {
        ptr = RwMalloc(sizeof(RwMatrix) * numNodes + 15, 0);
        pHierarchy->pMatrixArray = (RwMatrix *)(((RwUInt32)ptr + 15) & ~15);
        pHierarchy->pMatrixArrayUnaligned = ptr;
    }
    else
    {
        pHierarchy->pMatrixArray = NULL;
        pHierarchy->pMatrixArrayUnaligned = NULL;
    }

    pHierarchy->pNodeInfo = (RpHAnimNodeInfo *)RwMalloc(sizeof(RpHAnimNodeInfo) * numNodes, 0);

    for (node = 0; node < numNodes; node++)
    {
        pHierarchy->pNodeInfo[node].pFrame = NULL;

        if (nodeIDs)
        {
            pHierarchy->pNodeInfo[node].nodeID = nodeIDs[node];
        }

        pHierarchy->pNodeInfo[node].nodeIndex = node;

        if (nodeFlags)
        {
            pHierarchy->pNodeInfo[node].flags = nodeFlags[node];
        }
    }

    pHierarchy->parentHierarchy = pHierarchy;

    return pHierarchy;
}

RpHAnimHierarchy *RpHAnimHierarchyDestroy(RpHAnimHierarchy *hierarchy)
{
    RwFrame *parentFrame = hierarchy->parentFrame;

    if (!(hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY))
    {
        if (!(hierarchy->flags & rpHANIMHIERARCHYNOMATRICES))
        {
            RwFree(hierarchy->pMatrixArrayUnaligned);
        }

        RwFree(hierarchy->pNodeInfo);
    }

    hierarchy->pNodeInfo = NULL;
    hierarchy->pMatrixArray = NULL;
    hierarchy->pMatrixArrayUnaligned = NULL;

    RtAnimInterpolatorDestroy(hierarchy->currentAnim);

    RwFreeListFree(RpHAnimAtomicGlobals.HAnimFreeList, hierarchy);

    if (parentFrame)
    {
        RpHAnimFrameExtension *frameExt = FRAMEEXT(parentFrame);

        frameExt->hierarchy = NULL;
    }

    return NULL;
}

RpHAnimHierarchy *RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy *parentHierarchy, RwInt32 startNode,
                                                     RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize)
{
    void *ptr;
    RpHAnimHierarchy *pHierarchy;
    RwInt32 numNodes;
    RwInt32 framesOnStack;
    RpHAnimNodeInfo *pNodeInfo;

    numNodes = 0;
    framesOnStack = 1;
    pNodeInfo = &parentHierarchy->pNodeInfo[startNode];

    for (;;)
    {
        numNodes++;

        if (pNodeInfo->flags & rpHANIMPOPPARENTMATRIX)
        {
            framesOnStack--;
        }

        if (!framesOnStack)
        {
            break;
        }

        pNodeInfo++;

        if (pNodeInfo->flags & rpHANIMPUSHPARENTMATRIX)
        {
            framesOnStack++;
        }
    }

    ptr = RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, 0);
    pHierarchy = (RpHAnimHierarchy *)ptr;

    pHierarchy->flags = flags | rpHANIMHIERARCHYSUBHIERARCHY;
    pHierarchy->numNodes = numNodes;
    pHierarchy->currentAnim = RtAnimInterpolatorCreateSubInterpolator(parentHierarchy->currentAnim, startNode, numNodes,
                                                                      maxInterpKeyFrameSize);

    if (startNode == 0)
    {
        pHierarchy->rootParentOffset = -1;
    }
    else
    {
        RwInt32 i;
        RwInt32 pNodeStack[32];
        RwInt32 *pNodeStackPtr = pNodeStack;
        RwInt32 parentNode = -1;

        for (i = 0; i < startNode; i++)
        {
            if (parentHierarchy->pNodeInfo[i].flags & rpHANIMPUSHPARENTMATRIX)
            {
                *pNodeStackPtr++ = parentNode;
            }

            if (parentHierarchy->pNodeInfo[i].flags & rpHANIMPOPPARENTMATRIX)
            {
                parentNode = *--pNodeStackPtr;
            }
            else
            {
                parentNode = i;
            }
        }

        pHierarchy->rootParentOffset = parentNode;
    }

    pHierarchy->parentFrame = parentHierarchy->pNodeInfo[startNode].pFrame;
    pHierarchy->pMatrixArray = &parentHierarchy->pMatrixArray[startNode];
    pHierarchy->pMatrixArrayUnaligned = NULL;
    pHierarchy->parentHierarchy = parentHierarchy;
    pHierarchy->pNodeInfo = &parentHierarchy->pNodeInfo[startNode];

    return pHierarchy;
}

RpHAnimHierarchy *RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy *hierarchy, RpHAnimHierarchyFlag flags,
                                                      RwInt32 maxInterpKeyFrameSize)
{
    RpHAnimHierarchy *pNewHierarchy;
    RwInt32 numNodes;
    RwInt32 i;

    numNodes = hierarchy->numNodes;

    pNewHierarchy = RpHAnimHierarchyCreate(numNodes, NULL, NULL, flags, maxInterpKeyFrameSize);

    for (i = 0; i < pNewHierarchy->numNodes; i++)
    {
        pNewHierarchy->pNodeInfo[i].pFrame = NULL;
        pNewHierarchy->pNodeInfo[i].flags = hierarchy->pNodeInfo[i].flags;
        pNewHierarchy->pNodeInfo[i].nodeIndex = hierarchy->pNodeInfo[i].nodeIndex;
        pNewHierarchy->pNodeInfo[i].nodeID = hierarchy->pNodeInfo[i].nodeID;
    }

    return pNewHierarchy;
}

RpHAnimHierarchy *RpHAnimHierarchyAttach(RpHAnimHierarchy *hierarchy)
{
    HAnimFramesLinkToHierarchy(hierarchy->parentFrame, (void *)hierarchy);

    return hierarchy;
}

RpHAnimHierarchy *RpHAnimHierarchyDetach(RpHAnimHierarchy *hierarchy)
{
    RwInt32 i;

    for (i = 0; i < hierarchy->numNodes; i++)
    {
        hierarchy->pNodeInfo[i].pFrame = NULL;
    }

    return hierarchy;
}

RpHAnimHierarchy *RpHAnimHierarchyAttachFrameIndex(RpHAnimHierarchy *hierarchy, RwInt32 nodeIndex)
{
    FrameLinkToHierarchyData linkInfo;

    linkInfo.id = hierarchy->pNodeInfo[nodeIndex].nodeID;
    linkInfo.pHierarchy = hierarchy;

    HAnimFrameLinkToHierarchy(hierarchy->parentFrame, (void *)&linkInfo);

    return hierarchy;
}

RpHAnimHierarchy *RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy *hierarchy, RwInt32 nodeIndex)
{
    hierarchy->pNodeInfo[nodeIndex].pFrame = NULL;

    return hierarchy;
}

RwMatrix *RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy *hierarchy)
{
    RwMatrix *result;

    result = hierarchy->pMatrixArray;

    return result;
}

RwBool RpHAnimFrameSetHierarchy(RwFrame *frame, RpHAnimHierarchy *hierarchy)
{
    RpHAnimFrameExtension *frameExt = FRAMEEXT(frame);

    if (frameExt->hierarchy)
    {
        frameExt->hierarchy->parentFrame = NULL;
    }

    frameExt->hierarchy = hierarchy;

    if (hierarchy)
    {
        hierarchy->parentFrame = frame;
    }

    return TRUE;
}

RpHAnimHierarchy *RpHAnimFrameGetHierarchy(RwFrame *frame)
{
    RpHAnimFrameExtension *frameExt;
    RpHAnimHierarchy *result;

    frameExt = FRAMEEXT(frame);
    result = frameExt->hierarchy;

    return result;
}

RwBool RpHAnimFrameSetID(RwFrame *frame, RwInt32 id)
{
    RpHAnimFrameExtension *frameExt = FRAMEEXT(frame);

    frameExt->id = id;

    return TRUE;
}

RwInt32 RpHAnimFrameGetID(RwFrame *frame)
{
    RwInt32 result;
    RpHAnimFrameExtension *frameExt;

    frameExt = FRAMEEXT(frame);
    result = frameExt->id;

    return result;
}

RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy *hierarchy, RwInt32 ID)
{
    RwInt32 result = -1;
    RwInt32 i;
    RpHAnimNodeInfo *pNodeInfo = hierarchy->pNodeInfo;

    for (i = 0; i < hierarchy->numNodes; i++)
    {
        if (pNodeInfo->nodeID == ID)
        {
            result = i;
            break;
        }

        pNodeInfo++;
    }

    return result;
}

// RenderWare's (not in the DWARF)
#define rpHANIMMAXSTACKDEPTH 32
#define rtANIMGETINTERPFRAME(anim, nodeIndex) \
    ((void *)(((RwUInt8 *)&((anim)[1])) + (nodeIndex) * (anim)->currentInterpKeyFrameSize))
#define RwFrameGetRootMacro(_f) ((_f)->root)

static RwBool HAnimHierarchyUpdateFramesOnly(RpHAnimHierarchy *hierarchy)
{
    RwMatrix parentStack[rpHANIMMAXSTACKDEPTH];
    RwUInt32 flags;
    RwFrame *parentFrame;
    RwMatrix parentMatrix;
    RwInt32 iNode;
    RwInt32 keyFrameSize;
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;
    RwMatrix *stackTop;

    flags = hierarchy->flags;

    parentFrame = RwFrameGetParent(hierarchy->parentFrame);

    if (parentFrame)
    {
        if (!RwFrameDirty(parentFrame))
        {
            parentMatrix = *RwFrameGetLTM(parentFrame);
        }
        else
        {
            RwMatrix tempMatrix;

            parentMatrix = parentFrame->modelling;

            for (parentFrame = RwFrameGetParent(parentFrame); parentFrame; parentFrame = RwFrameGetParent(parentFrame))
            {
                tempMatrix = parentMatrix;
                RwMatrixMultiply(&parentMatrix, &tempMatrix, &parentFrame->modelling);
            }
        }
    }
    else
    {
        RwMatrixSetIdentityMacro(&parentMatrix);
    }

    if (flags & rpHANIMHIERARCHYUPDATELTMS)
    {
        if (!(rwObjectGetPrivateFlags(RwFrameGetRootMacro(hierarchy->parentFrame)) &
              (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)))
        {
            rwLinkListAddLLLink(&RWSRCGLOBAL(dirtyFrameList),
                                &RwFrameGetRootMacro(hierarchy->parentFrame)->inDirtyListLink);

            rwObjectSetPrivateFlags(RwFrameGetRootMacro(hierarchy->parentFrame),
                                    rwObjectGetPrivateFlags(RwFrameGetRootMacro(hierarchy->parentFrame)) |
                                        rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
        }
    }

    keyFrameSize = hierarchy->currentAnim->currentInterpKeyFrameSize;
    keyFrameApplyCB = hierarchy->currentAnim->keyFrameApplyCB;

    stackTop = parentStack;

    for (iNode = 0; iNode < hierarchy->numNodes; iNode++)
    {
        RwMatrix nodeModelMatrix;
        RwMatrix nodeMatrix;
        RwFrame *nodeFrame;

        RwMatrixSetIdentityMacro(&nodeMatrix);
        RwMatrixSetIdentityMacro(&nodeModelMatrix);

        if (keyFrameApplyCB == RpHAnimKeyFrameApply)
        {
            RtQuatUnitConvertToMatrix(&((RpHAnimInterpFrame *)rtANIMGETINTERPFRAME(hierarchy->currentAnim, iNode))->q,
                                      &nodeMatrix);
            nodeMatrix.pos = ((RpHAnimInterpFrame *)rtANIMGETINTERPFRAME(hierarchy->currentAnim, iNode))->t;
        }
        else
        {
            keyFrameApplyCB(&nodeMatrix, rtANIMGETINTERPFRAME(hierarchy->currentAnim, iNode));
        }

        RwMatrixMultiply(&nodeModelMatrix, &nodeMatrix, &parentMatrix);

        nodeFrame = hierarchy->pNodeInfo[iNode].pFrame;

        if (nodeFrame)
        {
            if (flags & rpHANIMHIERARCHYUPDATEMODELLINGMATRICES)
            {
                nodeFrame->modelling = nodeMatrix;

                if (!(flags & rpHANIMHIERARCHYUPDATELTMS))
                {
                    RwFrameUpdateObjects(nodeFrame);
                }
            }

            if (flags & rpHANIMHIERARCHYUPDATELTMS)
            {
                nodeFrame->ltm = nodeModelMatrix;

                rwObjectSetPrivateFlags(nodeFrame, (rwObjectGetPrivateFlags(nodeFrame) &
                                                    ~(rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ)) |
                                                       rwFRAMEPRIVATESUBTREESYNCOBJ);
            }
        }

        switch (hierarchy->pNodeInfo[iNode].flags & (rpHANIMPUSHPARENTMATRIX | rpHANIMPOPPARENTMATRIX))
        {
        case 0:
            parentMatrix = nodeModelMatrix;
            break;

        case rpHANIMPOPPARENTMATRIX:
            parentMatrix = *--stackTop;
            break;

        case rpHANIMPUSHPARENTMATRIX:
            *stackTop++ = parentMatrix;
            parentMatrix = nodeModelMatrix;
            break;

        default:
            break;
        }
    }

    return TRUE;
}

RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy *hierarchy)
{
    RwUInt32 flags;
    RwBool needHierarchyLTM;
    RwFrame *hierarchyRootFrame;
    RwMatrix hierarchyLTM;
    RwMatrix identity;
    RwInt32 keyFrameSize;
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;
    RwMatrix *parentStack[rpHANIMMAXSTACKDEPTH];
    RwMatrix **stackTop;
    RwMatrix *parentMatrix;
    RwInt32 iNode;
    RpHAnimNodeInfo *nodeInfo;
    RwMatrix *nodeMatrix;
    void *nodeInterpFrame;

    flags = hierarchy->flags;

    if (flags & rpHANIMHIERARCHYNOMATRICES)
    {
        return HAnimHierarchyUpdateFramesOnly(hierarchy);
    }

    if ((flags & rpHANIMHIERARCHYSUBHIERARCHY) && (hierarchy->rootParentOffset != -1))
    {
        parentMatrix = &hierarchy->parentHierarchy->pMatrixArray[hierarchy->rootParentOffset];
        needHierarchyLTM = ((flags & (rpHANIMHIERARCHYUPDATELTMS | rpHANIMHIERARCHYLOCALSPACEMATRICES)) ==
                            (rpHANIMHIERARCHYUPDATELTMS | rpHANIMHIERARCHYLOCALSPACEMATRICES));
    }
    else if (flags & rpHANIMHIERARCHYLOCALSPACEMATRICES)
    {
        RwMatrixSetIdentityMacro(&identity);
        parentMatrix = &identity;
        needHierarchyLTM = (flags & rpHANIMHIERARCHYUPDATELTMS);
    }
    else
    {
        parentMatrix = &hierarchyLTM;
        needHierarchyLTM = TRUE;
    }

    if (needHierarchyLTM)
    {
        if (hierarchy->parentFrame && (hierarchyRootFrame = RwFrameGetParent(hierarchy->parentFrame)))
        {
            RwFrame *parentFrame;

            if (!RwFrameDirty(hierarchyRootFrame))
            {
                hierarchyLTM = *RwFrameGetLTM(hierarchyRootFrame);
            }
            else
            {
                RwMatrix tempMatrix;

                hierarchyLTM = hierarchyRootFrame->modelling;

                for (parentFrame = RwFrameGetParent(hierarchyRootFrame); parentFrame;
                     parentFrame = RwFrameGetParent(parentFrame))
                {
                    tempMatrix = hierarchyLTM;
                    RwMatrixMultiply(&hierarchyLTM, &tempMatrix, &parentFrame->modelling);
                }
            }
        }
        else
        {
            RwMatrixSetIdentityMacro(&hierarchyLTM);
        }
    }

    if (flags & rpHANIMHIERARCHYUPDATELTMS)
    {
        if (!(rwObjectGetPrivateFlags(RwFrameGetRootMacro(hierarchy->parentFrame)) &
              (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)))
        {
            rwLinkListAddLLLink(&RWSRCGLOBAL(dirtyFrameList),
                                &RwFrameGetRootMacro(hierarchy->parentFrame)->inDirtyListLink);

            rwObjectSetPrivateFlags(RwFrameGetRootMacro(hierarchy->parentFrame),
                                    rwObjectGetPrivateFlags(RwFrameGetRootMacro(hierarchy->parentFrame)) |
                                        rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
        }
    }

    keyFrameApplyCB = hierarchy->currentAnim->keyFrameApplyCB;
    keyFrameSize = hierarchy->currentAnim->currentInterpKeyFrameSize;
    stackTop = parentStack;
    nodeInfo = hierarchy->pNodeInfo;
    nodeMatrix = hierarchy->pMatrixArray;
    nodeInterpFrame = rtANIMGETINTERPFRAME(hierarchy->currentAnim, 0);

    for (iNode = 0; iNode < hierarchy->numNodes; iNode++)
    {
        RwMatrix nodeModelMatrix;
        RwFrame *nodeFrame;

        RwMatrixSetIdentityMacro(&nodeModelMatrix);

        if (keyFrameApplyCB == RpHAnimKeyFrameApply)
        {
            RpHAnimInterpFrame *iFrame = (RpHAnimInterpFrame *)nodeInterpFrame;

            RtQuatUnitConvertToMatrix(&iFrame->q, &nodeModelMatrix);
            nodeModelMatrix.pos = iFrame->t;
        }
        else
        {
            keyFrameApplyCB(&nodeModelMatrix, nodeInterpFrame);
        }

        RwMatrixMultiply(nodeMatrix, &nodeModelMatrix, parentMatrix);

        nodeFrame = nodeInfo->pFrame;

        if (nodeFrame)
        {
            if (flags & rpHANIMHIERARCHYUPDATEMODELLINGMATRICES)
            {
                nodeFrame->modelling = nodeModelMatrix;

                if (!(flags & rpHANIMHIERARCHYUPDATELTMS))
                {
                    RwFrameUpdateObjects(nodeFrame);
                }
            }

            if (flags & rpHANIMHIERARCHYUPDATELTMS)
            {
                if (flags & rpHANIMHIERARCHYLOCALSPACEMATRICES)
                {
                    RwMatrixMultiply(&nodeFrame->ltm, nodeMatrix, &hierarchyLTM);
                }
                else
                {
                    nodeFrame->ltm = *nodeMatrix;
                }

                rwObjectSetPrivateFlags(nodeFrame, (rwObjectGetPrivateFlags(nodeFrame) &
                                                    ~(rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ)) |
                                                       rwFRAMEPRIVATESUBTREESYNCOBJ);
            }
        }

        switch (nodeInfo->flags & (rpHANIMPUSHPARENTMATRIX | rpHANIMPOPPARENTMATRIX))
        {
        case 0:
            parentMatrix = nodeMatrix;
            break;

        case rpHANIMPOPPARENTMATRIX:
            stackTop--;
            parentMatrix = *stackTop;
            break;

        case rpHANIMPUSHPARENTMATRIX:
            *stackTop++ = parentMatrix;
            parentMatrix = nodeMatrix;
            break;

        default:
            break;
        }

        nodeInterpFrame = (void *)((RwUInt8 *)nodeInterpFrame + keyFrameSize);
        nodeInfo++;
        nodeMatrix++;
    }

    return TRUE;
}
