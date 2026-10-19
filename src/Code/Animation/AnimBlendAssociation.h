// Partial: declarations are added as decompiled units need them.
#pragma once

#include "List.h"
#include "../Core/dma.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlendNode;
class CAnimBlendSequence;

enum AnimBlendCallbackType
{
    ABCB_NONE,
    ABCB_FINISH,
    ABCB_DELETE,
};

typedef void (*CAnimBlendAssocationCallback)(CAnimBlendAssociation *, void *);

class CAnimBlendStaticAssociation
{
    int16 m_iNumAnimBlendNodes;
    int16 m_animId;
    int16 m_animGrp;
    uint16 m_bitsFlag;
    CAnimBlendSequence **m_pAnimBlendSequences;
    CAnimBlendHierarchy *m_pAnimBlendHierarchy;

public:
    CAnimBlendStaticAssociation();
    virtual ~CAnimBlendStaticAssociation();
    CAnimBlendHierarchy *GetAnimHierarchy() { return m_pAnimBlendHierarchy; }
};

class CAnimBlendAssociation
{
    ListLink m_list;
    int16 m_iNumAnimBlendNodes;
    int16 m_animGrp;
    CAnimBlendNode *m_pAnimBlendNodes;
    CAnimBlendHierarchy *m_pAnimBlendHierarchy;
    float m_fBlendAmount;
    float m_fBlendDelta;
    float m_fCurrentTime;
    float m_fSpeed;
    float m_fTimeStep;
    int16 m_animId;
    uint16 m_bitsFlag;
    AnimBlendCallbackType m_cbType;
    CAnimBlendAssocationCallback m_cb;
    void *m_pCBData;

public:
    virtual ~CAnimBlendAssociation();
    // The inline bodies aren't in the DWARF; from their uses (phones.cpp)
    void SetFlag(uint32 flag) { m_bitsFlag |= flag; }
    void ClearFlag(uint32 flag) { m_bitsFlag &= ~flag; }
    float GetBlendAmount() const { return m_fBlendAmount; }
    void SetBlendDelta(float fBlendDelta) { m_fBlendDelta = fBlendDelta; }
    void SetFinishCallback(CAnimBlendAssocationCallback cb, void *pData);
};
