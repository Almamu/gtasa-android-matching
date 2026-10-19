// Partial: declarations are added as decompiled units need them.
#pragma once

#include "AnimBlendKeyFrame.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"

#define SEQ_KEYFRAMES_HAVE_TRANSLATION 2

class CAnimBlendSequence
{
protected:
    union
    {
        uint32 m_nameHashKey;
        int16 m_boneTag;
    };
    uint16 m_bitsFlag;
    int16 m_iNumKeyFrames;
    uint8 *m_pKeyFrames;

public:
    CAnimBlendSequence();
    ~CAnimBlendSequence();
    bool IsFlagSet(uint32 flag) { return (m_bitsFlag & flag) != 0; }
    int32 GetNumKeyFrames() const { return m_iNumKeyFrames; }
    CAnimBlendKeyFrame &GetKeyFrame(int32 i);
};

inline CAnimBlendKeyFrame &CAnimBlendSequence::GetKeyFrame(int32 i)
{
    if (IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
        return *(CAnimBlendKeyFrame *)(m_pKeyFrames + i * sizeof(CAnimBlendKeyFrame));
    else
        return *(CAnimBlendKeyFrame *)(m_pKeyFrames + i * sizeof(CAnimBlendKeyFrameNoTrans));
}
