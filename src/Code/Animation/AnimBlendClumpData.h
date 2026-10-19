// Partial: declarations are added as decompiled units need them.
#pragma once

#include "List.h"
#include "../Core/dma.h"
#include "../../RWMBR/SDK/src/baframe.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"

struct RpHAnimBlendInterpFrame;

struct AnimBlendFrameData
{
    RwInt8 Flags;
    union
    {
        RwV3d posn;
        RwV3d bonePosition;
    };
    union
    {
        RwFrame *pFrame;
        RpHAnimBlendInterpFrame *pStdKeyFrame;
    };
    int32 boneTag;
};

class CAnimBlendClumpData
{
    ListLink m_list;
    union
    {
        int32 m_numFrames;
        int32 m_numBones;
    };
    float *m_pExtractedVelocity;
    AnimBlendFrameData *m_pFrameDataArray;
public:
    CAnimBlendClumpData();
    ~CAnimBlendClumpData();
    // The inline body isn't in the DWARF; from its users (IKChain_c::Init)
    AnimBlendFrameData *GetFrameDataArray() { return m_pFrameDataArray; }
};
