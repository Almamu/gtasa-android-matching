// Partial: declarations are added as decompiled units need them.
#pragma once

#include "List.h"
#include "../Core/dma.h"
#include "../../RWMBR/SDK/src/baframe.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"

struct RpHAnimBlendInterpFrame;
struct AnimBlendFrameData;

typedef void (*AnimBlendFrameCallback)(AnimBlendFrameData *, void *);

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
    void SetNumberOfBones(int32 num);
    int32 GetNumberOfBones() { return m_numBones; }
    void SetNumberOfFrames(int32 num) { m_numFrames = num; }
    int32 GetNumberOfFrames() { return m_numFrames; }
    // The inline body isn't in the DWARF; from its users (IKChain_c::Init)
    AnimBlendFrameData *GetFrameDataArray() { return m_pFrameDataArray; }
    void ForAllFrames(AnimBlendFrameCallback cb, void *pData);
    void SetVelocityPtr(float *pVelocity) { m_pExtractedVelocity = pVelocity; }
    float *GetVelocityPtr() { return m_pExtractedVelocity; }
    // inline (AnimBlendClumpData.h line 104 in the DWARF): its one user (CCutsceneObject::SetModelIndex) sets the
    // first frame's 0x10 flag; the clearing branch is unconfirmed
    void SetExtract3dVelocity(bool extract)
    {
        if (extract)
            m_pFrameDataArray[0].Flags |= 0x10;
        else
            m_pFrameDataArray[0].Flags &= ~0x10;
    }
    ListLink *GetList() { return &m_list; }
    void LoadFramesIntoSPR();
    void ForAllFramesInSPR(AnimBlendFrameCallback cb, void *pData, uint32 addr);
};
