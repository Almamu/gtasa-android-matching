#include "../../os/mbr/ostypes.h"
#include "rpuvanim.h"
#include "../../src/plcore/babinary.h"
#include "../../src/plcore/bamatrix.h"
#include "../../src/plcore/bastream.h"
#include "../../tool/anim/rtanim.h"

RpUVAnimKeyFrame *RpUVAnimKeyFrameInit(const RtAnimAnimation *animation, RpUVAnimKeyFrame *keyFrame,
                                       RpUVAnimKeyFrame *prevFrame, RwReal time, const RwMatrix *matrix)
{
    keyFrame->prevFrame = prevFrame;
    keyFrame->time = time;

    if (animation->interpInfo->typeID == _rpUVAnimLinearInterpolatorInfo.typeID &&
        RpUVAnimLinearKeyFrameDataInitFromMatrix(&keyFrame->data.linear, matrix))
    {
    }
    else if (animation->interpInfo->typeID == _rpUVAnimParamInterpolatorInfo.typeID)
        RpUVAnimParamKeyFrameDataInitFromMatrix(&keyFrame->data.param, matrix);

    return NULL;
}

RtAnimAnimation *RpUVAnimKeyFrameStreamRead(RwStream *stream, RtAnimAnimation *pAnimation)
{
    RwUInt32 version;
    RwInt32 i;
    RwInt32 temp;
    RpUVAnimKeyFrame *pFrames;
    _rpUVAnimCustomData *customData;

    if (!RwStreamReadInt32(stream, (RwInt32 *)&version, sizeof(RwInt32)))
        return NULL;

    customData = _rpUVAnimCustomDataStreamRead(stream);
    if (!customData)
        return NULL;

    pAnimation->customData = customData;

    pFrames = (RpUVAnimKeyFrame *)pAnimation->pFrames;
    for (i = 0; i < pAnimation->numFrames; i++)
    {
        if (!RwStreamReadReal(stream, &pFrames[i].time, sizeof(RwReal) * 7))
            return NULL;

        if (!RwStreamReadInt32(stream, &temp, sizeof(RwInt32)))
            return NULL;

        pFrames[i].prevFrame = &pFrames[temp];
    }

    return pAnimation;
}

RwBool RpUVAnimKeyFrameStreamWrite(const RtAnimAnimation *pAnimation,
                                   RwStream *stream)
{
    RwUInt32 version = 0;
    RwInt32 i;
    RwInt32 temp;
    RpUVAnimKeyFrame *pFrames;

    if (!RwStreamWriteInt32(stream, (RwInt32 *)&version, sizeof(RwInt32)))
        return FALSE;

    if (!_rpUVAnimCustomDataStreamWrite((const _rpUVAnimCustomData *)pAnimation->customData, stream))
        return FALSE;

    pFrames = (RpUVAnimKeyFrame *)pAnimation->pFrames;
    for (i = 0; i < pAnimation->numFrames; i++)
    {
        if (!RwStreamWriteReal(stream, &pFrames[i].time, sizeof(RwReal) * 7))
            return FALSE;

        temp = pFrames[i].prevFrame - pFrames;
        if (!RwStreamWriteInt32(stream, &temp, sizeof(RwInt32)))
            return FALSE;
    }

    return TRUE;
}

RwInt32 RpUVAnimKeyFrameStreamGetSize(const RtAnimAnimation *animation)
{
    return _rpUVAnimCustomDataStreamGetSize((const _rpUVAnimCustomData *)animation->customData) + sizeof(RwInt32) +
           animation->numFrames * (sizeof(RwReal) * 7 + sizeof(RwInt32));
}
