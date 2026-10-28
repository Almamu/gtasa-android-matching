// Work in progress: 98 of 101 functions match (everything but the three below; compiled by `make compile` and
// counted). Left:
// - CTaskInteriorBeInHouse::GetInfoForPedToUse: 312 bytes against 316. The original tests `randNum <= 99` again
//   before the sink search (a second `cmp r4, #0x63`); ours folds both thresholds to the same constant and jump
//   threading drops the second test. Probably the probabilities are written another way (the DWARF has probInBed,
//   probInChair and probAtSink locals at lines 163-165 and the gang test at 167); the values tried here are a guess
//   that gives the original's thresholds (90 for the chair, 100 for the rest).
// - CTaskInteriorLieInBed::ProcessPed: the original's size; the two paths that blend the loop anim and set
//   m_updatePedPos end with their own `movs r6, #0` (return false) before the m_updatePedPos store, where ours
//   tail-merges it into the function's last block. Separate `return false` statements, an early return when the
//   anims aren't loaded and swapping the prev-anim tests didn't change it.
// - CTaskInteriorSitAtDesk::ProcessPed: 1188 bytes against 1192, the same `movs r6, #0` difference after the
//   StartRandomLoopAnim(1000) paths (plus the alignment nop it shifts).
// Shapes that mattered: if/else-if chains are tested in reverse source order (docs/decompiling.md
// §4.1); pedPos as a CVector copied from GetPosition() with only .z restored (copied in integer registers); the
// UseInfo switch's case order sets its literal pool; `0.2f * 0.2f` (0x3d23d70b), not 0.04f.
#include "TaskInterior.h"
#include "TaskAnims.h"
#include "TaskBasic.h"
#include "TaskCarUtils.h"
#include "TaskManager.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Control/pathfind.h"
#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Event/Events.h"
#include "../Interiors/Interior.h"
#include "../Interiors/InteriorGroup.h"
#include "../Interiors/InteriorManager.h"
#include "../Maths/Maths.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Ragdoll/IKChain.h"

CTaskInteriorBeInHouse::CTaskInteriorBeInHouse(InteriorGroup_c *pInteriorGroup)
    : CTaskComplex()
{
    m_pInteriorGroup = pInteriorGroup;
    m_pCurrInterior = NULL;
    m_pCurrInteriorInfo = NULL;
}

CTaskInteriorBeInHouse::~CTaskInteriorBeInHouse()
{
}

CTask *CTaskInteriorBeInHouse::Clone() const
{
    return new CTaskInteriorBeInHouse(m_pInteriorGroup);
}

CTask *CTaskInteriorBeInHouse::CreateNextSubTask(CPed *pPed)
{
    int32 time;
    pPed->m_nPedFlags.bHasJustSoughtCover = true;
    GetInfoForPedToUse(pPed, &time);
    return new CTaskInteriorUseInfo(m_pCurrInteriorInfo, m_pCurrInterior, time, false);
}

CTask *CTaskInteriorBeInHouse::CreateFirstSubTask(CPed *pPed)
{
    int32 time;
    GetInfoForPedToUse(pPed, &time);
    return new CTaskInteriorUseInfo(m_pCurrInteriorInfo, m_pCurrInterior, time, true);
}

CTask *CTaskInteriorBeInHouse::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

void CTaskInteriorBeInHouse::GetInfoForPedToUse(CPed *pPed, int32 *pTime)
{
    int32 probInBed = 10;
    int32 probInChair = 90;
    int32 probAtSink = 0;

    if (CPedType::IsGangType(pPed->GetPedType()))
    {
        probInBed = 100;
        probInChair = 0;
    }

    m_pCurrInteriorInfo = NULL;
    int32 randNum = CGeneral::GetRandomNumberInRange(0, 100);

    if (randNum < probInChair)
    {
        if (CGeneral::GetRandomTrueFalse())
        {
            if (!m_pInteriorGroup->FindInteriorInfo(3, &m_pCurrInteriorInfo, &m_pCurrInterior))
                m_pInteriorGroup->FindInteriorInfo(4, &m_pCurrInteriorInfo, &m_pCurrInterior);
        }
        else
        {
            if (!m_pInteriorGroup->FindInteriorInfo(4, &m_pCurrInteriorInfo, &m_pCurrInterior))
                m_pInteriorGroup->FindInteriorInfo(3, &m_pCurrInteriorInfo, &m_pCurrInterior);
        }
        *pTime = -1;
    }

    if (randNum < probInChair + probInBed && m_pCurrInteriorInfo == NULL)
    {
        m_pInteriorGroup->FindInteriorInfo(1, &m_pCurrInteriorInfo, &m_pCurrInterior);
        *pTime = -1;
    }

    if (randNum < probInChair + probInBed + probAtSink && m_pCurrInteriorInfo == NULL)
    {
        m_pInteriorGroup->FindInteriorInfo(5, &m_pCurrInteriorInfo, &m_pCurrInterior);
        *pTime = CGeneral::GetRandomNumberInRange(5000, 30000);
    }

    if (m_pCurrInteriorInfo == NULL)
    {
        m_pInteriorGroup->FindInteriorInfo(1, &m_pCurrInteriorInfo, &m_pCurrInterior);
        *pTime = -1;

        if (m_pCurrInteriorInfo == NULL)
        {
            m_pInteriorGroup->FindInteriorInfo(2, &m_pCurrInteriorInfo, &m_pCurrInterior);
            *pTime = -1;
        }
    }
}

CTaskInteriorBeInOffice::CTaskInteriorBeInOffice(InteriorGroup_c *pInteriorGroup)
    : CTaskComplex()
{
    m_pInteriorGroup = pInteriorGroup;
    m_pCurrInterior = NULL;
    m_pCurrInteriorInfo = NULL;
}

CTaskInteriorBeInOffice::~CTaskInteriorBeInOffice()
{
}

CTask *CTaskInteriorBeInOffice::Clone() const
{
    return new CTaskInteriorBeInOffice(m_pInteriorGroup);
}

CTask *CTaskInteriorBeInOffice::CreateNextSubTask(CPed *pPed)
{
    int32 time;
    pPed->m_nPedFlags.bHasJustSoughtCover = true;
    GetInfoForPedToUse(&time);
    return new CTaskInteriorUseInfo(m_pCurrInteriorInfo, m_pCurrInterior, time, false);
}

CTask *CTaskInteriorBeInOffice::CreateFirstSubTask(CPed *pPed)
{
    int32 time;
    GetInfoForPedToUse(&time);
    return new CTaskInteriorUseInfo(m_pCurrInteriorInfo, m_pCurrInterior, time, true);
}

CTask *CTaskInteriorBeInOffice::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

void CTaskInteriorBeInOffice::GetInfoForPedToUse(int32 *pTime)
{
    do
    {
        int32 reqdInfoType = 6;
        if (m_pCurrInteriorInfo && m_pCurrInteriorInfo->type == 6)
            reqdInfoType = 7;

        m_pInteriorGroup->FindInteriorInfo(reqdInfoType, &m_pCurrInteriorInfo, &m_pCurrInterior);

        if (reqdInfoType == 7)
            *pTime = CGeneral::GetRandomNumberInRange(5000, 10000);
        else if (CGeneral::GetRandomNumberInRange(0, 100) > 20)
            *pTime = -1;
        else
            *pTime = CGeneral::GetRandomNumberInRange(5000, 30000);
    } while (m_pCurrInteriorInfo == NULL);
}

CTaskInteriorBeInShop::CTaskInteriorBeInShop(InteriorGroup_c *pInteriorGroup)
    : CTaskComplexWander(PEDMOVE_WALK, CGeneral::GetRandomNumberInRange(0, 8), true, 0.2f)
{
    m_pInteriorGroup = pInteriorGroup;
    m_currInteriorInfo = NULL;
    m_scanForStuff = true;
}

CTaskInteriorBeInShop::~CTaskInteriorBeInShop()
{
}

CTask *CTaskInteriorBeInShop::Clone() const
{
    return new CTaskInteriorBeInShop(m_pInteriorGroup);
}

void CTaskInteriorBeInShop::ScanForStuff(CPed *pPed)
{
    InteriorInfo_t *pInteriorInfo = NULL;
    Interior_c *pInterior = NULL;
    float distSq;

    if (m_scanForStuff == false)
        return;

    if (m_pInteriorGroup->FindClosestInteriorInfo(-1, pPed->GetPosition(), 2.0f, &pInteriorInfo, &pInterior, &distSq) &&
        m_currInteriorInfo != pInteriorInfo)
    {
        if (pInteriorInfo->type == 8)
        {
            int32 randNum = CGeneral::GetRandomNumberInRange(0, 100);
            if (randNum > 50)
            {
                CEventInteriorUseInfo interiorInfoEvent(pInteriorInfo, pInterior, 0, false);
                pPed->GetPedIntelligence()->AddEvent(interiorInfoEvent, false);
            }
            else
                g_ikChainMan.LookAt("TaskBeInShop", pPed, NULL, 3000, -1, &pInteriorInfo->pos, true, 0.25f, 500, 3,
                                    false);
        }
        else if (pInteriorInfo->type == 9)
        {
            if (CGeneral::GetRandomNumberInRange(0, 100) > 80)
            {
                m_scanForStuff = false;
                CEventInteriorUseInfo interiorInfoEvent(pInteriorInfo, pInterior, 0, false);
                pPed->GetPedIntelligence()->AddEvent(interiorInfoEvent, false);
            }
        }

        m_currInteriorInfo = pInteriorInfo;
    }
}

CTaskInteriorShopKeeper::CTaskInteriorShopKeeper(InteriorGroup_c *pInteriorGroup, bool8 isSetup)
    : CTaskComplex()
{
    m_pInteriorGroup = pInteriorGroup;
    m_isSetup = isSetup;
    m_pInteriorInfo = NULL;
    m_pInterior = NULL;
    m_startServeAnim = false;
}

CTaskInteriorShopKeeper::~CTaskInteriorShopKeeper()
{
    if (m_pInteriorInfo)
        m_pInteriorInfo->beingUsed = false;
}

CTask *CTaskInteriorShopKeeper::Clone() const
{
    CTaskInteriorShopKeeper *pTask = new CTaskInteriorShopKeeper(m_pInteriorGroup, m_isSetup);
    pTask->m_pInteriorInfo = m_pInteriorInfo;
    pTask->m_pInterior = m_pInterior;
    return pTask;
}

CTask *CTaskInteriorShopKeeper::CreateNextSubTask(CPed *pPed)
{
    return new CTaskInteriorUseInfo(m_pInteriorInfo, m_pInterior, 0, false);
}

CTask *CTaskInteriorShopKeeper::CreateFirstSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        m_pInteriorGroup->FindInteriorInfo(10, &m_pInteriorInfo, &m_pInterior);
    m_pInteriorInfo->beingUsed = true;

    if (m_isSetup)
        return new CTaskInteriorUseInfo(m_pInteriorInfo, m_pInterior, 0, false);

    m_isSetup = true;
    return new CTaskInteriorUseInfo(m_pInteriorInfo, m_pInterior, 0, true);
}

CTask *CTaskInteriorShopKeeper::ControlSubTask(CPed *pPed)
{
    if (m_startServeAnim)
    {
        m_startServeAnim = false;
        return new CTaskSimpleRunAnim(ANIM_INT_SHOP_PED, ANIM_INT_SHOP_SERVE, 4.0f, false);
    }
    return m_pSubTask;
}

CTaskInteriorGoToInfo::CTaskInteriorGoToInfo(InteriorInfo_t *pInteriorInfo, Interior_c *pInterior, bool8 doInstantly)
    : CTaskComplex()
{
    m_pInteriorInfo = pInteriorInfo;
    m_pInterior = pInterior;
    m_doInstantly = doInstantly;
}

CTaskInteriorGoToInfo::~CTaskInteriorGoToInfo()
{
}

CTask *CTaskInteriorGoToInfo::Clone() const
{
    return new CTaskInteriorGoToInfo(m_pInteriorInfo, m_pInterior, m_doInstantly);
}

CTask *CTaskInteriorGoToInfo::CreateNextSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        return NULL;

    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_NODE_ROUTE ||
        m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_GO_TO_POINT)
    {
        CVector vec = pPed->GetPosition() - CVector(m_pInteriorInfo->pos);
        vec.z = 0.0f;
        float distSq = vec.MagnitudeSqr();
        if (distSq > 0.2f * 0.2f)
            return new CTaskComplexFollowNodeRoute(
                PEDMOVE_WALK, CVector(m_pInteriorInfo->pos), 0.2f, CTaskComplexFollowNodeRoute::ms_fSlowDownDistance,
                CTaskComplexFollowNodeRoute::ms_fFollowNodeThresholdHeightChange, false, -1, true);
        CVector dir(m_pInteriorInfo->dir);
        float heading = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f));
        return new CTaskSimpleAchieveHeading(heading, CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                             CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
    }
    return NULL;
}

CTask *CTaskInteriorGoToInfo::CreateFirstSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        return NULL;

    if (m_doInstantly)
    {
        CVector dir = m_pInteriorInfo->dir;
        pPed->SetPosition(m_pInteriorInfo->pos);
        float heading = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f));
        pPed->SetCurrentHeading(heading);
        pPed->SetDesiredHeading(heading);
        pPed->SetHeading(heading);
        return NULL;
    }

    Interior_c *pCurrInterior = g_interiorMan.GetPedsInterior(pPed);
    if (pCurrInterior == m_pInterior)
    {
        CTask *p = new CTaskSimpleGoToPoint(PEDMOVE_WALK, CVector(m_pInteriorInfo->pos), 0.2f, false, false);
        return p;
    }

    CVector doorPos = ThePaths.FindNodePointer(m_pInterior->m_doorAddr)->GetCoors();
    CTaskComplexFollowNodeRoute *pTask = new CTaskComplexFollowNodeRoute(
        PEDMOVE_WALK, doorPos, 0.2f, CTaskComplexFollowNodeRoute::ms_fSlowDownDistance,
        CTaskComplexFollowNodeRoute::ms_fFollowNodeThresholdHeightChange, false, -1, true);
    pTask->SetStartNode(pCurrInterior->m_doorAddr);
    return pTask;
}

CTask *CTaskInteriorGoToInfo::ControlSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        return NULL;
    return m_pSubTask;
}

CTaskInteriorUseInfo::CTaskInteriorUseInfo(InteriorInfo_t *pInteriorInfo, Interior_c *pInterior, int32 duration,
                                           bool8 doInstantly)
    : CTaskComplex()
{
    m_pInteriorInfo = pInteriorInfo;
    m_pInterior = pInterior;
    m_duration = duration;
    m_doInstantly = doInstantly;
}

CTaskInteriorUseInfo::~CTaskInteriorUseInfo()
{
    if (m_pInteriorInfo)
        m_pInteriorInfo->beingUsed = false;
}

CTask *CTaskInteriorUseInfo::Clone() const
{
    return new CTaskInteriorUseInfo(m_pInteriorInfo, m_pInterior, m_duration, m_doInstantly);
}

bool CTaskInteriorUseInfo::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (m_pInteriorInfo->pNoCollisionEntity)
        pPed->m_pNOCollisionVehicle = NULL;
    return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
}

CTask *CTaskInteriorUseInfo::CreateNextSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        return NULL;

    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_INTERIOR_GOTO_INFO)
    {
        if (m_pInteriorInfo->type == 3)
            return new CTaskInteriorLieInBed(m_duration, m_pInteriorInfo, false, m_doInstantly);
        else if (m_pInteriorInfo->type == 4)
            return new CTaskInteriorLieInBed(m_duration, m_pInteriorInfo, true, m_doInstantly);
        else if (m_pInteriorInfo->type == 1)
            return new CTaskInteriorSitInChair(m_duration, m_pInteriorInfo, m_doInstantly);
        else if (m_pInteriorInfo->type == 2)
            return new CTaskSimpleStandStill(9999999, false, false, 8.0f);
        else if (m_pInteriorInfo->type == 5)
        {
            if (g_interiorMan.AreAnimsLoaded(0))
            {
                float blendTime = 4.0f;
                if (m_doInstantly)
                    blendTime = 1000.0f;
                return new CTaskSimpleRunTimedAnim(ANIM_INT_HOUSE_PED, ANIM_INT_KITCHEN_SINK, blendTime, 4.0f,
                                                   m_duration, false);
            }
        }
        else if (m_pInteriorInfo->type == 6)
            return new CTaskInteriorSitAtDesk(m_duration, m_pInteriorInfo, m_doInstantly);
        else if (m_pInteriorInfo->type == 7)
        {
            if (g_interiorMan.AreAnimsLoaded(2))
                return new CTaskSimpleStandStill(5000, false, false, 8.0f);
        }
        else if (m_pInteriorInfo->type == 8)
        {
            if (g_interiorMan.AreAnimsLoaded(1))
            {
                pPed->Say(188, 0, 1.0f, false, false, false);
                return new CTaskSimpleRunAnim(ANIM_INT_SHOP_PED, ANIM_INT_SHOP_SHELF, 4.0f, false);
            }
        }
        else if (m_pInteriorInfo->type == 9)
        {
            if (g_interiorMan.AreAnimsLoaded(1))
            {
                CPed *pShopKeeper = m_pInterior->m_pInteriorGroup->GetPed(0);
                CTask *pShopKeeperTask = pShopKeeper->GetPedIntelligence()->GetTaskDefault();
                if (pShopKeeperTask->GetTaskType() == CTaskTypes::TASK_INTERIOR_SHOPKEEPER)
                {
                    ((CTaskInteriorShopKeeper *)pShopKeeperTask)->m_startServeAnim = true;
                    pPed->Say(189, 0, 1.0f, false, false, false);
                    CTaskComplexSequence *pTaskSeq = new CTaskComplexSequence();
                    pTaskSeq->AddTask(new CTaskSimpleRunAnim(ANIM_INT_SHOP_PED, ANIM_INT_SHOP_PAY, 4.0f, false));
                    return pTaskSeq;
                }
            }
        }
        else if (m_pInteriorInfo->type == 10)
            return new CTaskSimpleStandStill(0, true, false, 8.0f);
    }

    if (m_pInteriorInfo->pNoCollisionEntity)
        pPed->m_pNOCollisionVehicle = NULL;
    return NULL;
}

CTask *CTaskInteriorUseInfo::CreateFirstSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        return NULL;
    m_pInteriorInfo->beingUsed = true;
    return new CTaskInteriorGoToInfo(m_pInteriorInfo, m_pInterior, m_doInstantly);
}

CTask *CTaskInteriorUseInfo::ControlSubTask(CPed *pPed)
{
    if (m_pInteriorInfo == NULL)
        return NULL;
    if (m_pInteriorInfo->pNoCollisionEntity)
        pPed->m_pNOCollisionVehicle = m_pInteriorInfo->pNoCollisionEntity;
    return m_pSubTask;
}

CTaskInteriorSitInChair::CTaskInteriorSitInChair(int32 duration, InteriorInfo_t *pInteriorInfo, bool8 doInstantly)
    : CTaskSimple()
{
    m_duration = duration;
    m_pInteriorInfo = pInteriorInfo;
    m_doInstantly = doInstantly;
    m_pAnim = NULL;
    m_prevAnimId = (AnimationId)-1;
    m_updatePedPos = false;
    m_taskFinished = false;
    m_taskAborting = false;
}

CTaskInteriorSitInChair::~CTaskInteriorSitInChair()
{
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

CTask *CTaskInteriorSitInChair::Clone() const
{
    return new CTaskInteriorSitInChair(m_duration, m_pInteriorInfo, m_doInstantly);
}

bool CTaskInteriorSitInChair::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (g_ikChainMan.IsLooking(pPed))
            g_ikChainMan.AbortLookAt(pPed, 250);
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-1000.0f);
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        return true;
    }
    m_taskAborting = true;
    return false;
}

bool CTaskInteriorSitInChair::ProcessPed(CPed *pPed)
{
    int32 currAnimId = m_pAnim ? m_pAnim->GetAnimId() : -1;
    pPed->SetMoveState(PEDMOVE_STILL);

    if (m_taskFinished && !RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_INT_LOUNGE_CHAIR_OUT))
        return true;

    if (m_taskAborting)
    {
        if (!g_interiorMan.AreAnimsLoaded(0))
            return true;
        if (currAnimId == ANIM_INT_LOUNGE_CHAIR_IN)
            m_pAnim->SetBlendDelta(-8.0f);
        else if (currAnimId == ANIM_INT_LOUNGE_CHAIR_OUT)
            m_pAnim->SetSpeed(3.0f);
        else if (currAnimId == ANIM_INT_LOUNGE_CHAIR_LOOP && !m_updatePedPos)
        {
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                   ANIM_INT_LOUNGE_CHAIR_OUT, 1000.0f);
            m_pAnim->SetFinishCallback(FinishAnimCB, this);
            m_updatePedPos = true;
            return false;
        }
    }

    if (m_pAnim)
    {
        if (m_updatePedPos)
        {
            CVector pedPos = pPed->GetPosition();
            float pedZ = pedPos.z;
            if (currAnimId == ANIM_INT_LOUNGE_CHAIR_LOOP)
            {
                pedPos = pPed->GetMatrix() * CCarEnterExit::ms_vecPedChairAnimOffset;
                float heading = CGeneral::LimitRadianAngle(pPed->GetCurrentHeading() + PI);
                pPed->SetCurrentHeading(heading);
                pPed->SetDesiredHeading(heading);
                pPed->SetHeading(heading);
            }
            else if (currAnimId == ANIM_INT_LOUNGE_CHAIR_OUT)
                pedPos = pPed->GetMatrix() * CCarEnterExit::ms_vecPedChairAnimOffset;
            pedPos.z = pedZ;
            pPed->SetPosition(pedPos);
            m_updatePedPos = false;
        }

        if (m_taskTimer.IsSet() && m_taskTimer.IsOutOfTime() && m_pAnim->GetAnimId() != ANIM_INT_LOUNGE_CHAIR_OUT)
        {
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                   ANIM_INT_LOUNGE_CHAIR_OUT, 1000.0f);
            m_pAnim->SetFinishCallback(FinishAnimCB, this);
            m_updatePedPos = true;
        }

        if (m_pAnim->GetAnimId() == ANIM_INT_LOUNGE_CHAIR_IN)
        {
            CVector vec = CVector(m_pInteriorInfo->pos) - pPed->GetPosition();
            float len = vec.Magnitude();
            float dist = CMaths::Min(len, 0.02f);
            vec = vec / len * dist;
            CVector pedRight = pPed->GetMatrix().GetRight();
            CVector pedForward = pPed->GetMatrix().GetForward();
            pPed->m_extractedVelocity.x = DotProduct(vec, pedRight);
            pPed->m_extractedVelocity.y = DotProduct(vec, pedForward);
            float heading = CGeneral::LimitRadianAngle(
                CGeneral::GetRadianAngleBetweenPoints(m_pInteriorInfo->dir.x, m_pInteriorInfo->dir.y, 0.0f, 0.0f));
            pPed->SetDesiredHeading(heading);
        }
    }
    else if (g_interiorMan.AreAnimsLoaded(0))
    {
        if (m_prevAnimId == -1)
        {
            if (m_doInstantly)
            {
                if (m_duration >= 0)
                    m_taskTimer.Set(CTimer::GetTimeInMilliseconds(), m_duration);
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                       ANIM_INT_LOUNGE_CHAIR_LOOP, 1000.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
                m_updatePedPos = true;
            }
            else
            {
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                       ANIM_INT_LOUNGE_CHAIR_IN, 4.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
            }
        }
        else if (m_prevAnimId == ANIM_INT_LOUNGE_CHAIR_IN)
        {
            if (m_duration >= 0)
                m_taskTimer.Set(CTimer::GetTimeInMilliseconds(), m_duration);
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                   ANIM_INT_LOUNGE_CHAIR_LOOP, 1000.0f);
            m_pAnim->SetFinishCallback(FinishAnimCB, this);
            m_updatePedPos = true;
        }
    }

    if (m_pAnim && m_pAnim->GetAnimId() == ANIM_INT_LOUNGE_CHAIR_LOOP)
    {
        if (!g_ikChainMan.IsLooking(pPed) && CGeneral::GetRandomNumberInRange(0, 1000) > 980)
        {
            InteriorGroup_c *pInteriorGroup = g_interiorMan.GetPedsInteriorGroup(pPed);
            if (pInteriorGroup == NULL)
                return false;
            InteriorInfo_t *pInteriorInfo = NULL;
            Interior_c *pInterior = NULL;
            float distSq;
            pInteriorGroup->FindClosestInteriorInfo(0, pPed->GetPosition(), 10.0f, &pInteriorInfo, &pInterior, &distSq);
            if (pInteriorInfo)
            {
                int32 timeToWatch = CGeneral::GetRandomNumberInRange(10000, 20000);
                g_ikChainMan.LookAt("TaskSitInChair", pPed, NULL, timeToWatch, -1, &pInteriorInfo->pos, false, 0.25f,
                                    500, 3, false);
            }
        }
    }
    else if (g_ikChainMan.IsLooking(pPed))
        g_ikChainMan.AbortLookAt(pPed, 250);

    return false;
}

void CTaskInteriorSitInChair::FinishAnimCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskInteriorSitInChair *pTask = (CTaskInteriorSitInChair *)pData;
    pTask->m_prevAnimId = (AnimationId)pAnim->GetAnimId();
    if (pTask->m_prevAnimId == ANIM_INT_LOUNGE_CHAIR_OUT)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    if (pTask->m_taskAborting && pTask->m_prevAnimId == ANIM_INT_LOUNGE_CHAIR_IN)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    pTask->m_pAnim = NULL;
}

CTaskInteriorLieInBed::CTaskInteriorLieInBed(int32 duration, InteriorInfo_t *pInteriorInfo, bool8 rightHandSide,
                                             bool8 doInstantly)
    : CTaskSimple()
{
    m_duration = duration;
    m_pInteriorInfo = pInteriorInfo;
    m_doInstantly = doInstantly;
    m_pAnim = NULL;
    m_prevAnimId = (AnimationId)-1;
    m_animOffset = rightHandSide ? ANIM_INT_BEDRM_BED_IN_R : ANIM_INT_BEDRM_BED_IN_L;
    m_updatePedPos = false;
    m_taskFinished = false;
    m_taskAborting = false;
}

CTaskInteriorLieInBed::~CTaskInteriorLieInBed()
{
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

CTask *CTaskInteriorLieInBed::Clone() const
{
    return new CTaskInteriorLieInBed(m_duration, m_pInteriorInfo, m_rightHandSide, m_doInstantly);
}

bool CTaskInteriorLieInBed::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-1000.0f);
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        pPed->GetPedIntelligence()->SetPedThreatScannerActivationState(true, false, false);
        return true;
    }
    m_taskAborting = true;
    return false;
}

bool CTaskInteriorLieInBed::ProcessPed(CPed *pPed)
{
    int32 currAnimId = m_pAnim ? m_pAnim->GetAnimId() : -1;
    pPed->SetMoveState(PEDMOVE_STILL);

    if (m_taskFinished &&
        !RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, (AnimationId)(m_animOffset + 2)))
    {
        pPed->GetPedIntelligence()->SetPedThreatScannerActivationState(true, false, false);
        return true;
    }

    if (m_taskAborting)
    {
        if (!g_interiorMan.AreAnimsLoaded(0))
        {
            pPed->GetPedIntelligence()->SetPedThreatScannerActivationState(true, false, false);
            return true;
        }
        if (currAnimId == m_animOffset)
            m_pAnim->SetBlendDelta(-8.0f);
        else if (currAnimId == m_animOffset + 1)
        {
            if (!m_updatePedPos)
            {
                m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                       (AnimationId)(m_animOffset + 2), 1000.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
                m_updatePedPos = true;
                return false;
            }
        }
        else if (currAnimId == m_animOffset + 2)
            m_pAnim->SetSpeed(3.0f);
    }

    if (m_pAnim)
    {
        if (m_updatePedPos)
        {
            CVector pedPos = pPed->GetPosition();
            float pedZ = pedPos.z;
            if ((currAnimId | 1) == ANIM_INT_BEDRM_BED_OUT_L)
                pedPos = pPed->GetMatrix() * CCarEnterExit::ms_vecPedBedLAnimOffset;
            else if (currAnimId == ANIM_INT_BEDRM_BED_IN_R + 1 || currAnimId == ANIM_INT_BEDRM_BED_IN_R + 2)
                pedPos = pPed->GetMatrix() * CCarEnterExit::ms_vecPedBedRAnimOffset;
            pedPos.z = pedZ;
            pPed->SetPosition(pedPos);
            m_updatePedPos = false;

            if (currAnimId == m_animOffset + 1)
            {
                float heading = CGeneral::LimitRadianAngle(pPed->GetCurrentHeading() + PI);
                pPed->SetCurrentHeading(heading);
                pPed->SetDesiredHeading(heading);
                pPed->SetHeading(heading);
            }
        }

        if (m_taskTimer.IsSet() && m_taskTimer.IsOutOfTime() && m_pAnim->GetAnimId() != m_animOffset + 2)
        {
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                   (AnimationId)(m_animOffset + 2), 1000.0f);
            m_pAnim->SetFinishCallback(FinishAnimCB, this);
            m_updatePedPos = true;
        }

        if (m_pAnim->GetAnimId() == m_animOffset)
        {
            CVector vec = CVector(m_pInteriorInfo->pos) - pPed->GetPosition();
            float len = vec.Magnitude();
            float dist = CMaths::Min(len, 0.02f);
            vec = vec / len * dist;
            CVector pedRight = pPed->GetMatrix().GetRight();
            CVector pedForward = pPed->GetMatrix().GetForward();
            pPed->m_extractedVelocity.x = DotProduct(vec, pedRight);
            pPed->m_extractedVelocity.y = DotProduct(vec, pedForward);
            float heading = CGeneral::LimitRadianAngle(
                CGeneral::GetRadianAngleBetweenPoints(m_pInteriorInfo->dir.x, m_pInteriorInfo->dir.y, 0.0f, 0.0f));
            pPed->SetDesiredHeading(heading);
        }
    }
    else
    {
        if (!g_interiorMan.AreAnimsLoaded(0))
            return false;

        if (m_prevAnimId == -1)
        {
            pPed->GetPedIntelligence()->SetPedThreatScannerActivationState(false, false, false);
            if (m_doInstantly)
            {
                if (m_duration >= 0)
                    m_taskTimer.Set(CTimer::GetTimeInMilliseconds(), m_duration);
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                       (AnimationId)(m_animOffset + 1), 1000.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
                m_updatePedPos = true;
                return false;
            }
            else
            {
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                       (AnimationId)m_animOffset, 4.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
            }
        }
        else if (m_prevAnimId == m_animOffset)
        {
            if (m_duration >= 0)
                m_taskTimer.Set(CTimer::GetTimeInMilliseconds(), m_duration);
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_HOUSE_PED,
                                                   (AnimationId)(m_animOffset + 1), 1000.0f);
            m_pAnim->SetFinishCallback(FinishAnimCB, this);
            m_updatePedPos = true;
            return false;
        }
    }

    return false;
}

void CTaskInteriorLieInBed::FinishAnimCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskInteriorLieInBed *pTask = (CTaskInteriorLieInBed *)pData;
    pTask->m_prevAnimId = (AnimationId)pAnim->GetAnimId();
    if (pTask->m_prevAnimId == pTask->m_animOffset + 2)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    if (pTask->m_taskAborting && pTask->m_prevAnimId == pTask->m_animOffset)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    pTask->m_pAnim = NULL;
}

CTaskInteriorSitAtDesk::CTaskInteriorSitAtDesk(int32 duration, InteriorInfo_t *pInteriorInfo, bool8 doInstantly)
    : CTaskSimple()
{
    m_duration = duration;
    m_pInteriorInfo = pInteriorInfo;
    m_doInstantly = doInstantly;
    m_pAnim = NULL;
    m_prevAnimId = (AnimationId)-1;
    m_updatePedPos = false;
    m_taskFinished = false;
    m_taskAborting = false;
}

CTaskInteriorSitAtDesk::~CTaskInteriorSitAtDesk()
{
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

CTask *CTaskInteriorSitAtDesk::Clone() const
{
    return new CTaskInteriorSitAtDesk(m_duration, m_pInteriorInfo, m_doInstantly);
}

bool CTaskInteriorSitAtDesk::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-1000.0f);
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        return true;
    }
    m_taskAborting = true;
    return false;
}

bool CTaskInteriorSitAtDesk::ProcessPed(CPed *pPed)
{
    int32 currAnimId = m_pAnim ? m_pAnim->GetAnimId() : -1;
    pPed->SetMoveState(PEDMOVE_STILL);

    if (m_taskFinished && !RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_INT_OFFICE_DESK_OUT))
    {
        float heading = CGeneral::LimitRadianAngle(pPed->GetCurrentHeading() + PI);
        pPed->SetCurrentHeading(heading);
        pPed->SetDesiredHeading(heading);
        pPed->SetHeading(heading);
        return true;
    }

    if (m_taskAborting)
    {
        if (!g_interiorMan.AreAnimsLoaded(2))
            return true;
        if (currAnimId == ANIM_INT_OFFICE_DESK_IN)
            m_pAnim->SetBlendDelta(-8.0f);
        else if (currAnimId >= ANIM_INT_OFFICE_DESK_IDLELOOP && currAnimId <= ANIM_INT_OFFICE_DESK_WATCH)
        {
            if (!m_updatePedPos)
            {
                m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_OFFICE_PED,
                                                       ANIM_INT_OFFICE_DESK_OUT, 1000.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
                m_updatePedPos = true;
                return false;
            }
        }
        else if (currAnimId == ANIM_INT_OFFICE_DESK_OUT)
            m_pAnim->SetSpeed(2.0f);
    }

    if (m_pAnim)
    {
        if (m_updatePedPos)
        {
            CVector pedPos = pPed->GetPosition();
            float pedZ = pedPos.z;
            if (currAnimId >= ANIM_INT_OFFICE_DESK_IDLELOOP && currAnimId <= ANIM_INT_OFFICE_DESK_BOREDLOOP)
                pedPos = pPed->GetMatrix() * CCarEnterExit::ms_vecPedDeskAnimOffset;
            else if (currAnimId == ANIM_INT_OFFICE_DESK_OUT)
                pedPos = pPed->GetMatrix() * -CCarEnterExit::ms_vecPedDeskAnimOffset;
            pedPos.z = pedZ;
            pPed->SetPosition(pedPos);
            m_updatePedPos = false;
        }

        if (m_taskTimer.IsSet() && m_taskTimer.IsOutOfTime())
        {
            if (m_pAnim->GetAnimId() != ANIM_INT_OFFICE_DESK_OUT)
            {
                m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
                m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_OFFICE_PED,
                                                       ANIM_INT_OFFICE_DESK_OUT, 1000.0f);
                m_pAnim->SetFinishCallback(FinishAnimCB, this);
                m_updatePedPos = true;
            }
        }
        else if (m_animTimer.IsSet() && m_animTimer.IsOutOfTime())
        {
            m_animTimer.Unset();
            if (CGeneral::GetRandomTrueFalse())
                StartRandomOneOffAnim(pPed);
            else
                StartRandomLoopAnim(pPed, 4.0f);
        }

        if (m_pAnim->GetAnimId() == ANIM_INT_OFFICE_DESK_IN)
        {
            CVector vec = CVector(m_pInteriorInfo->pos) - pPed->GetPosition();
            float len = vec.Magnitude();
            float dist = CMaths::Min(len, 0.02f);
            vec = vec / len * dist;
            CVector pedRight = pPed->GetMatrix().GetRight();
            CVector pedForward = pPed->GetMatrix().GetForward();
            pPed->m_extractedVelocity.x = DotProduct(vec, pedRight);
            pPed->m_extractedVelocity.y = DotProduct(vec, pedForward);
            float heading = CGeneral::LimitRadianAngle(
                CGeneral::GetRadianAngleBetweenPoints(m_pInteriorInfo->dir.x, m_pInteriorInfo->dir.y, 0.0f, 0.0f));
            pPed->SetDesiredHeading(heading);
        }
    }
    else if (g_interiorMan.AreAnimsLoaded(2))
    {
        if (m_prevAnimId == -1)
        {
            if (m_doInstantly)
            {
                if (m_duration >= 0)
                    m_taskTimer.Set(CTimer::GetTimeInMilliseconds(), m_duration);
                StartRandomLoopAnim(pPed, 1000.0f);
                m_updatePedPos = true;
                return false;
            }
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_OFFICE_PED,
                                                   ANIM_INT_OFFICE_DESK_IN, 4.0f);
            m_pAnim->SetFinishCallback(FinishAnimCB, this);
        }
        else if (m_prevAnimId == ANIM_INT_OFFICE_DESK_IN)
        {
            if (m_duration >= 0)
                m_taskTimer.Set(CTimer::GetTimeInMilliseconds(), m_duration);
            StartRandomLoopAnim(pPed, 1000.0f);
            m_updatePedPos = true;
            return false;
        }
        else if (m_prevAnimId >= ANIM_INT_OFFICE_DESK_CRASH && m_prevAnimId <= ANIM_INT_OFFICE_DESK_WATCH)
            StartRandomLoopAnim(pPed, 4.0f);
    }

    return false;
}

void CTaskInteriorSitAtDesk::StartRandomLoopAnim(CPed *pPed, float blendSpeed)
{
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);

    int32 animId;
    int32 animDuration;
    int32 randNum = CGeneral::GetRandomNumberInRange(0, 100);
    if (randNum > 40)
    {
        animId = ANIM_INT_OFFICE_DESK_TYPELOOP;
        animDuration = CGeneral::GetRandomNumberInRange(7000, 12000);
    }
    else if (randNum > 10)
    {
        animId = ANIM_INT_OFFICE_DESK_IDLELOOP;
        animDuration = CGeneral::GetRandomNumberInRange(2000, 5000);
    }
    else
    {
        animId = ANIM_INT_OFFICE_DESK_BOREDLOOP;
        animDuration = CGeneral::GetRandomNumberInRange(2000, 5000);
    }

    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_OFFICE_PED, (AnimationId)animId,
                                           blendSpeed);
    m_pAnim->SetFinishCallback(FinishAnimCB, this);
    m_animTimer.Set(CTimer::GetTimeInMilliseconds(), animDuration);
}

void CTaskInteriorSitAtDesk::StartRandomOneOffAnim(CPed *pPed)
{
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);

    AnimationId animId;
    int32 randNum = CGeneral::GetRandomNumberInRange(0, 100);
    if (randNum > 60)
        animId = ANIM_INT_OFFICE_DESK_READ;
    else if (randNum > 35)
        animId = ANIM_INT_OFFICE_DESK_DRINK;
    else if (randNum > 10)
        animId = ANIM_INT_OFFICE_DESK_WATCH;
    else
        animId = ANIM_INT_OFFICE_DESK_CRASH;

    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_INT_OFFICE_PED, animId, 4.0f);
    m_pAnim->SetFinishCallback(FinishAnimCB, this);
}

void CTaskInteriorSitAtDesk::FinishAnimCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskInteriorSitAtDesk *pTask = (CTaskInteriorSitAtDesk *)pData;
    pTask->m_prevAnimId = (AnimationId)pAnim->GetAnimId();
    if (pTask->m_prevAnimId == ANIM_INT_OFFICE_DESK_OUT)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    if (pTask->m_taskAborting && pTask->m_prevAnimId == ANIM_INT_OFFICE_DESK_IN)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    pTask->m_pAnim = NULL;
}
