// Not matching yet: 41 of the 43 functions written match; LoadAnimFile(RwStream *, bool, const char (*)[32]) (3384
// bytes, both the ANP3 and the ANPK format) isn't written yet. BlendAnimation(RpClump *, AssocGroupId, AnimationId,
// float) is 532 bytes (the original 544): the original keeps numAnims on the stack and doesn't merge its two
// SetBlendDelta stores, ours sinks them into one; writing the blend-out test as GetBlendDelta() > X || !isPartial
// gets the original's or of both conditions. BlendAnimation(RpClump *, CAnimBlendHierarchy *, int32, float) is the
// same size (352): the original tests the association's hierarchy for NULL before comparing it with pHier and
// keeps -1.0f in a register. Both set numAnims to 1 where we'd expect numAnims++ (the original stores 1).
#include "AnimManager.h"
#include "AnimBlendAssocGroup.h"
#include "AnimBlendAssociation.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendHierarchy.h"
#include "AnimBlendSequence.h"
#include "RpAnimBlend.h"
#include "../Core/KeyGen.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Renderer/Streaming.h"
#include "../RwStuff/handy.h"
#include <stdio.h>
#include <string.h>

CAnimBlendHierarchy CAnimManager::ms_aAnimations[2500];
CAnimBlock CAnimManager::ms_aAnimBlocks[180];
int32 CAnimManager::ms_numAnimations;
int32 CAnimManager::ms_numAnimBlocks;
CAnimBlendAssocGroup *CAnimManager::ms_aAnimAssocGroups;
CLinkList<CAnimBlendHierarchy *> CAnimManager::ms_animCache;
int32 CAnimManager::ms_numAnimAssocDefinitions;

void CAnimManager::Shutdown()
{
    int32 i;
    for (i = 0; i < 180; i++)
        CStreaming::RemoveAnimations(i);

    for (i = 0; i < ms_numAnimations; i++)
    {
        ms_aAnimations[i].Shutdown();
    }

    ms_animCache.Shutdown();

    delete[] ms_aAnimAssocGroups;
}

void CAnimManager::UncompressAnimation(CAnimBlendHierarchy *pAnim)
{
    CLink<CAnimBlendHierarchy *> *pLink;

    if (pAnim->IsRunningCompressed())
    {
        if (pAnim->GetTotalTime() == 0.0f)
            pAnim->CalcTotalTimeCompressed();
        return;
    }

    if (pAnim->IsUncompressed())
    {
        pLink = pAnim->GetLinkPtr();
        if (pLink)
        {
            pLink->Remove();
            ms_animCache.GetFirst()->Insert(pLink);
        }
    }
    else
    {
        pLink = ms_animCache.Insert(pAnim);
        if (pLink == NULL)
        {
            CLink<CAnimBlendHierarchy *> *pOldLink = ms_animCache.GetLast()->GetPrevious();
            pOldLink->item->RemoveUncompressedData();
            ms_animCache.Remove(pOldLink);
            pOldLink->item->SetLinkPtr(NULL);
            pLink = ms_animCache.Insert(pAnim);
        }
        pAnim->SetLinkPtr(pLink);
        pAnim->Uncompress();
    }
}

void CAnimManager::RemoveFromUncompressedCache(CAnimBlendHierarchy *pAnim)
{
    if (pAnim->GetLinkPtr())
    {
        ms_animCache.Remove(pAnim->GetLinkPtr());
        pAnim->SetLinkPtr(NULL);
    }
}

CAnimBlock *CAnimManager::GetAnimationBlock(const char *pName)
{
    for (int32 i = 0; i < ms_numAnimBlocks; i++)
    {
        if (strcasecmp(ms_aAnimBlocks[i].m_name, pName) == 0)
            return &ms_aAnimBlocks[i];
    }
    return NULL;
}

int32 CAnimManager::GetAnimationBlockIndex(const char *pName)
{
    CAnimBlock *pAnimBlock = GetAnimationBlock(pName);
    if (pAnimBlock == NULL)
        return -1;

    return pAnimBlock - ms_aAnimBlocks;
}

AssocGroupId CAnimManager::GetFirstAssocGroup(const char *pName)
{
    int32 i;
    for (i = 0; i < 118; i++)
    {
        if (strcasecmp(ms_aAnimAssocDefinitions[i].pBlockName, pName) == 0)
            return (AssocGroupId)i;
    }
    return (AssocGroupId)118;
}

CAnimBlendHierarchy *CAnimManager::GetAnimation(const char *pName, const CAnimBlock *pAnimBlock)
{
    return GetAnimation(CKeyGen::GetUppercaseKey(pName), pAnimBlock);
}

CAnimBlendHierarchy *CAnimManager::GetAnimation(uint32 hashKey, const CAnimBlock *pAnimBlock)
{
    CAnimBlendHierarchy *pAnim = &ms_aAnimations[pAnimBlock->m_animIndex];
    for (int32 i = 0; i < pAnimBlock->m_numAnims; i++)
    {
        if (pAnim->GetHashKey() == hashKey)
            return pAnim;
        pAnim++;
    }
    return NULL;
}

const char *CAnimManager::GetAnimGroupName(AssocGroupId groupId)
{
    return ms_aAnimAssocDefinitions[groupId].pName;
}

const char *CAnimManager::GetAnimBlockName(AssocGroupId groupId)
{
    return ms_aAnimAssocDefinitions[groupId].pBlockName;
}

CAnimBlendAssociation *CAnimManager::CreateAnimAssociation(AssocGroupId groupId, AnimationId animId)
{
    return ms_aAnimAssocGroups[groupId].CopyAnimation(animId);
}

CAnimBlendStaticAssociation *CAnimManager::GetAnimAssociation(AssocGroupId groupId, AnimationId animId)
{
    return ms_aAnimAssocGroups[groupId].GetAnimation(animId);
}

CAnimBlendStaticAssociation *CAnimManager::GetAnimAssociation(AssocGroupId groupId, const char *pName)
{
    return ms_aAnimAssocGroups[groupId].GetAnimation(pName);
}

CAnimBlendAssociation *CAnimManager::AddAnimation(RpClump *pClump, AssocGroupId groupId, AnimationId animId)
{
    CAnimBlendAssociation *pAssociation = CreateAnimAssociation(groupId, animId);
    CAnimBlendAssociation *pSyncAnim;

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    if (pAssociation->IsFlagSet(ASSOC_MOVEMENT))
    {
        ListLink *pList = pAnimBlendClump->GetList();
        while ((pList = pList->pNext) != NULL)
        {
            pSyncAnim = ANIMBLENDASSOC_FROM_LINK(pList);
            if (pSyncAnim->IsFlagSet(ASSOC_MOVEMENT))
                break;
        }

        if (pList)
        {
            pAssociation->SyncAnimation(pSyncAnim);
            pAssociation->SetFlag(ASSOC_RUNNING);
        }
        else
        {
            pAssociation->Start(0.0f);
        }
    }
    else
    {
        pAssociation->Start(0.0f);
    }

    AddListLink(pAnimBlendClump->GetList(), pAssociation->GetList());
    return pAssociation;
}

CAnimBlendAssociation *CAnimManager::AddAnimation(RpClump *pClump, CAnimBlendHierarchy *pHier, int32 flags)
{
    CAnimBlendAssociation *pAssociation = new CAnimBlendAssociation(pClump, pHier);
    CAnimBlendAssociation *pSyncAnim;

    pAssociation->SetFlags(flags);
    pAssociation->ReferenceAnimBlock();
    UncompressAnimation(pHier);

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    if (pAssociation->IsFlagSet(ASSOC_MOVEMENT))
    {
        ListLink *pList = pAnimBlendClump->GetList();
        while ((pList = pList->pNext) != NULL)
        {
            pSyncAnim = ANIMBLENDASSOC_FROM_LINK(pList);
            if (pSyncAnim->IsFlagSet(ASSOC_MOVEMENT))
                break;
        }

        if (pList)
        {
            pAssociation->SyncAnimation(pSyncAnim);
            pAssociation->SetFlag(ASSOC_RUNNING);
        }
        else
        {
            pAssociation->Start(0.0f);
        }
    }
    else
    {
        pAssociation->Start(0.0f);
    }

    AddListLink(pAnimBlendClump->GetList(), pAssociation->GetList());
    return pAssociation;
}

CAnimBlendAssociation *CAnimManager::AddAnimationAndSync(RpClump *pClump, CAnimBlendAssociation *pSyncAnim,
                                                         AssocGroupId groupId, AnimationId animId)
{
    CAnimBlendAssociation *pAssociation = CreateAnimAssociation(groupId, animId);
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    if (pAssociation->IsFlagSet(ASSOC_MOVEMENT) && pSyncAnim)
    {
        pAssociation->SyncAnimation(pSyncAnim);
        pAssociation->SetFlag(ASSOC_RUNNING);
    }
    else
    {
        pAssociation->Start(0.0f);
    }

    AddListLink(pAnimBlendClump->GetList(), pAssociation->GetList());
    return pAssociation;
}

CAnimBlendAssociation *CAnimManager::BlendAnimation(RpClump *pClump, CAnimBlendHierarchy *pHier, int32 flags,
                                                    float delta)
{
    int32 numAnims = 0;
    CAnimBlendAssociation *pAnim;
    CAnimBlendAssociation *pNewAnim = NULL;
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    bool isPartial = (flags & ASSOC_PARTIAL) != 0;

    ListLink *pList = pAnimBlendClump->GetList();
    while ((pList = pList->pNext) != NULL)
    {
        pAnim = ANIMBLENDASSOC_FROM_LINK(pList);

        if (pAnim->GetAnimHierarchy() == pHier)
        {
            pNewAnim = pAnim;
        }
        else if (pAnim->IsFlagSet(ASSOC_PARTIAL) == isPartial)
        {
            if (pAnim->GetBlendAmount() > 0.0f)
            {
                if (!isPartial || pAnim->GetBlendDelta() > -delta * pAnim->GetBlendAmount() ||
                    (pAnim->GetAnimHierarchy()->GetAnimBlock() &&
                     pAnim->GetAnimHierarchy()->GetAnimBlock() == pHier->GetAnimBlock()))
                {
                    pAnim->SetBlendDelta(CMaths::Min(-delta * pAnim->GetBlendAmount(), -0.05f));
                }
            }
            else
            {
                pAnim->SetBlendDelta(-1.0f);
            }
            pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
            numAnims++;
        }
    }

    if (pNewAnim == NULL)
    {
        pNewAnim = new CAnimBlendAssociation(pClump, pHier);
        pNewAnim->SetFlags(flags);
        pNewAnim->ReferenceAnimBlock();
        UncompressAnimation(pHier);
        AddListLink(pAnimBlendClump->GetList(), pNewAnim->GetList());
        pNewAnim->Start(0.0f);

        if (numAnims == 0 && !isPartial)
        {
            pNewAnim->SetBlendAmount(1.0f);
            return pNewAnim;
        }
        pNewAnim->SetBlendAmount(0.0f);
        pNewAnim->SetBlendDelta(delta);
    }
    else
    {
        pNewAnim->SetBlendDelta((1.0f - pNewAnim->GetBlendAmount()) * delta);
        if (pNewAnim->GetCurrentTime() == pNewAnim->GetTotalTime())
            pNewAnim->Start(0.0f);
    }

    UncompressAnimation(pNewAnim->GetAnimHierarchy());
    return pNewAnim;
}

CAnimBlendAssociation *CAnimManager::BlendAnimation(RpClump *pClump, AssocGroupId groupId, AnimationId animId,
                                                    float delta)
{
    int32 numAnims = 0;
    CAnimBlendAssociation *pAnim;
    CAnimBlendAssociation *pNewAnim = NULL;
    CAnimBlendAssociation *pSyncAnim = NULL;
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    bool isSync = GetAnimAssociation(groupId, animId)->IsFlagSet(ASSOC_MOVEMENT);
    bool isPartial = GetAnimAssociation(groupId, animId)->IsFlagSet(ASSOC_PARTIAL);
    bool isFacial = GetAnimAssociation(groupId, animId)->IsFlagSet(ASSOC_FACIAL);

    ListLink *pList = pAnimBlendClump->GetList();
    while ((pList = pList->pNext) != NULL)
    {
        pAnim = ANIMBLENDASSOC_FROM_LINK(pList);

        if (isSync && pAnim->IsFlagSet(ASSOC_MOVEMENT))
            pSyncAnim = pAnim;

        if (pAnim->GetAnimId() == animId && pAnim->GetAnimGrp() == groupId)
        {
            pNewAnim = pAnim;
        }
        else if (pAnim->IsFlagSet(ASSOC_PARTIAL) == isPartial)
        {
            if (pAnim->IsFlagSet(ASSOC_FACIAL) == isFacial)
            {
                if (pAnim->GetBlendAmount() > 0.0f)
                {
                    if (pAnim->GetBlendDelta() > -delta * pAnim->GetBlendAmount() || !isPartial)
                        pAnim->SetBlendDelta(CMaths::Min(-delta * pAnim->GetBlendAmount(), -0.05f));
                }
                else
                {
                    pAnim->SetBlendDelta(-1.0f);
                }
                pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
                numAnims = 1;
            }
        }
    }

    if (pNewAnim == NULL)
    {
        pNewAnim = AddAnimationAndSync(pClump, pSyncAnim, groupId, animId);

        if (!isPartial && numAnims == 0)
        {
            pNewAnim->SetBlendAmount(1.0f);
            return pNewAnim;
        }
        pNewAnim->SetBlendAmount(0.0f);
        pNewAnim->SetBlendDelta(delta);
    }
    else
    {
        pNewAnim->SetBlendDelta((1.0f - pNewAnim->GetBlendAmount()) * delta);
        if (pNewAnim->GetCurrentTime() == pNewAnim->GetTotalTime())
            pNewAnim->Start(0.0f);
    }

    UncompressAnimation(pNewAnim->GetAnimHierarchy());
    return pNewAnim;
}

void CAnimManager::LoadAnimFiles()
{
    LoadAnimFile("ANIM\\PED.IFP");

    ms_aAnimAssocGroups = new CAnimBlendAssocGroup[ms_numAnimAssocDefinitions];

    CreateAnimAssocGroups();
}

CAnimManager::AnimAssocDefinition *CAnimManager::AddAnimAssocDefinition(const char *pName, const char *pFile,
                                                                        uint32 modelId, uint32 numAnims,
                                                                        CAnimManager::AnimDescriptor *pAnimDescs)
{
    while (ms_aAnimAssocDefinitions[ms_numAnimAssocDefinitions].pName[0] != '\0')
        ms_numAnimAssocDefinitions++;

    AnimAssocDefinition *pDef = &ms_aAnimAssocDefinitions[ms_numAnimAssocDefinitions];

    strcpy(pDef->pName, pName);
    strcpy(pDef->pBlockName, pFile);
    pDef->associatedClumpId = modelId;
    pDef->numReqAnims = numAnims;
    pDef->aAnimDesc = pAnimDescs;

    pDef->aReqAnims = new const char *[numAnims];
    char *pAnimNames = new char[numAnims * 24];
    for (int32 i = 0; i < numAnims; i++)
    {
        pDef->aReqAnims[i] = &pAnimNames[i * 24];
        ((char *)pDef->aReqAnims[i])[0] = '\0';
    }

    ms_numAnimAssocDefinitions++;
    if (ms_numAnimAssocDefinitions < 145)
        ms_aAnimAssocDefinitions[ms_numAnimAssocDefinitions].pName[0] = '\0';

    return pDef;
}

void CAnimManager::AddAnimToAssocDefinition(CAnimManager::AnimAssocDefinition *pDef, const char *pName)
{
    int32 i = 0;
    while (pDef->aReqAnims[i][0] != '\0')
        i++;

    strcpy((char *)pDef->aReqAnims[i], pName);
}

void CAnimManager::CreateAnimAssocGroups()
{
    for (int32 i = 0; i < ms_numAnimAssocDefinitions; i++)
    {
        CAnimBlock *pAnimBlock = GetAnimationBlock(ms_aAnimAssocDefinitions[i].pBlockName);
        if (pAnimBlock == NULL || !pAnimBlock->m_loaded)
            continue;

        if (ms_aAnimAssocGroups[i].IsCreated())
            continue;

        CBaseModelInfo *pModelInfo;
        RpClump *pClump;
        int32 modelId = ms_aAnimAssocDefinitions[i].associatedClumpId;
        if (modelId != -1)
        {
            pModelInfo = CModelInfo::GetModelInfo(modelId);
            RwObject *pObj = pModelInfo->CreateInstance();
            pClump = (RpClump *)pObj;
            RpAnimBlendClumpInit(pClump);
        }
        else
        {
            pClump = NULL;
        }

        ms_aAnimAssocGroups[i].SetGroupId(i);
        ms_aAnimAssocGroups[i].SetIdOffset(ms_aAnimAssocDefinitions[i].aAnimDesc[0].id);
        ms_aAnimAssocGroups[i].CreateAssociations(ms_aAnimAssocDefinitions[i].pBlockName, pClump,
                                                  ms_aAnimAssocDefinitions[i].aReqAnims,
                                                  ms_aAnimAssocDefinitions[i].numReqAnims);

        for (uint32 j = 0; j < ms_aAnimAssocGroups[i].GetNumAnimations(); j++)
        {
            CAnimManager::AnimDescriptor &animDesc = ms_aAnimAssocDefinitions[i].aAnimDesc[j];
            CAnimBlendStaticAssociation *pAssoc = ms_aAnimAssocGroups[i].GetAnimation(animDesc.id);
            pAssoc->SetFlag(animDesc.defaultFlags);
        }

        if (pClump)
        {
            if (IsClumpSkinned(pClump))
                RpClumpForAllAtomics(pClump, AtomicRemoveAnimFromSkinCB, NULL);
            RpClumpDestroy(pClump);
        }
    }
}

int32 CAnimManager::RegisterAnimBlock(const char *pName)
{
    CAnimBlock *pAnimBlock = GetAnimationBlock(pName);
    if (pAnimBlock == NULL)
    {
        pAnimBlock = &ms_aAnimBlocks[ms_numAnimBlocks++];
        pAnimBlock->SetName(pName);
        pAnimBlock->m_numAnims = 0;
        pAnimBlock->m_firstAssocGroup = GetFirstAssocGroup(pAnimBlock->m_name);
    }
    return pAnimBlock - ms_aAnimBlocks;
}

template <typename T>
void SwapEndianness(T *pData);

template <>
void SwapEndianness(CompressedQuat *pData)
{
}

template <>
void SwapEndianness(CompressedVector *pData)
{
}

template <>
void SwapEndianness(QuaternionData *pData)
{
}

template <>
void SwapEndianness(CCompressedAnimBlendKeyFrame *pData)
{
}

template <>
void SwapEndianness(CCompressedAnimBlendKeyFrameNoTrans *pData)
{
}

template <>
void SwapEndianness(CAnimBlendKeyFrame *pData)
{
}

template <>
void SwapEndianness(CAnimBlendKeyFrameNoTrans *pData)
{
}

template <>
void SwapEndianness(CAnimManager::CIFFAnimData *pData)
{
}

template <>
void SwapEndianness(CAnimManager::CIFFRTKey *pData)
{
}

template <>
void SwapEndianness(CAnimManager::CIFFRKey *pData)
{
}

template <>
void SwapEndianness(CAnimManager::CIFFRTSKey *pData)
{
}

void CAnimManager::LoadAnimFile(const char *pShortName)
{
    char pFilename[256];
    RwStream *pStream;

    memcpy(pFilename, pShortName, strlen(pShortName) + 1);

    pStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, pFilename);

    LoadAnimFile(pStream, true, NULL);

    RwStreamClose(pStream, NULL);
}

void CAnimManager::RemoveLastAnimFile()
{
    ms_numAnimBlocks--;
    ms_numAnimations = ms_aAnimBlocks[ms_numAnimBlocks].m_animIndex;
    for (int32 i = 0; i < ms_aAnimBlocks[ms_numAnimBlocks].m_numAnims; i++)
    {
        CAnimBlendHierarchy *pAnim = &ms_aAnimations[ms_aAnimBlocks[ms_numAnimBlocks].m_animIndex + i];
        pAnim->Shutdown();
    }
    ms_aAnimBlocks[ms_numAnimBlocks].m_loaded = false;
}

void CAnimManager::RemoveAnimBlock(int32 index)
{
    CAnimBlock *pAnimBlock = &ms_aAnimBlocks[index];
    int32 i;

    for (i = 0; i < ms_numAnimAssocDefinitions; i++)
    {
        if (ms_aAnimAssocGroups[i].GetAnimBlock() == pAnimBlock)
            ms_aAnimAssocGroups[i].DestroyAssociations();
    }

    for (i = 0; i < pAnimBlock->m_numAnims; i++)
    {
        CAnimBlendHierarchy *pAnim = &ms_aAnimations[pAnimBlock->m_animIndex + i];
        pAnim->Shutdown();
    }

    pAnimBlock->m_loaded = false;
    pAnimBlock->m_numRefs = 0;
}

void CAnimManager::AddAnimBlockRef(int32 index)
{
    CAnimBlock *pAnimBlock = &ms_aAnimBlocks[index];
    pAnimBlock->m_numRefs++;
}

void CAnimManager::RemoveAnimBlockRef(int32 index)
{
    CAnimBlock *pAnimBlock = &ms_aAnimBlocks[index];
    pAnimBlock->m_numRefs--;
}

void CAnimManager::RemoveAnimBlockRefWithoutDelete(int32 index)
{
    CAnimBlock *pAnimBlock = &ms_aAnimBlocks[index];
    pAnimBlock->m_numRefs--;
}

int32 CAnimManager::GetNumRefsToAnimBlock(int32 index)
{
    CAnimBlock *pAnimBlock = &ms_aAnimBlocks[index];
    return pAnimBlock->m_numRefs;
}
