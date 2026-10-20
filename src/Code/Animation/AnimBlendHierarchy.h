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
    void Shutdown();
    uint32 GetHashKey() { return m_hashKey; }
    CAnimBlendSequence *FindSequence(char *pName);
    void SetName(const char *pName);
    void CalcTotalTime();
    void CalcTotalTimeCompressed();
    void RemoveQuaternionFlips();
    uint8 *AllocSequenceBlock(bool bCompressed);
    uint8 *GetSequenceBlock();
    void RemoveAnimSequences();
    void Uncompress();
    void CompressKeyframes();
    void RemoveUncompressedData();
    bool MoveMemory();
    void Print();
    int32 GetAnimBlock() const { return m_animBlock; }
    int32 GetNumSequences() { return m_NumSequences; }
    CAnimBlendSequence *GetAnimSequences() { return m_pSequences; }
    CAnimBlendSequence *GetAnimSequence(int32 i) { return &m_pSequences[i]; }
    float GetTotalTime() const { return m_fTotalTime; }
    bool IsRunningCompressed() { return m_bRunCompressed; }
};
