// Not matching yet: 35 of the 37 functions match. RpAnimBlendClumpGetMainAssociation (140 bytes, the original 168)
// and RpAnimBlendClumpGetMainPartialAssociation (76, the original 88) are shorter: clang turns the 'new highest'
// update into selects where the original branches and duplicates the loop latch into the update block; nested
// ifs, continue, a for or while loop, a pAnim local (the DWARF has none) and reloading the blend amount all give
// the same. RpAnimBlendClumpInit only differs in its literal pool (the static callbacks' addresses).

#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendHierarchy.h"
#include "../Core/General.h"
#include "../Core/KeyGen.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../RwStuff/handy.h"
#include "../../RWMBR/SDK/tool/anim/rtanim.h"
#include <string.h>

// defined in AnimManagerData.cpp (its header isn't in the DWARF)
const char *ConvertBoneTag2BoneName(int32 boneTag);
int32 ConvertPedNode2BoneTag(int32 nPedNode);
// defined in RwStuff/NodeNamePlugin.cpp and handy.cpp
const char *GetFrameNodeName(RwFrame *pFrame);
void SkinGetBonePositionsToTable(RpClump *pClump, RwV3d *pBoneTable);

#define PED_NODE_MAX (19)

static AnimBlendFrameData *pFrameDataFound;

static void FrameFindByNameCBskin(AnimBlendFrameData *pFrameData, void *pData)
{
    const char *pBoneName = ConvertBoneTag2BoneName(pFrameData->boneTag);

    if (pBoneName)
    {
        if (!CGeneral::faststricmp((const char *)pData, pBoneName))
            pFrameDataFound = pFrameData;
    }
}

static void FrameFindByNameCBnonskin(AnimBlendFrameData *pFrameData, void *pData)
{
    if (!CGeneral::faststricmp((const char *)pData, GetFrameNodeName(pFrameData->pFrame)))
        pFrameDataFound = pFrameData;
}

AnimBlendFrameData *RpAnimBlendClumpFindFrame(RpClump *pClump, const char *pName)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    pFrameDataFound = NULL;

    if (IsClumpSkinned(pClump))
        pAnimBlendClump->ForAllFrames(FrameFindByNameCBskin, (void *)pName);
    else
        pAnimBlendClump->ForAllFrames(FrameFindByNameCBnonskin, (void *)pName);

    return pFrameDataFound;
}

static void FrameFindByHashKeyCBskin(AnimBlendFrameData *pFrameData, void *pData)
{
    const char *pBoneName = ConvertBoneTag2BoneName(pFrameData->boneTag);

    if (pBoneName)
    {
        if (CKeyGen::GetUppercaseKey(pBoneName) == (uint32)pData)
            pFrameDataFound = pFrameData;
    }
}

static void FrameFindByHashKeyCBnonskin(AnimBlendFrameData *pFrameData, void *pData)
{
    if (CKeyGen::GetUppercaseKey(GetFrameNodeName(pFrameData->pFrame)) == (uint32)pData)
        pFrameDataFound = pFrameData;
}

AnimBlendFrameData *RpAnimBlendClumpFindFrameFromHashKey(RpClump *pClump, uint32 key)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    pFrameDataFound = NULL;

    if (IsClumpSkinned(pClump))
        pAnimBlendClump->ForAllFrames(FrameFindByHashKeyCBskin, (void *)key);
    else
        pAnimBlendClump->ForAllFrames(FrameFindByHashKeyCBnonskin, (void *)key);

    return pFrameDataFound;
}

static void FrameFindByBoneCB(AnimBlendFrameData *pFrameData, void *pData)
{
    if (pFrameData->boneTag == (int32)pData)
        pFrameDataFound = pFrameData;
}

AnimBlendFrameData *RpAnimBlendClumpFindBone(RpClump *pClump, uint32 boneTag)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    pFrameDataFound = NULL;

    pAnimBlendClump->ForAllFrames(FrameFindByBoneCB, (void *)boneTag);

    return pFrameDataFound;
}

static void FillFrameArrayCBnonskin(AnimBlendFrameData *pFrameData, void *pData)
{
    int32 id = CVisibilityPlugins::GetFrameHierarchyId(pFrameData->pFrame);
    ((AnimBlendFrameData **)pData)[id] = pFrameData;
}

static void FillFrameArrayIndiciesSkinned(RpClump *pClump, AnimBlendFrameData **ppFrameArray)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    RpHAnimHierarchy *pHierarchy = GETANIMHIERARCHYFROMSKINCLUMP(pClump);

    for (int32 i = 1; i < PED_NODE_MAX; i++)
    {
        int32 bone = ConvertPedNode2BoneTag(i);
        int32 boneIndex = RpHAnimIDGetIndex(pHierarchy, bone);

        ppFrameArray[i] = &pAnimBlendClump->GetFrameDataArray()[boneIndex];
    }
}

void RpAnimBlendClumpFillFrameArray(RpClump *pClump, AnimBlendFrameData **ppFrameArray)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    if (IsClumpSkinned(pClump))
        FillFrameArrayIndiciesSkinned(pClump, ppFrameArray);
    else
        pAnimBlendClump->ForAllFrames(FillFrameArrayCBnonskin, ppFrameArray);
}

static void FrameInitCBskin(AnimBlendFrameData *pFrameData, void *pData)
{
    pFrameData->Flags = 0;
}

static void RpAnimBlendClumpInitSkinned(RpClump *pClump)
{
    RwV3d BonePositions[64];
    CAnimBlendClumpData *pAnimBlendClump;
    RpAtomic *pAtomic;
    RpSkin *pSkin;
    int32 numBones;
    RpHAnimHierarchy *pHierarchy;
    AnimBlendFrameData *pFrameDataArray;

    RpAnimBlendAllocateData(pClump);

    pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    pAtomic = GETATOMICFROMCLUMP(pClump);
    pSkin = GETSKINFROMATOMIC(pAtomic);

    numBones = RpSkinGetNumBones(pSkin);

    pAnimBlendClump->SetNumberOfBones(numBones);

    pHierarchy = GETANIMHIERARCHYFROMSKINCLUMP(pClump);

    memset(BonePositions, 0, sizeof(BonePositions));
    SkinGetBonePositionsToTable(pClump, BonePositions);

    pFrameDataArray = pAnimBlendClump->GetFrameDataArray();

    for (int32 i = 0; i < numBones; i++)
    {
        int32 boneTag = pHierarchy->pNodeInfo[i].nodeID;
        {
            RpHAnimBlendInterpFrame *pStdKeyFrame =
                (RpHAnimBlendInterpFrame *)((RwUInt8 *)&pHierarchy->currentAnim[1] +
                                            i * pHierarchy->currentAnim->currentInterpKeyFrameSize);
            pFrameDataArray[i].pStdKeyFrame = pStdKeyFrame;
            pFrameDataArray[i].boneTag = boneTag;
        }
        pFrameDataArray[i].bonePosition = BonePositions[i];
    }

    pAnimBlendClump->ForAllFrames(FrameInitCBskin, NULL);

    pAnimBlendClump->GetFrameDataArray()[0].Flags |= 8;
}

static RwFrame *FrameForAllChildrenCountCBnonskin(RwFrame *pFrame, void *pData)
{
    (*(int32 *)pData)++;
    RwFrameForAllChildren(pFrame, FrameForAllChildrenCountCBnonskin, pData);
    return pFrame;
}

static void FrameInitCBnonskin(AnimBlendFrameData *pFrameData, void *pData)
{
    pFrameData->Flags = 0;
    pFrameData->posn = RwFrameGetMatrix(pFrameData->pFrame)->pos;
    pFrameData->boneTag = -1;
}

static RwFrame *FrameForAllChildrenFillFrameArrayCBnonskin(RwFrame *pFrame, void *pData)
{
    (*(AnimBlendFrameData **)pData)->pFrame = pFrame;
    (*(AnimBlendFrameData **)pData)++;
    RwFrameForAllChildren(pFrame, FrameForAllChildrenFillFrameArrayCBnonskin, pData);

    return pFrame;
}

static void RpAnimBlendClumpInitNonSkinned(RpClump *pClump)
{
    int32 count = 0;

    RpAnimBlendAllocateData(pClump);

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    RwFrame *pFrame = RpClumpGetFrame(pClump);

    RwFrameForAllChildren(pFrame, FrameForAllChildrenCountCBnonskin, &count);

    pAnimBlendClump->SetNumberOfFrames(count);

    AnimBlendFrameData *pFrameData = pAnimBlendClump->GetFrameDataArray();
    RwFrameForAllChildren(pFrame, FrameForAllChildrenFillFrameArrayCBnonskin, &pFrameData);

    pAnimBlendClump->ForAllFrames(FrameInitCBnonskin, NULL);

    pAnimBlendClump->GetFrameDataArray()[0].Flags |= 8;
}

void RpAnimBlendClumpInit(RpClump *pClump)
{
    if (IsClumpSkinned(pClump))
        RpAnimBlendClumpInitSkinned(pClump);
    else
        RpAnimBlendClumpInitNonSkinned(pClump);
}

bool RpAnimBlendClumpIsInitialized(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    return pAnimBlendClump && pAnimBlendClump->GetNumberOfFrames() != 0;
}

CAnimBlendAssociation *RpAnimBlendClumpAddAssociation(RpClump *pClump, CAnimBlendAssociation *pAssociation,
                                                      uint32 PlayFlags, float fStartTime, float fBlendAmount)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    AddListLink(&pAnimBlendClump->m_list, pAssociation->GetList());

    pAssociation->Start(fStartTime);
    pAssociation->SetFlag(PlayFlags);
    pAssociation->SetBlendAmount(fBlendAmount);

    return pAssociation;
}

void RpAnimBlendClumpSetBlendDeltas(RpClump *pClump, uint32 flag, float delta)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    ListLink *pList = pAnimBlendClump->m_list.pNext;
    ListLink *pListNext;

    while (pList)
    {
        pListNext = pList->pNext;
        CAnimBlendAssociation *pAnim = ANIMBLENDASSOC_FROM_LINK(pList);

        if (flag == 0 || pAnim->IsFlagSet(flag))
            pAnim->SetBlendDelta(delta);

        pList = pListNext;
    }
}

void RpAnimBlendClumpRemoveAllAssociations(RpClump *pClump)
{
    RpAnimBlendClumpRemoveAssociations(pClump, 0);
}

void RpAnimBlendClumpRemoveAssociations(RpClump *pClump, uint32 flag)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    ListLink *pList = pAnimBlendClump->m_list.pNext;
    ListLink *pListNext;

    while (pList)
    {
        pListNext = pList->pNext;
        CAnimBlendAssociation *pAnim = ANIMBLENDASSOC_FROM_LINK(pList);

        if (flag == 0 || pAnim->IsFlagSet(flag))
            delete pAnim;

        pList = pListNext;
    }
}

CAnimBlendAssociation *RpAnimBlendClumpGetAssociation(RpClump *pClump, const char *pName)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    uint32 hashKey = CKeyGen::GetUppercaseKey(pName);

    ListLink *pList = &pAnimBlendClump->m_list;
    while ((pList = pList->pNext) != NULL)
    {
        if (ANIMBLENDASSOC_FROM_LINK(pList)->GetAnimHashKey() == hashKey)
            return ANIMBLENDASSOC_FROM_LINK(pList);
    }

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendClumpGetAssociation(RpClump *pClump, uint32 id)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    ListLink *pList = &pAnimBlendClump->m_list;
    while ((pList = pList->pNext) != NULL)
    {
        if (ANIMBLENDASSOC_FROM_LINK(pList)->GetAnimId() == id)
            return ANIMBLENDASSOC_FROM_LINK(pList);
    }

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendClumpGetAssociation(RpClump *pClump, bool bStopFunctionConfusion,
                                                      CAnimBlendHierarchy *pHierarchy)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    ListLink *pList = &pAnimBlendClump->m_list;
    while ((pList = pList->pNext) != NULL)
    {
        if (ANIMBLENDASSOC_FROM_LINK(pList)->GetAnimHierarchy() == pHierarchy)
            return ANIMBLENDASSOC_FROM_LINK(pList);
    }

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendClumpGetMainAssociation(RpClump *pClump, CAnimBlendAssociation **pp2ndAnim,
                                                          float *pBlendVal2nd)
{
    float HighestVal = 0.0f, HighestVal2nd = 0.0f;
    CAnimBlendAssociation *pHighestAnim = NULL, *pHighestAnim2nd = NULL;

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    ListLink *pList = pAnimBlendClump->m_list.pNext;
    while (pList)
    {
        if (!ANIMBLENDASSOC_FROM_LINK(pList)->IsFlagSet(ASSOC_PARTIAL))
        {
            if (ANIMBLENDASSOC_FROM_LINK(pList)->GetBlendAmount() > HighestVal)
            {
                pHighestAnim2nd = pHighestAnim;
                HighestVal2nd = HighestVal;
                pHighestAnim = ANIMBLENDASSOC_FROM_LINK(pList);
                HighestVal = ANIMBLENDASSOC_FROM_LINK(pList)->GetBlendAmount();
            }
            else if (ANIMBLENDASSOC_FROM_LINK(pList)->GetBlendAmount() > HighestVal2nd)
            {
                pHighestAnim2nd = ANIMBLENDASSOC_FROM_LINK(pList);
                HighestVal2nd = ANIMBLENDASSOC_FROM_LINK(pList)->GetBlendAmount();
            }
        }
        pList = pList->pNext;
    }

    if (pp2ndAnim)
        *pp2ndAnim = pHighestAnim2nd;

    if (pBlendVal2nd)
        *pBlendVal2nd = HighestVal2nd;

    return pHighestAnim;
}

CAnimBlendAssociation *RpAnimBlendClumpGetMainPartialAssociation(RpClump *pClump)
{
    float HighestVal = 0.0f;
    CAnimBlendAssociation *pHighestAnim = NULL;

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    ListLink *pList = pAnimBlendClump->m_list.pNext;
    while (pList)
    {
        if (ANIMBLENDASSOC_FROM_LINK(pList)->IsFlagSet(ASSOC_PARTIAL) &&
            ANIMBLENDASSOC_FROM_LINK(pList)->GetBlendAmount() > HighestVal)
        {
            pHighestAnim = ANIMBLENDASSOC_FROM_LINK(pList);
            HighestVal = ANIMBLENDASSOC_FROM_LINK(pList)->GetBlendAmount();
        }
        pList = pList->pNext;
    }

    return pHighestAnim;
}

CAnimBlendAssociation *RpAnimBlendClumpGetMainAssociation_N(RpClump *pClump, Int32 N)
{
    Int32 Counter = 0;

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    ListLink *pList = &pAnimBlendClump->m_list;
    while ((pList = pList->pNext) != NULL)
    {
        CAnimBlendAssociation *pAnim = ANIMBLENDASSOC_FROM_LINK(pList);

        if (!pAnim->IsFlagSet(ASSOC_PARTIAL))
        {
            if (Counter++ == N)
                return pAnim;
        }
    }

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendClumpGetMainPartialAssociation_N(RpClump *pClump, Int32 N)
{
    Int32 Counter = 0;

    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    ListLink *pList = &pAnimBlendClump->m_list;
    while ((pList = pList->pNext) != NULL)
    {
        CAnimBlendAssociation *pAnim = ANIMBLENDASSOC_FROM_LINK(pList);

        if (pAnim->IsFlagSet(ASSOC_PARTIAL))
        {
            if (Counter++ == N)
                return pAnim;
        }
    }

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendClumpGetFirstAssociation(RpClump *pClump, uint32 flag)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    for (ListLink *pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
    {
        if (ANIMBLENDASSOC_FROM_LINK(pList)->IsFlagSet(flag))
            return ANIMBLENDASSOC_FROM_LINK(pList);
    }

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendGetNextAssociation(CAnimBlendAssociation *pAssociation)
{
    ListLink *pList = pAssociation->GetList()->pNext;

    if (pList)
        return ANIMBLENDASSOC_FROM_LINK(pList);

    return NULL;
}

CAnimBlendAssociation *RpAnimBlendGetNextAssociation(CAnimBlendAssociation *pAssociation, uint32 flag)
{
    ListLink *pList = pAssociation->GetList()->pNext;

    while (pList)
    {
        CAnimBlendAssociation *pAnim = ANIMBLENDASSOC_FROM_LINK(pList);
        if (pAnim->IsFlagSet(flag))
            return pAnim;
        pList = pList->pNext;
    }

    return NULL;
}

void RpAnimBlendClumpPauseAllAnimations(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    for (ListLink *pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
        ANIMBLENDASSOC_FROM_LINK(pList)->ClearFlag(ASSOC_RUNNING);
}

void RpAnimBlendClumpUnPauseAllAnimations(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    for (ListLink *pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
        ANIMBLENDASSOC_FROM_LINK(pList)->SetFlag(ASSOC_RUNNING);
}

int32 RpAnimBlendClumpGetNumAssociations(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    int32 count = 0;

    ListLink *pList = &pAnimBlendClump->m_list;
    while ((pList = pList->pNext) != NULL)
        count++;

    return count;
}

int32 RpAnimBlendClumpGetNumPartialAssociations(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    int32 count = 0;

    for (ListLink *pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
    {
        if (ANIMBLENDASSOC_FROM_LINK(pList)->IsFlagSet(ASSOC_PARTIAL))
            count++;
    }

    return count;
}

int32 RpAnimBlendClumpGetNumNonPartialAssociations(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    int32 count = 0;

    for (ListLink *pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
    {
        if (!ANIMBLENDASSOC_FROM_LINK(pList)->IsFlagSet(ASSOC_PARTIAL))
            count++;
    }

    return count;
}

CAnimBlendAssociation *RpAnimBlendClumpExtractAssociations(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    ListLink *pList = pAnimBlendClump->m_list.pNext;
    CAnimBlendAssociation *pAssoc = ANIMBLENDASSOC_FROM_LINK(pList);

    pAnimBlendClump->m_list.pNext = NULL;
    pList->pPrev = NULL;

    return pAssoc;
}

void RpAnimBlendClumpGiveAssociations(RpClump *pClump, CAnimBlendAssociation *pAssociations)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    RpAnimBlendClumpRemoveAllAssociations(pClump);

    pAnimBlendClump->m_list.pNext = pAssociations->GetList();
    pAssociations->GetList()->pPrev = &pAnimBlendClump->m_list;
}
