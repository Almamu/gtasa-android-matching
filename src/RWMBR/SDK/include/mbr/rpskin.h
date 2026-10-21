#pragma once

#include "../../os/mbr/ostypes.h"

typedef struct RwMatrixWeights RwMatrixWeights;

struct RwMatrixWeights
{
    RwReal w0;
    RwReal w1;
    RwReal w2;
    RwReal w3;
};

typedef struct RpSkin RpSkin;

enum RpSkinType
{
    rpNASKINTYPE,
    rpSKINTYPEGENERIC,
    rpSKINTYPEMATFX,
    rpSKINTYPETOON,
    rpSKINTYPEFORCEENUMSIZEINT = 2147483647,
};

typedef RpSkinType RpSkinType;

enum RpSkinOpenGLPipeline
{
    rpNASKINOPENGLPIPELINE,
    rpSKINOPENGLPIPELINEGENERIC,
    rpSKINOPENGLPIPELINEMATFX,
    rpSKINOPENGLPIPELINETOON,
    rpSKINOPENGLPIPELINEMATFXTOON,
    rpSKINOPENGLPIPELINEMAX,
    rpSKINOPENGLPIPELINEFORCEENUMSIZEINT = 2147483647,
};

typedef RpSkinOpenGLPipeline RpSkinOpenGLPipeline;

struct RpAtomic;
struct RpGeometry;
struct RpHAnimHierarchy;
struct RwMatrixTag;

// defined in RWMBR/SDK/plugin/skin2/rpskin.cpp, with C linkage
extern "C" RpHAnimHierarchy *RpSkinAtomicGetHAnimHierarchy(const RpAtomic *atomic);
extern "C" RpSkin *RpSkinGeometryGetSkin(RpGeometry *geometry);
extern "C" RwUInt32 RpSkinGetNumBones(RpSkin *skin);
extern "C" RwMatrixWeights *RpSkinGetVertexBoneWeights(RpSkin *skin);
extern "C" RpAtomic *RpSkinAtomicSetHAnimHierarchy(RpAtomic *atomic, RpHAnimHierarchy *hierarchy);
extern "C" const RwMatrixTag *RpSkinGetSkinToBoneMatrices(RpSkin *skin);
