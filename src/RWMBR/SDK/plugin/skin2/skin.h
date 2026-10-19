#pragma once

#include "../../include/mbr/rpskin.h"
#include "../../os/mbr/ostypes.h"
#include "../hanim/rphanim.h"
#include "mbr/skinmbr.h"
#include "../../src/plcore/balibtyp.h"
#include "../../src/plcore/bamatrix.h"
#include "../../src/plcore/bamemory.h"

enum SkinPipeline
{
    rpNASKINPIPELINE,
    rpSKINPIPELINESKINGENERIC,
    rpSKINPIPELINESKINMATFX,
    rpSKINPIPELINESKINTOON = 4,
    rpSKINPIPELINEFORCEENUMSIZEINT = 2147483647,
};

typedef void *SkinUnaligned;

typedef struct SkinPlatformData SkinPlatformData;

typedef struct SkinGlobalPlatform SkinGlobalPlatform;

typedef struct SkinSplitData SkinSplitData;

struct SkinSplitData
{
    RwUInt32 boneLimit;
    RwUInt32 numMeshes;
    RwUInt32 numRLE;
    RwUInt8 *matrixRemapIndices;
    RwUInt8 *meshRLECount;
    RwUInt8 *meshRLE;
};

typedef struct SkinBoneData SkinBoneData;

struct SkinBoneData
{
    RwUInt32 numBones;
    RwUInt32 numUsedBones;
    RwUInt8 *usedBoneList;
    RwMatrix *invBoneToSkinMat;
};

typedef struct SkinVertexMaps SkinVertexMaps;

struct SkinVertexMaps
{
    RwUInt32 maxWeights;
    RwUInt32 *matrixIndices;
    RwMatrixWeights *matrixWeights;
};

struct RpSkin
{
    SkinBoneData boneData;
    SkinVertexMaps vertexMaps;
    SkinPlatformData platformData;
    SkinSplitData skinSplitData;
    SkinUnaligned *unaligned;
};

typedef struct SkinAtomicData SkinAtomicData;

struct SkinAtomicData
{
    RpHAnimHierarchy *hierarchy;
};

typedef struct SkinMatrixCache SkinMatrixCache;

struct SkinMatrixCache
{
    RwMatrix *aligned;
    SkinUnaligned unaligned;
};

typedef struct SkinGlobals SkinGlobals;

struct SkinGlobals
{
    RwInt32 engineOffset;
    RwInt32 atomicOffset;
    RwInt32 geometryOffset;
    SkinMatrixCache matrixCache;
    RwUInt32 numMatrices;
    RwFreeList *freeList;
    RwModuleInfo module;
    SkinGlobalPlatform platform;
    SkinSplitData *skinSplitData;
};

// defined in mbr/skinmbr.cpp
extern "C" SkinGlobals _rpSkinGlobals;
