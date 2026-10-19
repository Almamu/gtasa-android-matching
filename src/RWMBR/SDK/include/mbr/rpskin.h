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
