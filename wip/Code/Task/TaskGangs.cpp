// Not matching yet (chunk #173). Left:
// - not drafted: the ControlSubTasks (GangLeader, GangFollower, TrackEntity, GangHassleVehicle, GangHasslePed,
//   StareAtPed, GoToVehicleAndLean, PassObject, GangJoinRespond, ProstituteSolicit), GangLeader::ScanForStuff,
//   GangFollower::CreateNextSubTask, GoToPointFine::SetBlendedMoveAnim, GoToVehicleAndLean::CreateNextSubTask and
//   CalcTargetPos, LeanOnVehicle::ProcessPed, PassObject::CreateFirstSubTask, ProstituteSolicit::IsTaskValid,
//   CreateSubTask and CreateNextSubTask; the header's CreateTask functions aren't inline yet.
// - drafted, not matching: GangLeader::TryToPassObject (2 bytes short, an IsPlayer compare); GangFollower's
//   constructor, Clone, CreateFirstSubTask and CalculateOffsetPosition; TrackEntity's CreateFirstSubTask,
//   CalcTargetPos and CalcMoveRatio; GangHassleVehicle's CreateNextSubTask, CreateFirstSubTask (the original inlines
//   CalcTargetOffset, which is 16 bytes bigger here: the DWARF's bBoxMin/bBoxMax/right/forward locals aren't
//   reproduced), CalcTargetOffset and GetTargetHeading; DoHandSignal::ProcessPed; ProstituteSolicit's destructor
//   (ours if-converts) and CreateFirstSubTask (only a narrow tail branch to CreateSubTask, which isn't drafted yet).
#include "TaskGangs.h"
#include "TaskBasic.h"
#include "TaskGoTo.h"
#include "TaskCar.h"
#include "../Ragdoll/IKChain.h"
#include "TaskAnims.h"
#include "TaskManager.h"
#include "TaskFlee.h"
#include "../Collision/ColModel.h"
#include "../ModelInfo/ModelInfo.h"
#include "TaskSeekEntity.h"
#include "../Peds/PedIntelligence.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimManager.h"
#include "../Core/General.h"
#include "../Core/Physical.h"
#include "../Maths/Maths.h"
#include "../Core/ModelIndices.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedType.h"
#include "../Renderer/Streaming.h"
#include "../Vehicles/Vehicle.h"

// defined in Entity.cpp
bool IsEntityPointerValid(CEntity *pEntity);

const float CTaskComplexGangFollower::ms_fDistFromLeaderCanStop = 8.0f;
const float CTaskComplexGangFollower::ms_fDistFromLeaderCanStopSqr = 64.0f;
const float CTaskComplexGangFollower::ms_fTargetSlowDownDist = 5.0f;
const float CTaskComplexGangFollower::ms_fTargetSlowDownDistSqr = 25.0f;
const float CTaskComplexGangFollower::ms_fLeaderIsMovingDeltaDistSqr = 9.0f;
const int CTaskComplexGangFollower::ms_iMaxStaticCounter = 8;
uint32 CTaskComplexGangFollower::ms_nUseClimbing = 1;

const float CTaskComplexProstituteSolicit::ms_fMaxSolicitDistanceSqr = 100.0f;
const int CTaskComplexProstituteSolicit::ms_iGiveUpTime = 10000;
const float CTaskComplexProstituteSolicit::ms_fMaxSolicitSpeedSqr = 4.0f;
const float CTaskComplexProstituteSolicit::ms_fSlowEnoughSpeedForSexSqr = 0.5625f;
const float CTaskComplexProstituteSolicit::ms_fMinSecludedDistForSexSqr = 400.0f;
const float CTaskComplexProstituteSolicit::ms_fTooCloseDistForSexSqr = 56.25f;
const int CTaskComplexProstituteSolicit::ms_iScanForPedsFreq = 1000;
const float CTaskComplexProstituteSolicit::ms_fGiveUpDistanceSqr = 16.0f;
const int CTaskComplexProstituteSolicit::ms_iChargePerSec = 2;
const int CTaskComplexProstituteSolicit::ms_iHealthPerSec = 2;
const int CTaskComplexProstituteSolicit::ms_iShagFreqSlow = 850;
const int CTaskComplexProstituteSolicit::ms_iShagFreqMid = 450;
const int CTaskComplexProstituteSolicit::ms_iShagFreqFast = 120;

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexGangLeader

CTaskComplexGangLeader::CTaskComplexGangLeader(CPedGroup *pPedGroup)
    : CTaskComplex()
{
    m_pPedGroup = pPedGroup;
    m_animsReferenced = false;
}

CTaskComplexGangLeader::~CTaskComplexGangLeader()
{
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
}

bool CTaskComplexGangLeader::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (m_pSubTask)
    {
        if (!m_pSubTask->MakeAbortable(pPed, iPriority, pEvent))
            return false;
    }
    pPed->m_nPedFlags.bDontAcceptIKLookAts = false;
    return true;
}

CTask *CTaskComplexGangLeader::CreateNextSubTask(CPed *pPed)
{
    int32 numMembers = m_pPedGroup->GetGroupMembership()->CountMembers();

    if (m_pSubTask && (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_STAND_STILL ||
                       m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM))
    {
        int32 id = CGeneral::GetRandomNumberInRange(0, numMembers);
        CPed *pMember = m_pPedGroup->GetGroupMembership()->GetMember(id);
        if (pMember)
            return new CTaskComplexTurnToFaceEntityOrCoord(pMember,
                                                           CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                                           CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
    }

    int32 randNum = CGeneral::GetRandomNumberInRange(0, 100);
    if (numMembers < 3 || randNum >= 96)
    {
        int32 timeToWander = CGeneral::GetRandomNumberInRange(0, 15000) + 15000;
        m_wanderTimer.Set(CTimer::GetTimeInMilliseconds(), timeToWander);
        return new CTaskComplexWanderGang(PEDMOVE_WALK, (uint8)CGeneral::GetRandomNumberInRange(0, 8), 5000, true,
                                          0.05f);
    }
    return new CTaskSimpleStandStill(5000, false, false, 8.0f);
}

CTask *CTaskComplexGangLeader::CreateFirstSubTask(CPed *pPed)
{
    return CreateNextSubTask(pPed);
}

AnimationId CTaskComplexGangLeader::GetDrinkAnim(CPed *pPed)
{
    switch (pPed->GetModelIndex())
    {
    case 103:
    case 105:
        return ANIM_GANG_DRINK_FAT;
    }
    return ANIM_GANG_DRINK;
}

AnimationId CTaskComplexGangLeader::GetSmokeAnim(CPed *pPed)
{
    switch (pPed->GetModelIndex())
    {
    case 103:
    case 105:
        return ANIM_GANG_SMOKE_FAT;
    }
    return ANIM_GANG_SMOKE;
}

AnimationId CTaskComplexGangLeader::GetRandomGangAmbientAnim(CPed *pPed, CEntity *objectBeingHeld)
{
    if (objectBeingHeld)
    {
        if (objectBeingHeld->GetModelIndex() == MI_GANG_DRINK)
        {
            if (CGeneral::GetRandomNumber() & 1)
                return GetDrinkAnim(pPed);
            return (AnimationId)(ANIM_GANG_TALK_A + CGeneral::GetRandomNumberInRange(0, 4));
        }
        else if (objectBeingHeld->GetModelIndex() == MI_GANG_SMOKE)
        {
            if (CGeneral::GetRandomNumber() & 1)
                return GetSmokeAnim(pPed);
        }
    }
    return (AnimationId)(ANIM_GANG_TALK_A + CGeneral::GetRandomNumberInRange(0, 8));
}

bool8 CTaskComplexGangLeader::ShouldLoadGangAnims()
{
    CVehicle *pVehicle = CWorld::Players[CWorld::PlayerInFocus].pPed->m_pMyVehicle;
    if (CWorld::Players[CWorld::PlayerInFocus].pPed->m_nPedFlags.bInVehicle && pVehicle)
    {
        if (pVehicle->GetMoveSpeed().MagnitudeSqr() > 0.2f * 0.2f)
            return false;
    }
    return !CStreaming::IsVeryBusy();
}

void CTaskComplexGangLeader::DoGangAbuseSpeech(CPed *pPed1, CPed *pPed2)
{
    if (!CPedType::IsGangType(pPed1->m_nPedType))
        return;
    if (!CPedType::IsGangType(pPed2->m_nPedType) && !pPed2->IsPlayer())
        return;

    if (pPed2->m_nPedType == PEDTYPE_GANG1)
        pPed1->Say(1, 0, 1.0f, false, false, false);
    else if (pPed2->m_nPedType == PEDTYPE_GANG2 || pPed2->IsPlayer())
        pPed1->Say(4, 0, 1.0f, false, false, false);
    else
    {
        switch (pPed2->m_nPedType)
        {
        case PEDTYPE_GANG4:
            pPed1->Say(7, 0, 1.0f, false, false, false);
            break;
        case PEDTYPE_GANG5:
            pPed1->Say(8, 0, 1.0f, false, false, false);
            break;
        case PEDTYPE_GANG6:
            pPed1->Say(6, 0, 1.0f, false, false, false);
            break;
        case PEDTYPE_GANG7:
            pPed1->Say(5, 0, 1.0f, false, false, false);
            break;
        case PEDTYPE_GANG8:
            pPed1->Say(3, 0, 1.0f, false, false, false);
            break;
        }
    }
}

void CTaskComplexGangLeader::DoGangAttackSpeech(CPed *pPed1, CPed *pPed2)
{
    if (!pPed1 || !pPed2)
        return;

    if (CPedType::IsGangType(pPed1->m_nPedType) &&
        (CPedType::IsGangType(pPed2->m_nPedType) || pPed2 == (CPed *)FindPlayerPed(0)))
    {
        switch (pPed2->m_nPedType)
        {
        case PEDTYPE_GANG1:
            pPed1->Say(17, 0, 1.0f, false, false, false);
            break;
        case PEDTYPE_GANG3:
            pPed1->Say(18, 0, 1.0f, false, false, false);
            break;
        case PEDTYPE_GANG8:
            pPed1->Say(19, 0, 1.0f, false, false, false);
            break;
        }
    }
}

CPed *CTaskComplexGangLeader::TryToPassObject(CPed *pPed, CPedGroup *pPedGroup)
{
    float distSqr;
    CPed *pClosestPed = pPedGroup->GetClosestGroupPed(pPed, &distSqr);
    if (pClosestPed && distSqr < 4.0f)
    {
        if (pPed->IsPlayer())
            pClosestPed = NULL;
        return pClosestPed;
    }
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexGangFollower

CTaskComplexGangFollower::CTaskComplexGangFollower(CPedGroup *pPedGroup, CPed *pLeader, uint8 groupMembershipIndex,
                                                   CVector offsetPos, float targetRadius)
    : CTaskComplex()
{
    m_pPedGroup = pPedGroup;
    m_pLeader = pLeader;
    m_offsetPos = offsetPos;
    m_initialOffsetPos = offsetPos;
    m_targetRadius = targetRadius;
    m_groupMembershipIndex = groupMembershipIndex;
    m_followLeader = true;
    m_usingStandingStillOffsets = true;
    if (m_pLeader)
    {
        m_pLeader->RegisterReference((CEntity **)&m_pLeader);
        m_leaderInitialPos = m_pLeader->GetPosition();
    }
    m_animsReferenced = false;
    m_leaveGroup = false;
    if (m_pLeader == (CPed *)FindPlayerPed(0))
        m_inPlayersGroup = true;
    else
        m_inPlayersGroup = false;
}

CTaskComplexGangFollower::~CTaskComplexGangFollower()
{
    if (m_pLeader)
        m_pLeader->CleanUpOldReference((CEntity **)&m_pLeader);
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
}

bool CTaskComplexGangFollower::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (m_pSubTask)
    {
        if (!m_pSubTask->MakeAbortable(pPed, iPriority, pEvent))
            return false;
    }
    pPed->m_nPedFlags.bDontAcceptIKLookAts = false;
    pPed->m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask = false;
    return true;
}

CTask *CTaskComplexGangFollower::Clone() const
{
    CTaskComplexGangFollower *pClone =
        new CTaskComplexGangFollower(m_pPedGroup, m_pLeader, m_groupMembershipIndex, m_offsetPos, m_targetRadius);
    pClone->m_followLeader = m_followLeader;
    return pClone;
}

CTask *CTaskComplexGangFollower::CreateFirstSubTask(CPed *pPed)
{
    if (!m_pLeader)
    {
        pPed->m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask = false;
        return NULL;
    }

    if (pPed->m_nPedFlags.bInVehicle)
    {
        if (pPed->m_pMyVehicle && m_pLeader->m_pMyVehicle == pPed->m_pMyVehicle)
            return new CTaskSimpleCarDrive(pPed->m_pMyVehicle, NULL, false);
        if (pPed->m_pMyVehicle)
            return new CTaskComplexLeaveCar(pPed->m_pMyVehicle, 0, 0, true, false);
    }

    if (m_followLeader &&
        pPed->GetPedIntelligence()->GetStaticCounter() <= CPedIntelligence::ms_iStaticCounterStuckCount)
    {
        CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset> *pSeekTask =
            new CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>(m_pLeader, 50000, 1000, 0.5f, 5.0f, 2.0f,
                                                                         false, true);
        CEntitySeekPosCalculatorXYOffset seekPosCalculator(m_offsetPos);
        pSeekTask->SetEntitySeekPosCalculator(seekPosCalculator);
        pSeekTask->SetMoveState(PEDMOVE_RUN);
        return pSeekTask;
    }

    return new CTaskSimpleStandStill(500, false, false, 8.0f);
}

void CTaskComplexGangFollower::CalculateOffsetPosition(CVector &outVec)
{
    bool8 leaderIsMoving = m_pLeader->GetMoveState() == PEDMOVE_WALK || m_pLeader->GetMoveState() == PEDMOVE_RUN ||
                           m_pLeader->GetMoveState() == PEDMOVE_SPRINT;
    const CVector &leaderPos = m_pLeader->GetPosition();

    if (leaderIsMoving)
    {
        CVector offset(CTaskComplexFollowLeaderInFormation::ms_offsets.GetMovingOffSet(m_groupMembershipIndex).x,
                       CTaskComplexFollowLeaderInFormation::ms_offsets.GetMovingOffSet(m_groupMembershipIndex).y, 0.0f);
        m_offsetPos.FromMultiply3X3(m_pLeader->GetMatrix(), offset);
        m_usingStandingStillOffsets = false;
    }
    else if ((leaderPos - m_leaderInitialPos).MagnitudeSqr() > ms_fLeaderIsMovingDeltaDistSqr ||
             !m_usingStandingStillOffsets)
    {
        m_leaderInitialPos = leaderPos;
        const CVector2D &offset = CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(m_groupMembershipIndex);
        m_offsetPos = CVector(offset.x, offset.y, 0.0f);
        m_usingStandingStillOffsets = true;
    }

    outVec = m_offsetPos;
}

void CTaskComplexGangFollower::SetFollowLeader(bool8 val)
{
    m_followLeader = val;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskSimpleGoToPointFine

CTaskSimpleGoToPointFine::CTaskSimpleGoToPointFine(float moveBlendRatio, CVector targetPos, float targetRadius,
                                                   CEntity *pEntity)
    : CTaskSimpleGoTo(PEDMOVE_WALK, targetPos, targetRadius)
{
    m_moveBlendRatio = moveBlendRatio;
}

CTaskSimpleGoToPointFine::~CTaskSimpleGoToPointFine()
{
}

void CTaskSimpleGoToPointFine::Finish(CPed *pPed)
{
    pPed->SetMoveState(PEDMOVE_STILL);
    pPed->SetMoveAnim();
    pPed->SetMoveState((eMoveState)m_iMoveState);
    pPed->SetMoveAnim();
}

bool CTaskSimpleGoToPointFine::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    QuitIK(pPed);
    Finish(pPed);
    return true;
}

bool CTaskSimpleGoToPointFine::ProcessPed(CPed *pPed)
{
    CVector diff = m_vTarget - pPed->GetPosition();
    diff.z = 0.0f;
    if (diff.MagnitudeSqr() <= m_fTargetRadius * m_fTargetRadius || HasCircledTarget(pPed))
    {
        QuitIK(pPed);
        Finish(pPed);
        return true;
    }

    SetBlendedMoveAnim(pPed);
    pPed->m_fDesiredHeading =
        CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(diff.x, diff.y, 0.0f, 0.0f));
    SetUpIK(pPed);
    return false;
}

float CTaskSimpleGoToPointFine::BaseRatio(eMoveState movestate)
{
    switch (movestate)
    {
    case PEDMOVE_WALK:
        return 1.0f;
    case PEDMOVE_RUN:
        return 2.0f;
    case PEDMOVE_SPRINT:
        return 3.0f;
    default:
        return 0.0f;
    }
}

void CTaskSimpleGoToPointFine::SetTargetPos(CVector targetPos)
{
    SetTarget(targetPos, CTaskSimpleGoTo::ms_fTargetRadius, false);
}

void CTaskSimpleGoToPointFine::SetMoveRatio(float moveRatio)
{
    m_moveBlendRatio = moveRatio;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexTrackEntity

CTaskComplexTrackEntity::CTaskComplexTrackEntity(CEntity *pEntity, CVector offsetPos, bool8 useSprint, int32 giveUpTime,
                                                 float nodeRouteDist, float giveUpDist, bool8 localOffset)
    : CTaskComplex()
{
    m_pEntity = pEntity;
    m_offsetPos = offsetPos;
    m_useSprint = useSprint;
    m_giveUpTime = giveUpTime;
    m_nodeRouteDist = nodeRouteDist;
    m_giveUpDist = giveUpDist;
    m_localOffset = localOffset;
    m_pEntity->RegisterReference(&m_pEntity);
    m_moveBlendRatio = -1.0f;
}

CTaskComplexTrackEntity::~CTaskComplexTrackEntity()
{
    if (m_pEntity)
        m_pEntity->CleanUpOldReference(&m_pEntity);
}

bool CTaskComplexTrackEntity::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
}

CTask *CTaskComplexTrackEntity::Clone() const
{
    int32 giveUpTime = m_timer.IsSet() ? m_timer.GetTimeLeft() : m_giveUpTime;
    CTaskComplexTrackEntity *pClone = new CTaskComplexTrackEntity(m_pEntity, m_offsetPos, m_useSprint, giveUpTime,
                                                                  m_nodeRouteDist, m_giveUpDist, m_localOffset);
    pClone->m_moveBlendRatio = m_moveBlendRatio;
    return pClone;
}

CTask *CTaskComplexTrackEntity::CreateNextSubTask(CPed *pPed)
{
    if (!m_pEntity)
        return NULL;

    if (m_pSubTask && m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_STAND_STILL)
    {
        if (m_distToTargetSq < m_nodeRouteDist * m_nodeRouteDist)
            return new CTaskSimpleGoToPointFine(m_moveBlendRatio, m_targetPos, 0.25f, NULL);
        return new CTaskComplexFollowNodeRoute(PEDMOVE_RUN, m_pEntity->GetPosition(), 0.5f, 0.2f,
                                               CTaskComplexFollowNodeRoute::ms_fFollowNodeThresholdHeightChange, false,
                                               -1, true);
    }
    return new CTaskSimpleStandStill(50, false, false, 8.0f);
}

CTask *CTaskComplexTrackEntity::CreateFirstSubTask(CPed *pPed)
{
    if (m_moveBlendRatio < 0.0f)
    {
        switch (pPed->GetMoveState())
        {
        case PEDMOVE_STILL:
            m_moveBlendRatio = 0.0f;
            break;
        case PEDMOVE_WALK:
            m_moveBlendRatio = 1.0f;
            break;
        case PEDMOVE_RUN:
            m_moveBlendRatio = 2.0f;
            break;
        default:
            m_moveBlendRatio = 3.0f;
            break;
        }
    }
    return CreateNextSubTask(pPed);
}

void CTaskComplexTrackEntity::CalcTargetPos(CPed *pPed)
{
    m_targetPos = m_pEntity->GetPosition();
    if (m_localOffset)
    {
        m_targetPos = m_targetPos + m_pEntity->GetMatrix().GetRight() * m_offsetPos.x +
                      m_pEntity->GetMatrix().GetForward() * m_offsetPos.y;
    }
    else
    {
        m_targetPos.x += m_offsetPos.x;
        m_targetPos.y += m_offsetPos.y;
    }

    if (m_pEntity->GetIsTypeVehicle() || m_pEntity->GetIsTypePed())
        m_targetPos += ((CPhysical *)m_pEntity)->m_vecMoveSpeed * CTimer::ms_fTimeStep;

    CVector diff = m_targetPos - pPed->GetPosition();
    diff.z = 0.0f;
    m_distToTargetSq = diff.MagnitudeSqr();
}

void CTaskComplexTrackEntity::CalcMoveRatio(CPed *pPed)
{
    float ratio;
    if (m_distToTargetSq < 0.2f * 0.2f)
        ratio = 0.0f;
    else if (m_distToTargetSq > 5.0f * 5.0f)
        ratio = 1.0f;
    else
    {
        float dist = CMaths::Sqrt(m_distToTargetSq);
        if (m_distToTargetSq < 1.0f)
            ratio = (dist - 0.2f) * 1.25f * 0.5f;
        else
            ratio = (dist - 1.0f) * 0.25f * 0.5f + 0.5f;
    }

    ratio = CMaths::Sqrt(ratio) * 3.0f;
    if (!m_useSprint)
        ratio = CMaths::Min(ratio, 2.0f);

    if (ratio - m_moveBlendRatio > 0.2f)
        m_moveBlendRatio = m_moveBlendRatio + 0.2f;
    else
        m_moveBlendRatio = ratio;
    m_targetBlendRatio = ratio;
}

void CTaskComplexTrackEntity::SetOffsetPos(CVector offsetPos)
{
    m_offsetPos = offsetPos;
}

float CTaskComplexTrackEntity::GetDistToTargetSq()
{
    return m_distToTargetSq;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskGangHassleVehicle

CTaskGangHassleVehicle::CTaskGangHassleVehicle(CVehicle *pVehicle, int32 posId, bool8 beAggressive, float targetRadius,
                                               float bbOffset)
    : CTaskComplex()
{
    m_pVehicle = pVehicle;
    m_posId = -1;
    m_beAggressive = beAggressive;
    m_targetRadius = targetRadius;
    m_bbOffset = bbOffset;
    m_animsReferenced = false;
    m_pDriver = NULL;
    if (m_pVehicle)
        m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
}

CTaskGangHassleVehicle::~CTaskGangHassleVehicle()
{
    if (m_pVehicle)
    {
        if (m_posId >= 0)
            m_pVehicle->SetHasslePosId(m_posId, false);
        if (m_pVehicle)
            m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
    }
    if (m_pDriver)
        m_pDriver->CleanUpOldReference((CEntity **)&m_pDriver);
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
}

CTask *CTaskGangHassleVehicle::Clone() const
{
    return new CTaskGangHassleVehicle(m_pVehicle, m_posId, m_beAggressive, m_targetRadius, m_bbOffset);
}

CTask *CTaskGangHassleVehicle::CreateNextSubTask(CPed *pPed)
{
    if (!m_pVehicle)
        return NULL;
    if (m_pSubTask && m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY)
        return NULL;

    if (m_pVehicle->m_nHealth < 250.0f)
        return new CTaskComplexSmartFleeEntity(m_pVehicle, false, 30.0f, CTaskComplexSmartFleeEntity::ms_iFleeTime,
                                               CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                                               CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);

    if (m_pSubTask && (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_GANG_HASSLE_PED ||
                       m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_TRACK_ENTITY))
        return NULL;

    return new CTaskComplexTrackEntity(m_pVehicle, m_entityOffset, true, -1, 10.0f, 40.0f, true);
}

CTask *CTaskGangHassleVehicle::CreateFirstSubTask(CPed *pPed)
{
    if (!m_pVehicle)
        return NULL;

    m_pDriver = m_pVehicle->pDriver;
    if (m_pDriver)
        m_pDriver->RegisterReference((CEntity **)&m_pDriver);

    CColModel &colModel = CModelInfo::GetModelInfo(m_pVehicle->GetModelIndex())->GetColModel();
    if (colModel.GetBoundBox().m_vecMax.x - colModel.GetBoundBox().m_vecMin.x > 4.0f)
        return NULL;
    if (colModel.GetBoundBox().m_vecMax.y - colModel.GetBoundBox().m_vecMin.y > 8.0f)
        return NULL;

    m_posId = m_pVehicle->GetSpareHasslePosId();
    if (m_posId == -1)
        return NULL;
    m_pVehicle->SetHasslePosId(m_posId, true);

    CalcTargetOffset();
    m_state = HVS_TRACKING_VEHICLE;
    pPed->DropEntityThatThisPedIsHolding(true);
    m_timer.Set(CTimer::GetTimeInMilliseconds(), CGeneral::GetRandomNumberInRange(0, 100000) + 150000);

    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        return new CTaskComplexLeaveCar(pPed->m_pMyVehicle, 0, 0, true, false);
    return CreateNextSubTask(pPed);
}

void CTaskGangHassleVehicle::CalcTargetOffset()
{
    m_entityOffset = CVector(0.0f, 0.0f, 0.0f);
    CColModel &colModel = CModelInfo::GetModelInfo(m_pVehicle->GetModelIndex())->GetColModel();
    CVector bBoxMin = colModel.GetBoundBox().m_vecMin;
    CVector bBoxMax = colModel.GetBoundBox().m_vecMax;
    CVector right(1.0f, 0.0f, 0.0f);
    CVector forward(0.0f, 1.0f, 0.0f);
    switch (m_posId)
    {
    case 0:
        m_entityOffset = right * (bBoxMin.x - m_bbOffset) + forward * (bBoxMax.y * 0.5f);
        break;
    case 1:
        m_entityOffset = right * (bBoxMax.x + m_bbOffset) + forward * (bBoxMax.y * 0.5f);
        break;
    case 2:
        m_entityOffset = right * (bBoxMin.x - m_bbOffset) + forward * (bBoxMin.y * 0.5f);
        break;
    case 3:
        m_entityOffset = right * (bBoxMax.x + m_bbOffset) + forward * (bBoxMin.y * 0.5f);
        break;
    case 4:
        m_entityOffset = forward * (bBoxMin.y - m_bbOffset);
        break;
    case 5:
        m_entityOffset = forward * (bBoxMax.y + m_bbOffset);
        break;
    }
}

float CTaskGangHassleVehicle::GetTargetHeading(CPed *pPed)
{
    CVector dir = m_pVehicle->GetMatrix().GetRight();
    switch (m_posId)
    {
    case 1:
    case 3:
        dir = -m_pVehicle->GetMatrix().GetRight();
        break;
    case 4:
        dir = m_pVehicle->GetMatrix().GetForward();
        break;
    case 5:
        dir = -m_pVehicle->GetMatrix().GetForward();
        break;
    }
    return CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f));
}

///////////////////////////////////////////////////////////////////////////////
// CTaskGangHasslePed

CTaskGangHasslePed::CTaskGangHasslePed(CPed *pPed, int32 hassleType, int32 hassleTimeMin, int32 hassleTimeMax)
    : CTaskComplex()
{
    m_pPed = pPed;
    m_hassleType = hassleType;
    m_hassleTimeMin = hassleTimeMin;
    m_hassleTimeMax = hassleTimeMax;
    m_animsReferenced = false;
    if (m_pPed)
        m_pPed->RegisterReference((CEntity **)&m_pPed);
}

CTaskGangHasslePed::~CTaskGangHasslePed()
{
    if (m_pPed)
        m_pPed->CleanUpOldReference((CEntity **)&m_pPed);
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
}

CTask *CTaskGangHasslePed::CreateNextSubTask(CPed *pPed)
{
    float targetRadius = CGeneral::GetRandomNumberInRange(3.0f, 5.0f);
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT)
        return NULL;
    return new CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>(m_pPed, 999999, 1000, targetRadius, 2.0f, 2.0f,
                                                                        false, true);
}

CTask *CTaskGangHasslePed::CreateFirstSubTask(CPed *pPed)
{
    if (!m_pPed)
        return NULL;
    float targetRadius = CGeneral::GetRandomNumberInRange(3.0f, 5.0f);
    m_timer.Set(CTimer::GetTimeInMilliseconds(), CGeneral::GetRandomNumberInRange(m_hassleTimeMin, m_hassleTimeMax));
    return new CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>(m_pPed, 999999, 1000, targetRadius, 2.0f, 2.0f,
                                                                        false, true);
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexStareAtPed

CTaskComplexStareAtPed::CTaskComplexStareAtPed(CPedGroup *pPedGroup, CPed *pPed, int32 timeout)
    : CTaskComplex()
{
    m_pPedGroup = pPedGroup;
    if (IsEntityPointerValid(pPed))
    {
        m_pPed = pPed;
        m_pPed->RegisterReference((CEntity **)&m_pPed);
    }
    else
        m_pPed = NULL;
    m_timeout = timeout;
    m_lookInitialised = false;
    m_animsReferenced = false;
}

CTaskComplexStareAtPed::~CTaskComplexStareAtPed()
{
    if (m_pPed)
        m_pPed->CleanUpOldReference((CEntity **)&m_pPed);
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
}

CTask *CTaskComplexStareAtPed::Clone() const
{
    int32 timeout = m_timer.IsSet() ? m_timer.GetTimeLeft() : m_timeout;
    return new CTaskComplexStareAtPed(m_pPedGroup, m_pPed, timeout);
}

CTask *CTaskComplexStareAtPed::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_TURN_TO_FACE_ENTITY)
    {
        int32 standTime = CGeneral::GetRandomNumberInRange(500, 1500);
        return new CTaskSimpleStandStill(standTime, false, false, 8.0f);
    }
    return new CTaskComplexTurnToFaceEntityOrCoord(m_pPed, CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                                   CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
}

CTask *CTaskComplexStareAtPed::CreateFirstSubTask(CPed *pPed)
{
    m_timer.Set(CTimer::GetTimeInMilliseconds(), m_timeout);
    int32 standTime = CGeneral::GetRandomNumberInRange(500, 1500);
    return new CTaskSimpleStandStill(standTime, false, false, 8.0f);
}

///////////////////////////////////////////////////////////////////////////////
// CTaskSimpleDoHandSignal

CTaskSimpleDoHandSignal::CTaskSimpleDoHandSignal()
    : CTaskSimple()
{
    m_initialised = false;
}

CTaskSimpleDoHandSignal::~CTaskSimpleDoHandSignal()
{
}

CTask *CTaskSimpleDoHandSignal::Clone() const
{
    CTaskSimpleDoHandSignal *pClone = new CTaskSimpleDoHandSignal();
    pClone->m_initialised = m_initialised;
    return pClone;
}

bool CTaskSimpleDoHandSignal::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    return true;
}

bool CTaskSimpleDoHandSignal::ProcessPed(CPed *pPed)
{
    if (!pPed->GetIsOnScreen())
        return true;

    CTask *pTask = pPed->GetPedIntelligence()->GetTaskManager()->GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM);
    if (m_initialised)
    {
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM)
            return false;
        return true;
    }

    if (!pTask)
    {
        pPed->GetPedIntelligence()->GetTaskManager()->SetTaskSecondary(
            new CTaskComplexPlayHandSignalAnim((AnimationId)-1, 4.0f), TASK_SECONDARY_PARTIAL_ANIM);
        m_initialised = true;
        return false;
    }
    if (pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM)
        return true;
    pTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL);
    return false;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexSignalAtPed

CTaskComplexSignalAtPed::CTaskComplexSignalAtPed(CPed *pPed, int32 initialPause, bool8 playAnimAtEnd)
    : CTaskComplex()
{
    m_pPed = pPed;
    m_initialPause = 0;
    m_playAnimAtEnd = playAnimAtEnd;
    m_animsReferenced = false;
    if (m_pPed)
        m_pPed->RegisterReference((CEntity **)&m_pPed);
}

CTaskComplexSignalAtPed::~CTaskComplexSignalAtPed()
{
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
    if (m_pPed)
        m_pPed->CleanUpOldReference((CEntity **)&m_pPed);
}

CTask *CTaskComplexSignalAtPed::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_TURN_TO_FACE_ENTITY)
    {
        int32 pause = m_initialPause;
        if (pause == -1)
            pause = CGeneral::GetRandomNumberInRange(0, 2000);
        return new CTaskSimpleStandStill(pause, false, false, 8.0f);
    }
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_STAND_STILL)
        return new CTaskSimpleDoHandSignal();
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_DO_HAND_SIGNAL && m_animsReferenced && m_playAnimAtEnd)
        return new CTaskSimpleRunAnim(
            ANIM_GANG_PED, (AnimationId)(ANIM_GANG_TALK_A + CGeneral::GetRandomNumberInRange(0, 8)), 4.0f, false);
    return NULL;
}

CTask *CTaskComplexSignalAtPed::CreateFirstSubTask(CPed *pPed)
{
    if (!m_pPed)
        return NULL;
    if (!CTaskComplexGangLeader::ShouldLoadGangAnims())
        return NULL;

    pPed->StopPlayingHandSignal();
    // 5: the head's bone tag
    g_ikChainMan.LookAt("TaskSignalAtPed", pPed, m_pPed, 5000, 5, NULL, true, 0.15f, 500, 3, false);
    return new CTaskComplexTurnToFaceEntityOrCoord(m_pPed, CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                                   CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
}

CTask *CTaskComplexSignalAtPed::ControlSubTask(CPed *pPed)
{
    if (!m_animsReferenced)
    {
        if (CTaskComplexGangLeader::ShouldLoadGangAnims())
        {
            int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
            // FAKEMATCH (#432): the original compares the flag with 1 (cmp #1), as if it weren't a bool (as in InteriorGroup)
            if (*(uint8 *)&CAnimManager::GetAnimationBlock(index)->m_loaded == 1)
            {
                CAnimManager::AddAnimBlockRef(index);
                m_animsReferenced = true;
            }
            else
                CStreaming::RequestModel(index + RESOURCE_ID_IFP, STREAMING_KEEP_IN_MEMORY);
        }
    }
    else if (!CTaskComplexGangLeader::ShouldLoadGangAnims())
    {
        CAnimManager::RemoveAnimBlockRef(CAnimManager::GetAnimationBlockIndex("gangs"));
        m_animsReferenced = false;
    }

    if (m_pPed)
    {
        CVector dir = m_pPed->GetPosition() - pPed->GetPosition();
        pPed->SetDesiredHeading(
            CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f)));
    }
    return m_pSubTask;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskGoToVehicleAndLean

CTaskGoToVehicleAndLean::CTaskGoToVehicleAndLean(CVehicle *pVehicle, int32 time)
    : CTaskComplex()
{
    m_pVehicle = pVehicle;
    m_time = time;
    m_animsReferenced = false;
    if (m_pVehicle)
        m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
}

CTaskGoToVehicleAndLean::~CTaskGoToVehicleAndLean()
{
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
    if (m_pVehicle)
        m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
}

bool CTaskGoToVehicleAndLean::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    bool8 aborted = m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    if (iPriority == ABORT_PRIORITY_IMMEDIATE || aborted)
    {
        DoTidyUp(pPed);
        return true;
    }
    return false;
}

void CTaskGoToVehicleAndLean::DoTidyUp(CPed *pPed)
{
    if (m_pVehicle)
        m_pVehicle->m_nVehicleFlags.bHasGangLeaningOn = false;
    if (m_pSubTask)
        m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_IMMEDIATE, NULL);
}

CTask *CTaskGoToVehicleAndLean::CreateFirstSubTask(CPed *pPed)
{
    if (!m_pVehicle || m_pVehicle->m_nVehicleFlags.bHasGangLeaningOn)
    {
        DoTidyUp(pPed);
        return NULL;
    }
    m_pVehicle->m_nVehicleFlags.bHasGangLeaningOn = true;
    m_targetPos = CalcTargetPos(pPed);
    if ((m_targetPos - pPed->GetPosition()).MagnitudeSqr() < 1.0f)
        return NULL;
    return new CTaskComplexGoToPointAndStandStill(PEDMOVE_WALK, m_targetPos, 0.05f, 2.0f, false, true);
}

///////////////////////////////////////////////////////////////////////////////
// CTaskLeanOnVehicle

CTaskLeanOnVehicle::CTaskLeanOnVehicle(CEntity *pEntity, int32 duration, bool8 doInstantly)
    : CTaskSimple()
{
    m_pEntity = pEntity;
    m_duration = duration;
    m_doInstantly = doInstantly;
    m_pAnim = NULL;
    m_prevAnimId = (AnimationId)-1;
    m_taskFinished = false;
    m_taskAborting = false;
    m_taskAborted = false;
    if (m_pEntity)
        m_pEntity->RegisterReference(&m_pEntity);
}

CTaskLeanOnVehicle::~CTaskLeanOnVehicle()
{
    if (m_pEntity)
        m_pEntity->CleanUpOldReference(&m_pEntity);
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

CTask *CTaskLeanOnVehicle::Clone() const
{
    return new CTaskLeanOnVehicle(m_pEntity, m_duration, m_doInstantly);
}

bool CTaskLeanOnVehicle::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-1000.0f);
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        m_taskAborted = true;
        pPed->m_pNOCollisionVehicle = NULL;
        return true;
    }
    m_taskAborting = true;
    return false;
}

void CTaskLeanOnVehicle::FinishAnimCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskLeanOnVehicle *pTask = (CTaskLeanOnVehicle *)pData;
    pTask->m_prevAnimId = (AnimationId)pAnim->GetAnimId();
    if (pTask->m_prevAnimId == ANIM_GANG_CARLEAN_OUT)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    if (pTask->m_taskAborting && pTask->m_prevAnimId == ANIM_GANG_CARLEAN_IN)
    {
        pAnim->SetBlendDelta(-1000.0f);
        pTask->m_taskFinished = true;
    }
    pTask->m_pAnim = NULL;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexPassObject

CTaskComplexPassObject::CTaskComplexPassObject(CPed *pPed, bool8 isPasser)
    : CTaskComplex()
{
    m_pPed = pPed;
    m_isPasser = isPasser;
    if (m_pPed)
        m_pPed->RegisterReference((CEntity **)&m_pPed);
}

CTaskComplexPassObject::~CTaskComplexPassObject()
{
    if (m_pPed)
        m_pPed->CleanUpOldReference((CEntity **)&m_pPed);
}

bool CTaskComplexPassObject::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    AbortIK(pPed);
    return true;
}

void CTaskComplexPassObject::AbortIK(CPed *pPed)
{
    if (g_ikChainMan.IsArmPointing(0, pPed))
        g_ikChainMan.AbortPointArm(0, pPed, 500);
}

CTask *CTaskComplexPassObject::CreateNextSubTask(CPed *pPed)
{
    if (m_pPed && m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_TURN_TO_FACE_ENTITY)
    {
        g_ikChainMan.PointArm("CTaskComplexPassObject", 0, pPed, NULL, -1, (RwV3d *)&m_targetPos, 0.25f, 250, 30.0f);
        return new CTaskSimpleStandStill(999999, false, false, 8.0f);
    }
    AbortIK(pPed);
    return NULL;
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexGangJoinRespond

CTaskComplexGangJoinRespond::CTaskComplexGangJoinRespond(bool8 response)
    : CTaskComplex()
{
    m_response = response;
    m_animsReferenced = false;
}

CTaskComplexGangJoinRespond::~CTaskComplexGangJoinRespond()
{
    if (m_animsReferenced)
    {
        int32 index = CAnimManager::GetAnimationBlockIndex("gangs");
        CAnimManager::RemoveAnimBlockRef(index);
        m_animsReferenced = false;
    }
}

bool CTaskComplexGangJoinRespond::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    return true;
}

CTask *CTaskComplexGangJoinRespond::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_ANIM)
        return NULL;
    if (m_animsReferenced)
    {
        // FAKEMATCH (#601): the DWARF has no local here; computing the anim before the new puts the select before operator new
        AnimationId animId = m_response == true ? ANIM_GANG_JOIN_YES : ANIM_GANG_JOIN_NO;
        return new CTaskSimpleRunAnim(ANIM_GANG_PED, animId, 4.0f, false);
    }
    if (m_attempts++ > 9)
        return NULL;
    return new CTaskSimpleStandStill(250, false, false, 8.0f);
}

CTask *CTaskComplexGangJoinRespond::CreateFirstSubTask(CPed *pPed)
{
    m_attempts = 0;
    return new CTaskComplexTurnToFaceEntityOrCoord(FindPlayerPed(0),
                                                   CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                                   CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
}

///////////////////////////////////////////////////////////////////////////////
// CTaskComplexProstituteSolicit

CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed *pPunterPed)
    : CTaskComplex()
{
    m_pPunterPed = pPunterPed;
    m_iLastTimeCarMoving = 0;
    m_iNextTimeToScanForPeds = 0;
    m_iSecondsCounter = 0;
    m_iShaggingFreq = ms_iShagFreqSlow;
    m_iShagTimeLeft = 0;
    m_bWaitingToStopInSecludedSpot = false;
    m_bHavingSex = false;
    m_bHadEnough = false;
    m_bPedsNearby = false;
    m_bPedsReallyNear = false;
    m_bCopNearby = false;
    m_bFirstTime = true;
    m_bWaitAfterEnteringCar = true;
    m_bSexCamModeEnabled = false;
    m_bDoSexAudio = true;
    m_bAgreedToSex = false;
    m_bNoMoreHealth = false;
    m_bHavePrintedSecludedMessage = false;
    m_pPunterPed->RegisterReference((CEntity **)&m_pPunterPed);
}

CTaskComplexProstituteSolicit::~CTaskComplexProstituteSolicit()
{
    CPlayerPed *pPlayer = FindPlayerPed(-1);
    if (pPlayer)
    {
        CPlayerPedData *pPlayerData = pPlayer->GetPlayerData();
        if (pPlayerData->m_pCurrentProstitutePed)
        {
            pPlayerData->m_pCurrentProstitutePed->CleanUpOldReference(
                (CEntity **)&pPlayerData->m_pCurrentProstitutePed);
            pPlayerData->m_pCurrentProstitutePed = NULL;
        }
    }
    if (m_bSexCamModeEnabled)
        m_bSexCamModeEnabled = false;
}

bool CTaskComplexProstituteSolicit::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    bool result = m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    if (result == true)
        m_bSexCamModeEnabled = false;
    return result;
}

void CTaskComplexProstituteSolicit::GetRidOfPlayerProstitute()
{
    CPed *pProstitute = FindPlayerPed(-1)->GetPlayerData()->m_pCurrentProstitutePed;
    if (pProstitute)
    {
        CTaskComplexProstituteSolicit *pTask =
            (CTaskComplexProstituteSolicit *)pProstitute->GetPedIntelligence()->FindTaskByType(
                CTaskTypes::TASK_COMPLEX_PROSTITUTE_SOLICIT);
        if (pTask)
            pTask->SetHadEnough();
    }
}

CTask *CTaskComplexProstituteSolicit::CreateFirstSubTask(CPed *pPed)
{
    if (IsTaskValid(pPed, m_pPunterPed) == true)
    {
        m_InitialVehiclePos = m_pPunterPed->m_pMyVehicle->GetPosition();
        m_pPunterPed->GetPlayerData()->m_pCurrentProstitutePed = pPed;
        {
            CPlayerPed *pPlayerPed = FindPlayerPed(-1);
            CPlayerPedData *pPlayerData = pPlayerPed->GetPlayerData();
            pPlayerData->m_pCurrentProstitutePed->RegisterReference((CEntity **)&pPlayerData->m_pCurrentProstitutePed);
        }
        if (m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged != pPed)
        {
            if (m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged)
                m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged->CleanUpOldReference(
                    (CEntity **)&m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged);
            m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged = pPed;
            m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged->RegisterReference(
                (CEntity **)&m_pPunterPed->GetPlayerData()->m_pLastProstituteShagged);
        }
        return CreateSubTask(CTaskTypes::TASK_COMPLEX_SEEK_ENTITY, pPed);
    }
    m_bHadEnough = true;
    return NULL;
}
