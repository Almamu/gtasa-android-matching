#include "AnimBlendAssociation.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendHierarchy.h"
#include "AnimBlendNode.h"
#include "AnimBlendSequence.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "../Maths/Quaternion.h"
#include "../Maths/Vector.h"
#include "../RwStuff/handy.h"
#include "../Task/TaskAnims.h"

void CAnimBlendAssociation::UpdateTimeStep(float fTimeStep, float oneOverTotalTime)
{
    if (IsFlagSet(ASSOC_RUNNING))
    {
        float timeScale;
        if (!IsFlagSet(ASSOC_MOVEMENT))
            timeScale = m_fSpeed;
        else
            timeScale = m_pAnimBlendHierarchy->GetTotalTime() * oneOverTotalTime;

        m_fTimeStep = timeScale * fTimeStep;
    }
}

bool CAnimBlendAssociation::UpdateTime(float fTimeStep, float oneOverTotalTime)
{
    if (IsFlagSet(ASSOC_RUNNING))
    {
        if (m_fCurrentTime >= m_pAnimBlendHierarchy->GetTotalTime())
            ClearFlag(ASSOC_RUNNING);
        else
        {
            m_fCurrentTime += m_fTimeStep;
            if (m_fCurrentTime >= m_pAnimBlendHierarchy->GetTotalTime())
            {
                if (IsFlagSet(ASSOC_REPEAT))
                    m_fCurrentTime -= m_pAnimBlendHierarchy->GetTotalTime();
                else
                {
                    m_fCurrentTime = m_pAnimBlendHierarchy->GetTotalTime();
                    if (IsFlagSet(ASSOC_FADEOUTWHENDONE))
                    {
                        SetFlag(ASSOC_DELETEFADEDOUT);
                        m_fBlendDelta = -4.0f;
                    }
                    if (m_cbType == ABCB_FINISH)
                    {
                        m_cbType = ABCB_NONE;
                        m_cb(this, m_pCBData);
                        SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
                    }
                }
            }
        }
    }
    return true;
}

bool CAnimBlendAssociation::UpdateBlend(float fTimeStep)
{
    float fBlendStep = m_fBlendDelta * fTimeStep;
    m_fBlendAmount += fBlendStep;

    if (m_fBlendAmount <= 0.0f && m_fBlendDelta < 0.0f)
    {
        m_fBlendAmount = 0.0f;
        m_fBlendDelta = 0.0f;
        if (IsFlagSet(ASSOC_DELETEFADEDOUT))
        {
            if (m_cbType == ABCB_FINISH || m_cbType == ABCB_DELETE)
            {
                m_cb(this, m_pCBData);
                if (m_cbType == ABCB_DELETE)
                    SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
                else
                    SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            }
            delete this;
            return false;
        }
    }

    // FAKEMATCH: the __builtin_expect only brings the function to the original's size (180 bytes) so that
    // config/nonmatching.csv can take the original's code; nothing says the source had one. Plain
    // `if (m_fBlendAmount > 1.0f)` gives the original's code but for the clamp's `m_fBlendDelta = 0.0f`, which ours
    // if-converts (`itt gt`) where the original branches to a block with its own `movs r0, #1; pop` (4 bytes
    // longer). An IR experiment gives the original's tail when that store's block isn't laid out right before the
    // return block (so tail duplication copies the return into it before if-conversion); no source shape tried does
    // that (see the cleanup issue).
    if (__builtin_expect(m_fBlendAmount > 1.0f, 0))
    {
        m_fBlendAmount = 1.0f;
        if (m_fBlendDelta > 0.0f)
            m_fBlendDelta = 0.0f;
    }
    return true;
}

struct AnimBlendUpdateData
{
    int32 includePartial;
    CAnimBlendNode *apAnimBlendNodeArrays[12];
};

static CAnimBlendClumpData *gpAnimBlendClump;

static void FrameUpdateCallBackSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackOffscreen(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackWithVelocityExtractionCompressedSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackNonSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void FrameUpdateCallBackWithVelocityExtractionCompressedNonSkinned(AnimBlendFrameData *pFrameData, void *pData);
static void RpAnimBlendNodeUpdateKeyframes(AnimBlendFrameData *pFrameData, AnimBlendUpdateData *pAnimBlendUpdateData,
                                           int32 numBones);

void RpAnimBlendClumpUpdateAnimations(RpClump *pClump, float fTimeStep, bool bOnScreen)
{
    AnimBlendUpdateData animBlendUpdateData;
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);
    CAnimBlendAssociation *pAssociation;
    int32 index = 0;
    float averageTime = 0.0f;
    float blendSum = 0.0f;
    float syncBlendSum;
    uint32 nodeAddr = 0;
    uint32 addr = 0;

    gpAnimBlendClump = pAnimBlendClump;

    ListLink *pList = pAnimBlendClump->m_list.pNext;
    if (pList == NULL)
        return;

    animBlendUpdateData.includePartial = FALSE;

    do
    {
        pAssociation = ANIMBLENDASSOC_FROM_LINK(pList);
        pList = pList->pNext;

        if (pAssociation->UpdateBlend(fTimeStep))
        {
            if (pAssociation->GetAnimHierarchy()->GetAnimSequences())
            {
                CAnimManager::UncompressAnimation(pAssociation->GetAnimHierarchy());
                if (index < 11)
                    animBlendUpdateData.apAnimBlendNodeArrays[index++] = pAssociation->GetNode(0);
                if (pAssociation->IsFlagSet(ASSOC_MOVEMENT))
                {
                    averageTime +=
                        pAssociation->GetTotalTime() / pAssociation->GetSpeed() * pAssociation->GetBlendAmount();
                    blendSum += pAssociation->GetBlendAmount();
                }
                else
                    animBlendUpdateData.includePartial = TRUE;
            }
        }
    } while (pList);

    for (pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
    {
        pAssociation = ANIMBLENDASSOC_FROM_LINK(pList);
        if (averageTime == 0.0f)
            pAssociation->UpdateTimeStep(fTimeStep, 1.0f);
        else
            pAssociation->UpdateTimeStep(fTimeStep, blendSum / averageTime);
    }

    animBlendUpdateData.apAnimBlendNodeArrays[index] = NULL;

    pAnimBlendClump->GetFrameDataArray()[0].Flags |= 0x80;
    bool bWasntOnScreen = (pAnimBlendClump->GetFrameDataArray()[0].Flags & 0x20) != 0;
    const int32 count = pAnimBlendClump->GetNumberOfBones();

    if (pAnimBlendClump->GetFrameDataArray()[0].Flags & 0x40)
    {
        if (IsClumpSkinned(pClump))
            pAnimBlendClump->ForAllFrames(FrameUpdateCallBackCompressedSkinned, &animBlendUpdateData);
        else
            pAnimBlendClump->ForAllFrames(FrameUpdateCallBackCompressedNonSkinned, &animBlendUpdateData);
    }
    else if (bOnScreen)
    {
        if (bWasntOnScreen)
            RpAnimBlendNodeUpdateKeyframes(pAnimBlendClump->GetFrameDataArray(), &animBlendUpdateData, count);

        if (IsClumpSkinned(pClump))
            pAnimBlendClump->ForAllFrames(FrameUpdateCallBackSkinned, &animBlendUpdateData);
        else
            pAnimBlendClump->ForAllFrames(FrameUpdateCallBackNonSkinned, &animBlendUpdateData);
        pAnimBlendClump->GetFrameDataArray()[0].Flags &= ~0x20;
    }
    else
    {
        pAnimBlendClump->ForAllFrames(FrameUpdateCallBackOffscreen, &animBlendUpdateData);
        pAnimBlendClump->GetFrameDataArray()[0].Flags |= 0x20;
    }

    for (pList = pAnimBlendClump->m_list.pNext; pList; pList = pList->pNext)
    {
        pAssociation = ANIMBLENDASSOC_FROM_LINK(pList);
        pAssociation->UpdateTime(fTimeStep, 1.0f);
    }

    RwFrameUpdateObjects(RpClumpGetFrame(pClump));
}

static void RpAnimBlendNodeUpdateKeyframes(AnimBlendFrameData *pFrameData, AnimBlendUpdateData *pAnimBlendUpdateData,
                                           int32 numBones)
{
    CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;

    while (*ppAnimBlendNode)
    {
        CAnimBlendAssociation *pAssoc = (*ppAnimBlendNode)->GetAssociation();
        for (int32 i = 0; i < numBones; i++)
        {
            if (!(pFrameData[i].Flags & 8) || !gpAnimBlendClump->GetVelocityPtr())
            {
                CAnimBlendNode *pNode = *ppAnimBlendNode + i;
                if (pNode->GetSequence())
                    pNode->FindKeyFrame(pAssoc->GetCurrentTime());
            }
        }
        ppAnimBlendNode++;
    }
}

static void FrameUpdateCallBackSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    if ((pFrameData->Flags & 8) && gpAnimBlendClump->GetVelocityPtr())
    {
        if (pFrameData->Flags & 0x10)
            FrameUpdateCallBackWith3dVelocityExtractionSkinned(pFrameData, pData);
        else
            FrameUpdateCallBackWithVelocityExtractionSkinned(pFrameData, pData);
        return;
    }

    AnimBlendUpdateData *pAnimBlendUpdateData = (AnimBlendUpdateData *)pData;
    RpHAnimBlendInterpFrame *pStdKeyFrame = pFrameData->pStdKeyFrame;
    CVector vec(0.0f, 0.0f, 0.0f), tempTrans;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f), tempQuat;
    float blendWithTrans = 0.0f;
    float partialBlend = 0.0f;

    if (pAnimBlendUpdateData->includePartial)
    {
        CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        } while (*++ppAnimBlendNode);
    }

    CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence())
        {
            (*ppAnimBlendNode)->Update(tempTrans, tempQuat, 1.0f - partialBlend);
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                blendWithTrans += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
            }
            if (DotProduct(quat, tempQuat) < 0.0f)
                quat -= tempQuat;
            else
                quat += tempQuat;
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        quat.Normalise();
        pStdKeyFrame->q.imag.x = quat.x;
        pStdKeyFrame->q.imag.y = quat.y;
        pStdKeyFrame->q.imag.z = quat.z;
        pStdKeyFrame->q.real = quat.w;
    }

    if (!(pFrameData->Flags & 4))
    {
        pStdKeyFrame->t = vec * blendWithTrans;
        pStdKeyFrame->t.x += (1.0f - blendWithTrans) * pFrameData->posn.x;
        pStdKeyFrame->t.y += (1.0f - blendWithTrans) * pFrameData->posn.y;
        pStdKeyFrame->t.z += (1.0f - blendWithTrans) * pFrameData->posn.z;
    }
}

static void FrameUpdateCallBackOffscreen(AnimBlendFrameData *pFrameData, void *pData)
{
    if ((pFrameData->Flags & 8) && gpAnimBlendClump->GetVelocityPtr())
        FrameUpdateCallBackWithVelocityExtractionSkinned(pFrameData, pData);
}

static void FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    RpHAnimBlendInterpFrame *pStdKeyFrame = pFrameData->pStdKeyFrame;
    AnimBlendUpdateData *pAnimBlendUpdateData = (AnimBlendUpdateData *)pData;
    CVector translationBefore(0.0f, 0.0f, 0.0f), translationAfter(0.0f, 0.0f, 0.0f);
    CVector endTrans(0.0f, 0.0f, 0.0f);
    CVector vec(0.0f, 0.0f, 0.0f), tempTrans;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f), tempQuat;
    bool hasLooped = false;
    float partialBlend = 0.0f;

    if (pAnimBlendUpdateData->includePartial)
    {
        CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence())
            {
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL) &&
                    !(*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x400))
                    partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
            }
        } while (*++ppAnimBlendNode);
    }

    CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence() &&
            (*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
            (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40) &&
            !(*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x2000))
        {
            (*ppAnimBlendNode)->GetCurrentTranslation(tempTrans, 1.0f - partialBlend);
            translationBefore.y += tempTrans.y;
            if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x80))
                translationBefore.x += tempTrans.x;
        }
    } while (*++ppAnimBlendNode);

    ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        bool animHasLooped = false;
        if ((*ppAnimBlendNode)->GetSequence())
        {
            animHasLooped = (*ppAnimBlendNode)->Update(tempTrans, tempQuat, 1.0f - partialBlend);
            if (DotProduct(quat, tempQuat) < 0.0f)
                quat -= tempQuat;
            else
                quat += tempQuat;

            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
                !(*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x2000))
            {
                vec += tempTrans;
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
                {
                    translationAfter.y += tempTrans.y;
                    if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x80))
                        translationAfter.x += tempTrans.x;
                    hasLooped |= animHasLooped;
                    if (animHasLooped)
                    {
                        (*ppAnimBlendNode)->GetEndTranslation(tempTrans, 1.0f - partialBlend);
                        endTrans.y += tempTrans.y;
                        if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x80))
                            endTrans.x += tempTrans.x;
                    }
                }
            }
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        quat.Normalise();
        pStdKeyFrame->q.imag.x = quat.x;
        pStdKeyFrame->q.imag.y = quat.y;
        pStdKeyFrame->q.imag.z = quat.z;
        pStdKeyFrame->q.real = quat.w;
    }

    if (!(pFrameData->Flags & 4))
    {
        gpAnimBlendClump->GetVelocityPtr()[0] = translationAfter.x - translationBefore.x;
        gpAnimBlendClump->GetVelocityPtr()[1] = translationAfter.y - translationBefore.y;
        if (hasLooped)
        {
            gpAnimBlendClump->GetVelocityPtr()[0] += endTrans.x;
            gpAnimBlendClump->GetVelocityPtr()[1] += endTrans.y;
        }

        vec.x -= translationAfter.x;
        vec.y -= translationAfter.y;

        pStdKeyFrame->t = vec;

        if (vec.z >= -0.8f)
        {
            if (vec.z < -0.4f)
                pStdKeyFrame->t.z = vec.z + pFrameData->posn.z * (vec.z * 2.5f + 2.0f);
            else
                pStdKeyFrame->t.z = vec.z + pFrameData->posn.z;
        }
        pStdKeyFrame->t.x += pFrameData->posn.x;
        pStdKeyFrame->t.y += pFrameData->posn.y;
    }
}

static void FrameUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    AnimBlendUpdateData *pAnimBlendUpdateData = (AnimBlendUpdateData *)pData;
    RpHAnimBlendInterpFrame *pStdKeyFrame = pFrameData->pStdKeyFrame;
    bool partial = false;
    float partialBlend = 0.0f;
    CVector translationBefore(0.0f, 0.0f, 0.0f), translationAfter(0.0f, 0.0f, 0.0f);
    CVector endTrans(0.0f, 0.0f, 0.0f);
    CVector vec(0.0f, 0.0f, 0.0f), tempTrans;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f), tempQuat;
    bool hasLooped = false;

    if (pAnimBlendUpdateData->includePartial)
    {
        CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence())
            {
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL) &&
                    !(*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x400))
                    partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
            }
        } while (*++ppAnimBlendNode);
    }

    CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence() &&
            (*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
            (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
        {
            (*ppAnimBlendNode)->GetCurrentTranslation(tempTrans, 1.0f - partialBlend);
            translationBefore += tempTrans;
        }
    } while (*++ppAnimBlendNode);

    ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        bool animHasLooped = false;
        if ((*ppAnimBlendNode)->GetSequence())
        {
            animHasLooped = (*ppAnimBlendNode)->Update(tempTrans, tempQuat, 1.0f - partialBlend);
            quat += tempQuat;
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
                {
                    translationAfter += tempTrans;
                    hasLooped |= animHasLooped;
                    if (animHasLooped)
                    {
                        (*ppAnimBlendNode)->GetEndTranslation(tempTrans, 1.0f - partialBlend);
                        endTrans += tempTrans;
                    }
                }
            }
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        quat.Normalise();
        pStdKeyFrame->q.imag.x = quat.x;
        pStdKeyFrame->q.imag.y = quat.y;
        pStdKeyFrame->q.imag.z = quat.z;
        pStdKeyFrame->q.real = quat.w;
    }

    if (!(pFrameData->Flags & 4))
    {
        RwV3d &OutPosition = pStdKeyFrame->t;

        *(CVector *)gpAnimBlendClump->GetVelocityPtr() = translationAfter - translationBefore;
        if (hasLooped)
            *(CVector *)gpAnimBlendClump->GetVelocityPtr() += endTrans;

        vec -= translationAfter;
        OutPosition = vec;
        OutPosition.x += pFrameData->posn.x;
        OutPosition.y += pFrameData->posn.y;
        OutPosition.z += pFrameData->posn.z;
    }
}

static void FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    if ((pFrameData->Flags & 8) && gpAnimBlendClump->GetVelocityPtr())
    {
        FrameUpdateCallBackWithVelocityExtractionCompressedSkinned(pFrameData, pData);
        return;
    }

    AnimBlendUpdateData *pAnimBlendUpdateData = (AnimBlendUpdateData *)pData;
    RpHAnimBlendInterpFrame *pStdKeyFrame = pFrameData->pStdKeyFrame;
    CVector vec(0.0f, 0.0f, 0.0f), tempTrans;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f), tempQuat;
    float blendWithTrans = 0.0f;
    float partialBlend = 0.0f;

    if (pAnimBlendUpdateData->includePartial)
    {
        CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        } while (*++ppAnimBlendNode);
    }

    CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence())
        {
            (*ppAnimBlendNode)->UpdateCompressed(tempTrans, tempQuat, 1.0f - partialBlend);
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                blendWithTrans += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
            }
            if (DotProduct(quat, tempQuat) < 0.0f)
                quat -= tempQuat;
            else
                quat += tempQuat;
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        quat.Normalise();
        pStdKeyFrame->q.imag.x = quat.x;
        pStdKeyFrame->q.imag.y = quat.y;
        pStdKeyFrame->q.imag.z = quat.z;
        pStdKeyFrame->q.real = quat.w;
    }

    if (!(pFrameData->Flags & 4))
    {
        pStdKeyFrame->t = vec * blendWithTrans;
        pStdKeyFrame->t.x += (1.0f - blendWithTrans) * pFrameData->posn.x;
        pStdKeyFrame->t.y += (1.0f - blendWithTrans) * pFrameData->posn.y;
        pStdKeyFrame->t.z += (1.0f - blendWithTrans) * pFrameData->posn.z;
    }
}

static void FrameUpdateCallBackWithVelocityExtractionCompressedSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    AnimBlendUpdateData *pAnimBlendUpdateData = (AnimBlendUpdateData *)pData;
    RpHAnimBlendInterpFrame *pStdKeyFrame = pFrameData->pStdKeyFrame;
    bool partial = false;
    float partialBlend = 0.0f;
    CVector translationBefore(0.0f, 0.0f, 0.0f), translationAfter(0.0f, 0.0f, 0.0f);
    CVector endTrans(0.0f, 0.0f, 0.0f);
    CVector vec(0.0f, 0.0f, 0.0f), tempTrans;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f), tempQuat;
    bool hasLooped = false;

    if (pAnimBlendUpdateData->includePartial)
    {
        CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        } while (*++ppAnimBlendNode);
    }

    CAnimBlendNode **ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence() &&
            (*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
            (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
        {
            (*ppAnimBlendNode)->GetCurrentTranslationCompressed(tempTrans, 1.0f - partialBlend);
            translationBefore += tempTrans;
        }
    } while (*++ppAnimBlendNode);

    ppAnimBlendNode = pAnimBlendUpdateData->apAnimBlendNodeArrays;
    do
    {
        bool animHasLooped = false;
        if ((*ppAnimBlendNode)->GetSequence())
        {
            animHasLooped = (*ppAnimBlendNode)->UpdateCompressed(tempTrans, tempQuat, 1.0f - partialBlend);
            quat += tempQuat;
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
                {
                    translationAfter += tempTrans;
                    hasLooped |= animHasLooped;
                    if (animHasLooped)
                    {
                        (*ppAnimBlendNode)->GetEndTranslationCompressed(tempTrans, 1.0f - partialBlend);
                        endTrans += tempTrans;
                    }
                }
            }
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        quat.Normalise();
        pStdKeyFrame->q.imag.x = quat.x;
        pStdKeyFrame->q.imag.y = quat.y;
        pStdKeyFrame->q.imag.z = quat.z;
        pStdKeyFrame->q.real = quat.w;
    }

    if (!(pFrameData->Flags & 4))
    {
        RwV3d &OutPosition = pStdKeyFrame->t;

        *(CVector *)gpAnimBlendClump->GetVelocityPtr() = translationAfter - translationBefore;
        if (hasLooped)
            *(CVector *)gpAnimBlendClump->GetVelocityPtr() += endTrans;

        vec -= translationAfter;
        OutPosition = vec;
        OutPosition.x += pFrameData->posn.x;
        OutPosition.y += pFrameData->posn.y;
        OutPosition.z += pFrameData->posn.z;
    }
}

static void FrameUpdateCallBackNonSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    if ((pFrameData->Flags & 8) && gpAnimBlendClump->GetVelocityPtr())
    {
        if (pFrameData->Flags & 0x10)
            FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(pFrameData, pData);
        else
            FrameUpdateCallBackWithVelocityExtractionNonSkinned(pFrameData, pData);
        return;
    }

    RwFrame *pFrame = pFrameData->pFrame;
    RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);
    CAnimBlendNode **ppAnimBlendNode;
    bool partial = false;
    float partialBlend = 0.0f;
    CVector vec(0.0f, 0.0f, 0.0f);
    // FAKEMATCH: the DWARF declares vec, quat, tempTrans, tempQuat (one per line); tempQuat first gives the original's
    // stack slots (it shares its slot with the inlined velocity function's quat)
    CQuaternion tempQuat;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f);
    CVector tempTrans;
    float blendWithTrans = 0.0f;

    if (((AnimBlendUpdateData *)pData)->includePartial)
    {
        for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode;
             ppAnimBlendNode++)
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        }
    }

    for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode; ppAnimBlendNode++)
    {
        if ((*ppAnimBlendNode)->GetSequence())
        {
            (*ppAnimBlendNode)->Update(tempTrans, tempQuat, 1.0f - partialBlend);
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                blendWithTrans += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
            }
            quat += tempQuat;
        }
        ++*ppAnimBlendNode;
    }

    if (!(pFrameData->Flags & 2))
    {
        RwMatrixSetIdentityMacro(pMatrix);
        quat.Normalise();
        quat.Get(pMatrix);
    }

    if (!(pFrameData->Flags & 4))
    {
        *RwMatrixGetPos(pMatrix) = vec;
        pMatrix->pos.x += (1.0f - blendWithTrans) * pFrameData->posn.x;
        pMatrix->pos.y += (1.0f - blendWithTrans) * pFrameData->posn.y;
        pMatrix->pos.z += (1.0f - blendWithTrans) * pFrameData->posn.z;
    }

    RwMatrixUpdate(pMatrix);
}

static void FrameUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    RwFrame *pFrame = pFrameData->pFrame;
    RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);
    CAnimBlendNode **ppAnimBlendNode;
    bool partial = false;
    float partialBlend = 0.0f;
    // FAKEMATCH: the DWARF declares translationBefore, translationAfter, tempTrans, endTrans, tempQuat, vec, quat (one
    // per line); vec before endTrans and quat before tempQuat give the original's registers and stack slots
    CVector translationBefore(0.0f, 0.0f, 0.0f);
    CVector translationAfter(0.0f, 0.0f, 0.0f);
    CVector tempTrans;
    CVector vec(0.0f, 0.0f, 0.0f);
    CVector endTrans(0.0f, 0.0f, 0.0f);
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f);
    CQuaternion tempQuat;
    bool hasLooped = false;

    if (((AnimBlendUpdateData *)pData)->includePartial)
    {
        for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode;
             ppAnimBlendNode++)
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        }
    }

    for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode; ppAnimBlendNode++)
    {
        if ((*ppAnimBlendNode)->GetSequence() &&
            (*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
            (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40) &&
            !(*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x2000))
        {
            (*ppAnimBlendNode)->GetCurrentTranslation(tempTrans, 1.0f - partialBlend);
            translationBefore.y += tempTrans.y;
            if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x80))
                translationBefore.x += tempTrans.x;
        }
    }

    for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode; ppAnimBlendNode++)
    {
        bool animHasLooped = false;
        if ((*ppAnimBlendNode)->GetSequence())
        {
            animHasLooped = (*ppAnimBlendNode)->Update(tempTrans, tempQuat, 1.0f - partialBlend);
            quat += tempQuat;
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
                !(*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x2000))
            {
                vec += tempTrans;
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
                {
                    translationAfter.y += tempTrans.y;
                    if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x80))
                        translationAfter.x += tempTrans.x;
                    hasLooped |= animHasLooped;
                    if (animHasLooped)
                    {
                        (*ppAnimBlendNode)->GetEndTranslation(tempTrans, 1.0f - partialBlend);
                        endTrans.y += tempTrans.y;
                        if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x80))
                            endTrans.x += tempTrans.x;
                    }
                }
            }
        }
        ++*ppAnimBlendNode;
    }

    if (!(pFrameData->Flags & 2))
    {
        RwMatrixSetIdentityMacro(pMatrix);
        quat.Normalise();
        quat.Get(pMatrix);
    }

    if (!(pFrameData->Flags & 4))
    {
        gpAnimBlendClump->GetVelocityPtr()[0] = translationAfter.x - translationBefore.x;
        gpAnimBlendClump->GetVelocityPtr()[1] = translationAfter.y - translationBefore.y;
        if (hasLooped)
        {
            gpAnimBlendClump->GetVelocityPtr()[0] += endTrans.x;
            gpAnimBlendClump->GetVelocityPtr()[1] += endTrans.y;
        }

        vec.x -= translationAfter.x;
        vec.y -= translationAfter.y;
        *RwMatrixGetPos(pMatrix) = vec;
    }

    RwMatrixUpdate(pMatrix);
}

static void FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    RwFrame *pFrame = pFrameData->pFrame;
    RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);
    CAnimBlendNode **ppAnimBlendNode;
    bool partial = false;
    float partialBlend = 0.0f;
    CVector translationBefore(0.0f, 0.0f, 0.0f);
    CVector translationAfter(0.0f, 0.0f, 0.0f);
    CVector endTrans(0.0f, 0.0f, 0.0f);
    // FAKEMATCH: the DWARF declares quat last (after tempTrans, tempQuat and vec); declared here it gets the
    // original's stack slots
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f);
    CVector tempTrans;
    CQuaternion tempQuat;
    CVector vec(0.0f, 0.0f, 0.0f);
    bool hasLooped = false;

    if (((AnimBlendUpdateData *)pData)->includePartial)
    {
        ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        } while (*++ppAnimBlendNode);
    }

    ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence() &&
            (*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
            (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
        {
            (*ppAnimBlendNode)->GetCurrentTranslation(tempTrans, 1.0f - partialBlend);
            translationBefore += tempTrans;
        }
    } while (*++ppAnimBlendNode);

    ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays;
    do
    {
        bool animHasLooped = false;
        if ((*ppAnimBlendNode)->GetSequence())
        {
            animHasLooped = (*ppAnimBlendNode)->Update(tempTrans, tempQuat, 1.0f - partialBlend);
            quat += tempQuat;
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
                {
                    translationAfter += tempTrans;
                    hasLooped |= animHasLooped;
                    if (animHasLooped)
                    {
                        (*ppAnimBlendNode)->GetEndTranslation(tempTrans, 1.0f - partialBlend);
                        endTrans += tempTrans;
                    }
                }
            }
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        RwMatrixSetIdentityMacro(pMatrix);
        quat.Normalise();
        quat.Get(pMatrix);
    }

    if (!(pFrameData->Flags & 4))
    {
        *(CVector *)gpAnimBlendClump->GetVelocityPtr() = translationAfter - translationBefore;
        if (hasLooped)
            *(CVector *)gpAnimBlendClump->GetVelocityPtr() += endTrans;

        vec -= translationAfter;
        *RwMatrixGetPos(pMatrix) = vec;
        pMatrix->pos.x += pFrameData->posn.x;
        pMatrix->pos.y += pFrameData->posn.y;
        pMatrix->pos.z += pFrameData->posn.z;
    }

    RwMatrixUpdate(pMatrix);
}

static void FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    if ((pFrameData->Flags & 8) && gpAnimBlendClump->GetVelocityPtr())
    {
        FrameUpdateCallBackWithVelocityExtractionCompressedNonSkinned(pFrameData, pData);
        return;
    }

    RwFrame *pFrame = pFrameData->pFrame;
    RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);
    CAnimBlendNode **ppAnimBlendNode;
    bool partial = false;
    float partialBlend = 0.0f;
    CVector vec(0.0f, 0.0f, 0.0f);
    // FAKEMATCH: the DWARF declares vec, quat, tempTrans, tempQuat (one per line); tempQuat first gives the original's
    // stack slots (it shares its slot with the inlined velocity function's quat)
    CQuaternion tempQuat;
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f);
    CVector tempTrans;
    float blendWithTrans = 0.0f;

    if (((AnimBlendUpdateData *)pData)->includePartial)
    {
        for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode;
             ppAnimBlendNode++)
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        }
    }

    for (ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays; *ppAnimBlendNode; ppAnimBlendNode++)
    {
        if ((*ppAnimBlendNode)->GetSequence())
        {
            (*ppAnimBlendNode)->UpdateCompressed(tempTrans, tempQuat, 1.0f - partialBlend);
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                blendWithTrans += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
            }
            quat += tempQuat;
        }
        ++*ppAnimBlendNode;
    }

    if (!(pFrameData->Flags & 2))
    {
        RwMatrixSetIdentityMacro(pMatrix);
        quat.Normalise();
        quat.Get(pMatrix);
    }

    if (!(pFrameData->Flags & 4))
    {
        *RwMatrixGetPos(pMatrix) = vec;
        pMatrix->pos.x += (1.0f - blendWithTrans) * pFrameData->posn.x;
        pMatrix->pos.y += (1.0f - blendWithTrans) * pFrameData->posn.y;
        pMatrix->pos.z += (1.0f - blendWithTrans) * pFrameData->posn.z;
    }

    RwMatrixUpdate(pMatrix);
}

static void FrameUpdateCallBackWithVelocityExtractionCompressedNonSkinned(AnimBlendFrameData *pFrameData, void *pData)
{
    RwFrame *pFrame = pFrameData->pFrame;
    RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);
    CAnimBlendNode **ppAnimBlendNode;
    bool partial = false;
    float partialBlend = 0.0f;
    CVector translationBefore(0.0f, 0.0f, 0.0f);
    CVector translationAfter(0.0f, 0.0f, 0.0f);
    CVector endTrans(0.0f, 0.0f, 0.0f);
    // FAKEMATCH: the DWARF declares quat last (after tempTrans, tempQuat and vec); declared here it gets the
    // original's stack slots
    CQuaternion quat(0.0f, 0.0f, 0.0f, 0.0f);
    CVector tempTrans;
    CQuaternion tempQuat;
    CVector vec(0.0f, 0.0f, 0.0f);
    bool hasLooped = false;

    if (((AnimBlendUpdateData *)pData)->includePartial)
    {
        ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays;
        do
        {
            if ((*ppAnimBlendNode)->GetSequence() && (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(ASSOC_PARTIAL))
                partialBlend += (*ppAnimBlendNode)->GetAssociation()->GetBlendAmount();
        } while (*++ppAnimBlendNode);
    }

    ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays;
    do
    {
        if ((*ppAnimBlendNode)->GetSequence() &&
            (*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION) &&
            (*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
        {
            (*ppAnimBlendNode)->GetCurrentTranslationCompressed(tempTrans, 1.0f - partialBlend);
            translationBefore += tempTrans;
        }
    } while (*++ppAnimBlendNode);

    ppAnimBlendNode = ((AnimBlendUpdateData *)pData)->apAnimBlendNodeArrays;
    do
    {
        bool animHasLooped = false;
        if ((*ppAnimBlendNode)->GetSequence())
        {
            animHasLooped = (*ppAnimBlendNode)->UpdateCompressed(tempTrans, tempQuat, 1.0f - partialBlend);
            quat += tempQuat;
            if ((*ppAnimBlendNode)->GetSequence()->IsFlagSet(SEQ_KEYFRAMES_HAVE_TRANSLATION))
            {
                vec += tempTrans;
                if ((*ppAnimBlendNode)->GetAssociation()->IsFlagSet(0x40))
                {
                    translationAfter += tempTrans;
                    hasLooped |= animHasLooped;
                    if (animHasLooped)
                    {
                        (*ppAnimBlendNode)->GetEndTranslationCompressed(tempTrans, 1.0f - partialBlend);
                        endTrans += tempTrans;
                    }
                }
            }
        }
        ++*ppAnimBlendNode;
    } while (*++ppAnimBlendNode);

    if (!(pFrameData->Flags & 2))
    {
        RwMatrixSetIdentityMacro(pMatrix);
        quat.Normalise();
        quat.Get(pMatrix);
    }

    if (!(pFrameData->Flags & 4))
    {
        *(CVector *)gpAnimBlendClump->GetVelocityPtr() = translationAfter - translationBefore;
        if (hasLooped)
            *(CVector *)gpAnimBlendClump->GetVelocityPtr() += endTrans;

        vec -= translationAfter;
        *RwMatrixGetPos(pMatrix) = vec;
        pMatrix->pos.x += pFrameData->posn.x;
        pMatrix->pos.y += pFrameData->posn.y;
        pMatrix->pos.z += pFrameData->posn.z;
    }

    RwMatrixUpdate(pMatrix);
}

CAnimBlendAssociation *RpAnimBlendClumpGetFirstAssociation(RpClump *pClump)
{
    CAnimBlendClumpData *pAnimBlendClump = *RPANIMBLENDCLUMPDATA(pClump);

    if (RpAnimBlendClumpIsInitialized(pClump))
    {
        if (pAnimBlendClump->m_list.pNext)
            return ANIMBLENDASSOC_FROM_LINK(pAnimBlendClump->m_list.pNext);
    }
    return NULL;
}
