#pragma once

#include "../../include/mbr/rtquat.h"
#include "../../os/mbr/ostypes.h"
#include "../../src/baframe.h"
#include "../../src/plcore/bamatrix.h"
#include "../../src/plcore/bamemory.h"
#include "../../src/plcore/batypes.h"
#include "../../tool/anim/rtanim.h"
#include "../../src/plcore/bastream.h"

typedef struct RpHAnimAtomicGlobalVars RpHAnimAtomicGlobalVars;

struct RpHAnimAtomicGlobalVars
{
    RwInt32 engineOffset;
    RwFreeList *HAnimFreeList;
};

typedef struct RpHAnimKeyFrame RpHAnimKeyFrame;

struct RpHAnimKeyFrame
{
    RpHAnimKeyFrame *prevFrame;
    RwReal time;
    RtQuat q;
    RwV3d t;
};

typedef struct RpHAnimInterpFrame RpHAnimInterpFrame;

struct RpHAnimInterpFrame
{
    RpHAnimKeyFrame *keyFrame1;
    RpHAnimKeyFrame *keyFrame2;
    RtQuat q;
    RwV3d t;
};

typedef struct RpHAnimHierarchy RpHAnimHierarchy;

typedef struct RpHAnimNodeInfo RpHAnimNodeInfo;

struct RpHAnimNodeInfo
{
    RwInt32 nodeID;
    RwInt32 nodeIndex;
    RwInt32 flags;
    RwFrame *pFrame;
};

enum RpHAnimHierarchyFlag
{
    rpHANIMHIERARCHYSUBHIERARCHY = 1,
    rpHANIMHIERARCHYNOMATRICES,
    rpHANIMHIERARCHYUPDATEMODELLINGMATRICES = 4096,
    rpHANIMHIERARCHYUPDATELTMS = 8192,
    rpHANIMHIERARCHYLOCALSPACEMATRICES = 16384,
    rpHANIMHIERARCHYFLAGFORCEENUMSIZEINT = 2147483647,
};

typedef RpHAnimHierarchyFlag RpHAnimHierarchyFlag;

struct RpHAnimHierarchy
{
    RwInt32 flags;
    RwInt32 numNodes;
    RwMatrix *pMatrixArray;
    void *pMatrixArrayUnaligned;
    RpHAnimNodeInfo *pNodeInfo;
    RwFrame *parentFrame;
    RpHAnimHierarchy *parentHierarchy;
    RwInt32 rootParentOffset;
    RtAnimInterpolator *currentAnim;
};

typedef struct RpHAnimFrameExtension RpHAnimFrameExtension;

struct RpHAnimFrameExtension
{
    RwInt32 id;
    RpHAnimHierarchy *hierarchy;
};

typedef RtAnimAnimation RpHAnimAnimation;

// functions (defined in rphanim.cpp)
typedef struct FrameLinkToHierarchyData FrameLinkToHierarchyData;

struct FrameLinkToHierarchyData
{
    RpHAnimHierarchy *pHierarchy;
    RwInt32 id;
};

extern "C" RpHAnimAtomicGlobalVars RpHAnimAtomicGlobals;

static RwFrame *HAnimFramesLinkToHierarchy(RwFrame *rootFrame, void *pData);

static RwFrame *HAnimFrameLinkToHierarchy(RwFrame *rootFrame, void *pData);

// static RwInt32 _rpHAnimHierarchyFreeListBlockSize;

// static RwInt32 _rpHAnimHierarchyFreeListPreallocBlocks;

// static RwFreeList _rpHAnimHierarchyFreeList;

void RpHAnimHierarchySetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc);

static void *HAnimOpen(void *instance, RwInt32 offset, RwInt32 size);

static void *HAnimClose(void *instance, RwInt32 offset, RwInt32 size);

static void *HAnimConstructor(void *object, RwInt32 offset, RwInt32 size);

static void *HAnimDestructor(void *object, RwInt32 offset, RwInt32 size);

static void *HAnimCopy(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size);

static RwStream *HAnimWrite(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offsetInObject,
                            RwInt32 sizeInObject);

static RwStream *HAnimRead(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                           RwInt32 sizeInObject);

static RwInt32 HAnimSize(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject);

RwBool RpHAnimPluginAttach();

RpHAnimHierarchy *RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32 *nodeFlags, RwInt32 *nodeIDs,
                                         RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);

RpHAnimHierarchy *RpHAnimHierarchyDestroy(RpHAnimHierarchy *hierarchy);

RpHAnimHierarchy *RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy *parentHierarchy, RwInt32 startNode,
                                                     RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);

RpHAnimHierarchy *RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy *hierarchy, RpHAnimHierarchyFlag flags,
                                                      RwInt32 maxInterpKeyFrameSize);

RpHAnimHierarchy *RpHAnimHierarchyAttach(RpHAnimHierarchy *hierarchy);

RpHAnimHierarchy *RpHAnimHierarchyDetach(RpHAnimHierarchy *hierarchy);

RpHAnimHierarchy *RpHAnimHierarchyAttachFrameIndex(RpHAnimHierarchy *hierarchy, RwInt32 nodeIndex);

RpHAnimHierarchy *RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy *hierarchy, RwInt32 nodeIndex);

RwMatrix *RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy *hierarchy);

RwBool RpHAnimFrameSetHierarchy(RwFrame *frame, RpHAnimHierarchy *hierarchy);

RpHAnimHierarchy *RpHAnimFrameGetHierarchy(RwFrame *frame);

RwBool RpHAnimFrameSetID(RwFrame *frame, RwInt32 id);

RwInt32 RpHAnimFrameGetID(RwFrame *frame);

RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy *hierarchy, RwInt32 ID);

static RwBool HAnimHierarchyUpdateFramesOnly(RpHAnimHierarchy *hierarchy);

RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy *hierarchy);

// RenderWare's node flags (defines, not in the DWARF); the values are the ones CHandObject::PreRender tests
#define rpHANIMPOPPARENTMATRIX 0x01
#define rpHANIMPUSHPARENTMATRIX 0x02
