#pragma once

#include "../../../os/mbr/ostypes.h"
#include "../../../src/baframe.h"
#include "../../../src/batextur.h"
#include "../../../src/plcore/baimmedi.h"
#include "../../../world/pipe/p2/mbr/openglpipe.h"

struct MatFXBumpMapData
{
    RwFrame *frame;
    RwTexture *texture;
    RwTexture *bumpTexture;
    RwReal coef;
    RwReal invBumpWidth;
};

struct MatFXDualData
{
    RwTexture *texture;
    RwBlendFunction srcBlendMode;
    RwBlendFunction dstBlendMode;
};

typedef void (*_rpMatFXOpenGLEnvMapRenderCB)(RxOpenGLMeshInstanceData *, RwTexture *, const RwUInt32, const void *);

typedef void (*_rpMatFXOpenGLBumpMapRenderCB)(RxOpenGLMeshInstanceData *, RwTexture *, const RwUInt32, const void *,
                                              const void *);

typedef void (*_rpMatFXOpenGLDualRenderCB)(RxOpenGLMeshInstanceData *, RwTexture *, const RwUInt32, const void *);

typedef void (*_rpMatFXOpenGLUVAnimRenderCB)(RxOpenGLMeshInstanceData *, RwTexture *, const RwUInt32, const void *);
