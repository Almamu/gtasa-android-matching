// Partial: declarations are added as decompiled units need them.
#pragma once

#include "AnimBlendSequence.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Templates/LinkList.h"

class CAnimBlendHierarchy
{
protected:
    uint32 m_hashKey;
    CAnimBlendSequence *m_pSequences;
    int16 m_NumSequences;
    bool m_bIsCompressed;
    bool m_bRunCompressed;
    int32 m_animBlock;
    float m_fTotalTime;
    CLink<CAnimBlendHierarchy *> *m_pLink;

public:
    CAnimBlendHierarchy();
    ~CAnimBlendHierarchy();
    CAnimBlendSequence *GetAnimSequences() { return m_pSequences; }
    CAnimBlendSequence *GetAnimSequence(int32 i) { return &m_pSequences[i]; }
};
