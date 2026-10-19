// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../os/mbr/ostypes.h"
#include "../../src/plcore/bamatrix.h"
#include "../../tool/anim/rtanim.h"

typedef struct RpUVAnimMaterialGlobalVars RpUVAnimMaterialGlobalVars;

struct RpUVAnimMaterialGlobalVars
{
    RwInt32 engineOffset;
};

typedef struct _rpUVAnimCustomData _rpUVAnimCustomData;

struct _rpUVAnimCustomData
{
    RwChar name[32];
    RwUInt32 nodeToUVChannelMap[8];
    RwUInt32 refCount;
};

typedef RtAnimAnimation RpUVAnim;

typedef RtAnimInterpolator RpUVAnimInterpolator;

enum RpUVAnimKeyFrameType
{
    rpUVANIMLINEARKEYFRAMES,
    rpUVANIMPARAMKEYFRAMES,
    rpUVANIMFORCEENUMSIZEINT = 2147483647,
};

typedef RpUVAnimKeyFrameType RpUVAnimKeyFrameType;

typedef struct RpUVAnimLinearKeyFrameData RpUVAnimLinearKeyFrameData;

struct RpUVAnimLinearKeyFrameData
{
    RwReal uv[6];
};

typedef struct RpUVAnimParamKeyFrameData RpUVAnimParamKeyFrameData;

struct RpUVAnimParamKeyFrameData
{
    RwReal theta;
    RwReal s0;
    RwReal s1;
    RwReal skew;
    RwReal x;
    RwReal y;
};

typedef union RpUVAnimKeyFrameData RpUVAnimKeyFrameData;

union RpUVAnimKeyFrameData
{
    RpUVAnimLinearKeyFrameData linear;
    RpUVAnimParamKeyFrameData param;
};

typedef struct RpUVAnimKeyFrame RpUVAnimKeyFrame;

struct RpUVAnimKeyFrame
{
    RpUVAnimKeyFrame *prevFrame;
    RwReal time;
    RpUVAnimKeyFrameData data;
};

typedef struct RpUVAnimInterpFrame RpUVAnimInterpFrame;

struct RpUVAnimInterpFrame
{
    RpUVAnimKeyFrame *keyFrame1;
    RpUVAnimKeyFrame *keyFrame2;
    RpUVAnimKeyFrameData data;
};

typedef struct RpUVAnimMaterialExtension RpUVAnimMaterialExtension;

struct RpUVAnimMaterialExtension
{
    RwMatrix *uv[2];
    RtAnimInterpolator *interp[8];
};

// defined in linear.cpp and param.cpp
RpUVAnimLinearKeyFrameData *RpUVAnimLinearKeyFrameDataInitFromMatrix(RpUVAnimLinearKeyFrameData *data, const RwMatrix *matrix);
RpUVAnimParamKeyFrameData *RpUVAnimParamKeyFrameDataInitFromMatrix(RpUVAnimParamKeyFrameData *data, const RwMatrix *matrix);

// defined in rpuvanim.cpp
extern RtAnimInterpolatorInfo _rpUVAnimLinearInterpolatorInfo;
extern RtAnimInterpolatorInfo _rpUVAnimParamInterpolatorInfo;
_rpUVAnimCustomData *_rpUVAnimCustomDataStreamRead(RwStream *stream);
const _rpUVAnimCustomData *_rpUVAnimCustomDataStreamWrite(const _rpUVAnimCustomData *customData, RwStream *stream);
RwUInt32 _rpUVAnimCustomDataStreamGetSize(const _rpUVAnimCustomData *customData);
