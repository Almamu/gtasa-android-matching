#include "AnimBlendAssociation.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendHierarchy.h"
#include "AnimBlendNode.h"
#include "AnimBlendSequence.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "../RwStuff/MemoryMgr.h"

bool gbInAnimCallback;

CAnimBlendStaticAssociation::CAnimBlendStaticAssociation()
    : m_bitsFlag(0),
      m_animId(-1),
      m_animGrp(-1),
      m_pAnimBlendSequences(NULL),
      m_pAnimBlendHierarchy(NULL)
{
}

CAnimBlendStaticAssociation::CAnimBlendStaticAssociation(RpClump *pClump, CAnimBlendHierarchy *pAnimBlendHierarchy)
    : m_bitsFlag(0),
      m_animId(-1),
      m_animGrp(-1),
      m_pAnimBlendSequences(NULL)
{
    Init(pClump, pAnimBlendHierarchy);
}

CAnimBlendStaticAssociation::~CAnimBlendStaticAssociation()
{
    FreeSequenceArray();
}

void CAnimBlendStaticAssociation::Init(RpClump *pClump, CAnimBlendHierarchy *pAnimBlendHierarchy)
{
    if (pClump == NULL)
    {
        m_pAnimBlendHierarchy = pAnimBlendHierarchy;
        return;
    }

    CAnimBlendClumpData *pClumpData = *RPANIMBLENDCLUMPDATA(pClump);

    m_iNumAnimBlendNodes = pClumpData->GetNumberOfBones();

    AllocateSequenceArray(m_iNumAnimBlendNodes);

    m_pAnimBlendHierarchy = pAnimBlendHierarchy;

    for (int32 i = 0; i < pAnimBlendHierarchy->GetNumSequences(); i++)
    {
        CAnimBlendSequence *pSequence = pAnimBlendHierarchy->GetAnimSequence(i);
        AnimBlendFrameData *pFrameData;

        if (pSequence->IsFlagSet(SEQ_HAS_BONETAG))
            pFrameData = RpAnimBlendClumpFindBone(pClump, pSequence->GetBoneTag());
        else
            pFrameData = RpAnimBlendClumpFindFrameFromHashKey(pClump, pSequence->GetNameHashKey());

        if (pFrameData)
        {
            int32 index = pFrameData - pClumpData->GetFrameDataArray();
            if (pSequence->GetNumKeyFrames() > 0)
                m_pAnimBlendSequences[index] = pSequence;
        }
    }
}

void CAnimBlendStaticAssociation::AllocateSequenceArray(int32 num)
{
    m_pAnimBlendSequences = (CAnimBlendSequence **)CMemoryMgr::Malloc(num * sizeof(CAnimBlendSequence *));
    for (int32 i = 0; i < num; i++)
        m_pAnimBlendSequences[i] = NULL;
}

void CAnimBlendStaticAssociation::FreeSequenceArray()
{
    if (m_pAnimBlendSequences)
        CMemoryMgr::Free(m_pAnimBlendSequences);
}

CAnimBlendAssociation::CAnimBlendAssociation()
    : m_bitsFlag(0),
      m_fTimeStep(0.0f),
      m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f),
      m_fCurrentTime(0.0f),
      m_fSpeed(1.0f),
      m_animId(-1),
      m_animGrp(-1),
      m_cbType(ABCB_NONE),
      m_pAnimBlendNodes(NULL),
      m_pAnimBlendHierarchy(NULL)
{
    ClearListLink(&m_list);
}

CAnimBlendAssociation::CAnimBlendAssociation(RpClump *pClump, CAnimBlendHierarchy *pAnimBlendHierarchy)
    : m_bitsFlag(0),
      m_fTimeStep(0.0f),
      m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f),
      m_fCurrentTime(0.0f),
      m_fSpeed(1.0f),
      m_animId(-1),
      m_animGrp(-1),
      m_cbType(ABCB_NONE),
      m_pAnimBlendNodes(NULL)
{
    ClearListLink(&m_list);

    Init(pClump, pAnimBlendHierarchy);
}

CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendAssociation &assoc)
    : m_fTimeStep(0.0f),
      m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f),
      m_fCurrentTime(0.0f),
      m_fSpeed(1.0f),
      m_cbType(ABCB_NONE),
      m_pAnimBlendNodes(NULL)
{
    ClearListLink(&m_list);

    Init(assoc);

    ReferenceAnimBlock();
}

CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendStaticAssociation &assoc)
    : m_fTimeStep(0.0f),
      m_fBlendAmount(1.0f),
      m_fBlendDelta(0.0f),
      m_fCurrentTime(0.0f),
      m_fSpeed(1.0f),
      m_cbType(ABCB_NONE),
      m_pAnimBlendNodes(NULL)
{
    ClearListLink(&m_list);

    Init(assoc);

    ReferenceAnimBlock();
}

CAnimBlendAssociation::~CAnimBlendAssociation()
{
    FreeAnimBlendNodeArray();

    RemoveListLink(&m_list);

    if (IsFlagSet(ASSOC_REFERENCED_ANIM_BLOCK))
        CAnimManager::RemoveAnimBlockRef(m_pAnimBlendHierarchy->GetAnimBlock());
}

void CAnimBlendAssociation::Init(RpClump *pClump, CAnimBlendHierarchy *pAnimBlendHierarchy)
{
    CAnimBlendClumpData *pClumpData = *RPANIMBLENDCLUMPDATA(pClump);

    m_iNumAnimBlendNodes = pClumpData->GetNumberOfBones();

    AllocateAnimBlendNodeArray(m_iNumAnimBlendNodes);

    for (int32 i = 0; i < m_iNumAnimBlendNodes; i++)
        m_pAnimBlendNodes[i].SetAssociation(this);

    m_pAnimBlendHierarchy = pAnimBlendHierarchy;

    for (int32 i = 0; i < pAnimBlendHierarchy->GetNumSequences(); i++)
    {
        CAnimBlendSequence *pSequence = pAnimBlendHierarchy->GetAnimSequence(i);
        AnimBlendFrameData *pFrameData;

        if (pSequence->IsFlagSet(SEQ_HAS_BONETAG))
            pFrameData = RpAnimBlendClumpFindBone(pClump, pSequence->GetBoneTag());
        else
            pFrameData = RpAnimBlendClumpFindFrameFromHashKey(pClump, pSequence->GetNameHashKey());

        if (pFrameData)
        {
            int32 index = pFrameData - pClumpData->GetFrameDataArray();
            if (pSequence->GetNumKeyFrames() > 0)
                m_pAnimBlendNodes[index].SetSequence(pSequence);
        }
    }
}

void CAnimBlendAssociation::Init(CAnimBlendAssociation &assoc)
{
    m_pAnimBlendHierarchy = assoc.m_pAnimBlendHierarchy;
    m_iNumAnimBlendNodes = assoc.m_iNumAnimBlendNodes;
    m_bitsFlag = assoc.m_bitsFlag;
    m_animId = assoc.m_animId;
    m_animGrp = assoc.m_animGrp;

    AllocateAnimBlendNodeArray(m_iNumAnimBlendNodes);

    for (int32 i = 0; i < m_iNumAnimBlendNodes; i++)
    {
        m_pAnimBlendNodes[i] = assoc.m_pAnimBlendNodes[i];
        m_pAnimBlendNodes[i].SetAssociation(this);
    }
}

void CAnimBlendAssociation::Init(CAnimBlendStaticAssociation &assoc)
{
    m_pAnimBlendHierarchy = assoc.m_pAnimBlendHierarchy;
    m_iNumAnimBlendNodes = assoc.m_iNumAnimBlendNodes;
    m_bitsFlag = assoc.m_bitsFlag;
    m_animId = assoc.m_animId;
    m_animGrp = assoc.m_animGrp;

    AllocateAnimBlendNodeArray(m_iNumAnimBlendNodes);

    for (int32 i = 0; i < m_iNumAnimBlendNodes; i++)
    {
        m_pAnimBlendNodes[i].SetSequence(assoc.m_pAnimBlendSequences[i]);
        m_pAnimBlendNodes[i].SetAssociation(this);
    }
}

void CAnimBlendAssociation::AllocateAnimBlendNodeArray(int32 num)
{
    m_pAnimBlendNodes = (CAnimBlendNode *)CMemoryMgr::MallocAlign((num * sizeof(CAnimBlendNode) + 63) & ~63, 64);

    for (int32 i = 0; i < num; i++)
        m_pAnimBlendNodes[i].Init();
}

void CAnimBlendAssociation::FreeAnimBlendNodeArray()
{
    if (m_pAnimBlendNodes)
        CMemoryMgr::FreeAlign(m_pAnimBlendNodes);
}

void CAnimBlendAssociation::ReferenceAnimBlock()
{
    if (IsFlagSet(ASSOC_REFERENCED_ANIM_BLOCK))
        return;

    CAnimManager::AddAnimBlockRef(m_pAnimBlendHierarchy->GetAnimBlock());
    SetFlag(ASSOC_REFERENCED_ANIM_BLOCK);
}

void CAnimBlendAssociation::SetCurrentTime(float fCurrentTime)
{
    m_fCurrentTime = fCurrentTime;

    while (m_fCurrentTime >= m_pAnimBlendHierarchy->GetTotalTime())
    {
        if (!IsFlagSet(ASSOC_REPEAT))
        {
            m_fCurrentTime = m_pAnimBlendHierarchy->GetTotalTime();
            break;
        }

        m_fCurrentTime -= m_pAnimBlendHierarchy->GetTotalTime();
    }

    CAnimManager::UncompressAnimation(m_pAnimBlendHierarchy);

    if (m_pAnimBlendHierarchy->IsRunningCompressed())
    {
        for (int32 i = 0; i < m_iNumAnimBlendNodes; i++)
        {
            if (m_pAnimBlendNodes[i].GetSequence())
                m_pAnimBlendNodes[i].SetupKeyFrameCompressed();
        }
    }
    else
    {
        for (int32 i = 0; i < m_iNumAnimBlendNodes; i++)
        {
            if (m_pAnimBlendNodes[i].GetSequence())
                m_pAnimBlendNodes[i].FindKeyFrame(m_fCurrentTime);
        }
    }
}

void CAnimBlendAssociation::SyncAnimation(CAnimBlendAssociation *pAssociation)
{
    float fProgress = pAssociation->GetCurrentTime() / pAssociation->GetTotalTime();
    SetCurrentTime(fProgress * GetTotalTime());
}

CAnimBlendNode *CAnimBlendAssociation::GetNode(int32 iNodeNum)
{
    return &m_pAnimBlendNodes[iNodeNum];
}

void CAnimBlendAssociation::Start(float fStartTime)
{
    SetFlag(ASSOC_RUNNING);
    SetCurrentTime(fStartTime);
}

void CAnimBlendAssociation::SetBlendTo(float fBlendToAmount, float fBlendDelta)
{
    SetBlendDelta((fBlendToAmount - m_fBlendAmount) * fBlendDelta);
}

void CAnimBlendAssociation::SetBlend(float fBlendAmount, float fBlendDelta)
{
    SetBlendAmount(fBlendAmount);
    SetBlendDelta(fBlendDelta);
}

void CAnimBlendAssociation::SetDeleteCallback(CAnimBlendAssocationCallback cb, void *pData)
{
    m_cbType = ABCB_DELETE;
    m_cb = cb;
    m_pCBData = pData;
}

void CAnimBlendAssociation::SetFinishCallback(CAnimBlendAssocationCallback cb, void *pData)
{
    m_cbType = ABCB_FINISH;
    m_cb = cb;
    m_pCBData = pData;
}
