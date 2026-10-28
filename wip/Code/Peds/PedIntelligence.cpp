// WIP (chunk #159): 66 of the unit's 172 functions drafted and matching, in source order. Not drafted yet:
// CPedStuckChecker::TestPedStuck, CEntityScanner::ScanForEntitiesInRange, the rest of CAttractorScanner, the four
// potential-collision scanners, CPedAcquaintanceScanner, CSexyPedScanner, CNearbyFireScanner, CDecision::Add/From/
// MakeDecision, CDecisionMakerTypes::RemoveDecisionMaker/CopyDecisionMaker/FlushDecisionMakerEventResponse/
// AddEventResponse, CDecisionMakerTypesFileLoader, CMentalState::Process, CCollisionEventScanner,
// CEventScanner::ScanForEvents(Now), CPedIntelligence's constructor/destructor, ProcessStaticCounter,
// TestForStealthKill, LookAtInterestingEntities, SortAndStaggerAllPedsEventScannerTimers, CInterestingEvents, the
// static data (only the LIGHT_AI_* globals are here) and the event classes' vtables.
// Drafted but not matching:
// - CPedScanner::ScanForPedsInRange, CObjectScanner::ScanForObjectsInRange, CVehicleScanner::ScanForVehiclesInRange:
//   only the tail call's encoding (b.w to an external symbol); they should match once ScanForEntitiesInRange is here.
// - CAttractorScanner::Clear (and CEventScanner::Clear, FlushIntelligence that inline it): the original stores 25.0f
//   into most of m_minDistanceSquared and ms_fSearchDistance squared into [4] and [7]; source shape unknown.
// - IsFriendlyWith (and AreFriends): branch layout of the pedtype test only.
// - FindRespectedFriendInInformRange: loop condition shape (the original rechecks i < 16 at the back edge).
// - FlushImmediately: the non-object hold-task path shares the objCreatedBy = -1 block in the original.
// - ProcessAfterPreRender: stack slot of newOffsetPos and the RwV3d copy into fxMat.pos.
// - CDecisionMakerTypes::HasResponse (same size): the loop's exit test.
#include "PedIntelligence.h"
#include "Ped.h"
#include "PedAttractor.h"
#include "PedGroup.h"
#include "PedTaskRecord.h"
#include "PedType.h"
#include <strings.h>
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendHierarchy.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Core/General.h"
#include "../Core/LoadMonitor.h"
#include "../Effects/fxSystem.h"
#include "../RwStuff/handy.h"
#include "../../RWMBR/SDK/plugin/hanim/rphanim.h"
#include "../Core/Pools.h"
#include "../Core/player.h"
#include "../Objects/Object.h"
#include "../Event/Events.h"
#include "../Task/Task.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskBasic.h"
#include "../Task/PlayerRelationships.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskPlayer.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskTypes.h"
#include "../Vehicles/Bike.h"

float LIGHT_AI_LEVEL_MAX = 0.3f;
float LIGHT_AI_SCALE_RANGE = 30.0f;
float LIGHT_AI_SCALE_RANGE2 = 50.0f;
float LIGHT_AI_SCALE_MIN = 0.5f;
float LIGHT_AI_SCALE_MIN_SEEN = 2.0f;
float LIGHT_AI_SCALE_THRESHOLD_DIST = 1.0f;
float STEALTH_KILL_RANGE = 2.5f;

void CEntityScanner::Clear()
{
    for (int i = 0; i < 16; i++)
    {
        if (m_entities[i])
        {
            m_entities[i]->CleanUpOldReference(&m_entities[i]);
            m_entities[i] = NULL;
        }
    }

    if (m_pClosestEntity)
    {
        m_pClosestEntity->CleanUpOldReference(&m_pClosestEntity);
        m_pClosestEntity = NULL;
    }
}

void CVehicleScanner::ScanForVehiclesInRange(const CPed &ped)
{
    if (ped.IsAlive() == true)
    {
        if (ped.m_pMyVehicle && ped.m_nPedFlags.bInVehicle)
        {
            if (ped.GetCharCreatedBy() == MISSION_CHAR)
            {
                CEntityScanner::ScanForEntitiesInRange(0, ped);

                if (m_pClosestEntity)
                    m_pClosestEntity->CleanUpOldReference(&m_pClosestEntity);
                m_pClosestEntity = ped.m_pMyVehicle;
                if (m_pClosestEntity)
                    m_pClosestEntity->RegisterReference(&m_pClosestEntity);
            }
        }
        else
        {
            CEntityScanner::ScanForEntitiesInRange(0, ped);
        }
    }
}

CVehicle *CVehicleScanner::GetClosestVehicleInRange() const
{
    return (CVehicle *)GetClosestEntity();
}

void CPedScanner::ScanForPedsInRange(const CPed &ped)
{
    if (ped.IsAlive() == true)
    {
        CEntityScanner::ScanForEntitiesInRange(1, ped);
    }
}

CPed *CPedScanner::GetClosestPedInRange() const
{
    return (CPed *)GetClosestEntity();
}

void CObjectScanner::ScanForObjectsInRange(const CPed &ped)
{
    if (ped.m_pMyVehicle && ped.m_nPedFlags.bInVehicle)
        return;

    if (ped.IsAlive() == true)
    {
        CEntityScanner::ScanForEntitiesInRange(2, ped);
    }
}

CObject *CObjectScanner::GetClosestObjectInRange() const
{
    return (CObject *)GetClosestEntity();
}

void CAttractorScanner::Clear()
{
    for (int i = 0; i < 10; i++)
    {
        m_entities[i] = NULL;
        m_effects[i] = NULL;
        m_minDistanceSquared[i] = CPedAttractorManager::ms_fSearchDistance * CPedAttractorManager::ms_fSearchDistance;
    }
}

CDecision::CDecision()
{
    SetDefault();
}

void CDecision::SetDefault()
{
    for (int i = 0; i < 6; i++)
    {
        m_tasks[i] = (CTaskTypes::eTaskType)-1;

        int j;
        for (j = 0; j < 4; j++)
            m_probs[i][j] = 0;

        for (j = 0; j < 2; j++)
            m_bools[i][j] = false;
    }
}

void CDecision::Set(int *pTasks, float (*probs)[4], int (*bools)[2], float (*facialProbs)[6])
{
    for (int i = 0; i < 6; i++)
    {
        m_tasks[i] = (CTaskTypes::eTaskType)pTasks[i];

        uint32 fSum = 0;
        int j;
        for (j = 0; j < 4; j++)
            fSum += (uint32)probs[i][j];
        fSum = fSum / 255 + 1;

        for (j = 0; j < 4; j++)
            m_probs[i][j] = (uint8)(probs[i][j] / fSum);

        for (j = 0; j < 2; j++)
            m_bools[i][j] = bools[i][j];
    }
}

bool CDecision::HasResponse() const
{
    bool bHasResponse = false;
    for (int i = 0; i < 6; i++)
    {
        if (m_tasks[i] != CTaskTypes::TASK_NONE)
        {
            bHasResponse = true;
            break;
        }
    }
    return bHasResponse;
}

void CDecisionSimple::SetDefault()
{
    int tasks[6];
    uint8 probs[6];
    for (int i = 0; i < 6; i++)
    {
        tasks[i] = CTaskTypes::TASK_NONE;
        probs[i] = 0;
    }
    probs[0] = 1;
    Set(tasks, probs, 6);
}

void CDecisionSimple::Set(int *pTasks, uint8 *pProbs, const int iSize)
{
    m_iSize = iSize;

    float fSum = 0.0f;
    int i;
    for (i = 0; i < m_iSize; i++)
    {
        m_tasks[i] = (CTaskTypes::eTaskType)pTasks[i];
        fSum += pProbs[i];
        m_probs[i] = fSum;
    }

    for (i = 0; i < m_iSize; i++)
        m_probs[i] *= 1.0f / fSum;
}

void CDecisionSimple::MakeDecision(const int iTaskTypeToSeek, int16 &iTaskType, int &index) const
{
    iTaskType = CTaskTypes::TASK_NONE;
    index = -1;

    if (iTaskTypeToSeek != -1)
    {
        for (int i = 0; i < m_iSize; i++)
        {
            if (m_tasks[i] == iTaskTypeToSeek)
            {
                iTaskType = iTaskTypeToSeek;
                index = i;
                break;
            }
        }
    }

    if (iTaskType == CTaskTypes::TASK_NONE)
    {
        const float fRandom = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
        for (int i = 0; i < m_iSize; i++)
        {
            if (fRandom <= m_probs[i])
            {
                iTaskType = m_tasks[i];
                index = i;
                break;
            }
        }
    }
}

void CDecisionMakerTypes::LoadEventIndices()
{
    LoadEventIndices(m_eventIndices, "PedEvent.txt");
}

void CDecisionMakerTypes::MakeDecision(const CPed &ped, const int iEventType, const int iEventSourceType,
                                       const bool bInVehicle, const int iTaskToAvoid1, const int iTaskToAvoid2,
                                       const int iTaskToAvoid3, const int iTaskToSeek,
                                       const bool bUseInGroupDecisionMaker, int16 &iTaskType,
                                       int16 &iFacialTaskType) const
{
    int iDecisionMakerType = bUseInGroupDecisionMaker ? ped.GetPedIntelligence()->m_iDecisionMakerTypeInGroup
                                                      : ped.GetPedIntelligence()->GetPedDecisionMakerType();

    const int index = m_eventIndices[iEventType];

    iTaskType = CTaskTypes::TASK_NONE;
    iFacialTaskType = -1;

    if (iDecisionMakerType == -2)
    {
        const CDecisionMaker &decisionMaker = m_defaultPlayerPedDecisionMaker;
        decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                   iTaskToSeek, iTaskType, iFacialTaskType);
    }
    else if (iDecisionMakerType == -1)
    {
        if (ped.GetCharCreatedBy() == MISSION_CHAR)
        {
            const CDecisionMaker &decisionMaker = m_defaultMissionPedDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTaskType, iFacialTaskType);
        }
        else
        {
            const CDecisionMaker &decisionMaker = m_defaultRandomPedDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTaskType, iFacialTaskType);
        }
    }
    else
    {
        m_decisionMakers[iDecisionMakerType].MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1,
                                                          iTaskToAvoid2, iTaskToAvoid3, iTaskToSeek, iTaskType,
                                                          iFacialTaskType);
    }
}

int CDecisionMakerTypes::MakeDecision(const CPedGroup &pedGroup, const int iEventType, const int iEventSourceType,
                                      const bool bInVehicle, const int iTaskToAvoid1, const int iTaskToAvoid2,
                                      const int iTaskToAvoid3, const int iTaskToSeek) const
{
    const int iDecisionMakerType = pedGroup.m_intelligence.GetGroupDecisionMakerType();
    const int index = m_eventIndices[iEventType];

    int16 iTask = CTaskTypes::TASK_NONE;
    int16 iFacialTask = -1;

    if (iDecisionMakerType == -1)
    {
        if (pedGroup.GetGroupCreatedBy() == 1)
        {
            const CDecisionMaker &decisionMaker = m_defaultMissionPedGroupDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTask, iFacialTask);
        }
        else
        {
            const CDecisionMaker &decisionMaker = m_defaultRandomPedGroupDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTask, iFacialTask);
        }
    }
    else
    {
        m_decisionMakers[iDecisionMakerType].MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1,
                                                          iTaskToAvoid2, iTaskToAvoid3, iTaskToSeek, iTask,
                                                          iFacialTask);
    }

    return iTask;
}

bool CDecisionMakerTypes::HasResponse(const CPed &ped, const int *pEventTypes, const int iNoOfEventTypes) const
{
    bool bHasResponse = false;
    const int iDecisionMakerType = ped.GetPedIntelligence()->GetPedDecisionMakerType();
    for (int i = 0; i < iNoOfEventTypes && !bHasResponse; i++)
    {
        const int iEventType = pEventTypes[i];
        const int index = m_eventIndices[iEventType];
        if (iDecisionMakerType == -2)
            bHasResponse = m_defaultPlayerPedDecisionMaker.HasResponse(index);
        else if (iDecisionMakerType == -1)
        {
            if (ped.GetCharCreatedBy() == MISSION_CHAR)
                bHasResponse = m_defaultMissionPedDecisionMaker.HasResponse(index);
            else
                bHasResponse = m_defaultRandomPedDecisionMaker.HasResponse(index);
        }
        else
        {
            const CDecisionMaker &decisionMaker = m_decisionMakers[iDecisionMakerType];
            bHasResponse = decisionMaker.HasResponse(index);
        }
    }
    return bHasResponse;
}

int CDecisionMakerTypes::AddDecisionMaker(const CDecisionMaker &decisionMaker, const uint8 iType,
                                          const Bool8 bDecisionMakerForMission, int indexToReplace)
{
    int iDecisionMakerID = -1;
    int i;
    int StartIndex;
    int EndIndex;
    if (bDecisionMakerForMission)
    {
        StartIndex = 15;
        EndIndex = 20;
    }
    else
    {
        StartIndex = 0;
        EndIndex = 15;
    }

    for (i = StartIndex; i < EndIndex; i++)
    {
        if ((m_bIsActive[i] == false && indexToReplace == -1) || (indexToReplace > 0 && indexToReplace == i))
        {
            iDecisionMakerID = i;
            m_bIsActive[iDecisionMakerID] = true;
            m_types[iDecisionMakerID] = iType;
            m_decisionMakers[iDecisionMakerID] = decisionMaker;
            m_iNoOfDecisionMakers++;
            break;
        }
    }

    return iDecisionMakerID;
}

void CEventScanner::Clear()
{
    m_attractorScanner.Clear();
}

void CPedIntelligence::SetPedDecisionMakerType(const int iType)
{
    if (m_iDecisionMakerType == 0)
    {
        m_iDecisionMakerTypeInGroup = iType;
    }
    else
    {
        if (iType == 0)
            m_iDecisionMakerTypeInGroup = m_iDecisionMakerType;
        m_iDecisionMakerType = iType;
    }

    if (m_iDecisionMakerType == 7)
        SetInformRespectedFriends(5.0f, 15);
}

void CPedIntelligence::SetPedDecisionMakerTypeInGroup(const int iType)
{
    m_iDecisionMakerTypeInGroup = iType;
}

void CPedIntelligence::RestorePedDecisionMakerType()
{
    if (m_iDecisionMakerType == 0)
        m_iDecisionMakerType = m_iDecisionMakerTypeInGroup;
}

void CPedIntelligence::SetHearingRange(const float fRange)
{
    m_fHearingRange = fRange;
}

void CPedIntelligence::SetSeeingRange(const float fRange)
{
    m_fSeeingRange = fRange;
}

bool CPedIntelligence::IsInHearingRange(const CVector &vTarget) const
{
    const CVector vDiff = vTarget - m_pPed->GetPosition();
    return vDiff.MagnitudeSqr() < m_fHearingRange * m_fHearingRange;
}

bool CPedIntelligence::IsInSeeingRange(const CVector &vTarget) const
{
    const CVector vDiff = vTarget - m_pPed->GetPosition();
    if (vDiff.MagnitudeSqr() < m_fSeeingRange * m_fSeeingRange)
        return DotProduct(vDiff, m_pPed->GetMatrix().GetForward()) > 0.0f;
    return false;
}

bool CPedIntelligence::IsInSeeingRange(CEntity *entity) const
{
    CVector vTarget = entity->GetPosition();
    CVector vDiff;
    vDiff.FromSubtract(vTarget, m_pPed->GetPosition());
    const float r2 = entity->GetBoundRadius();
    if (vDiff.MagnitudeSqr() - r2 * r2 > m_fSeeingRange * m_fSeeingRange)
        return false;

    vTarget += m_pPed->GetMatrix().GetForward() * r2;
    vDiff.FromSubtract(vTarget, m_pPed->GetPosition());
    return DotProduct(vDiff, m_pPed->GetMatrix().GetForward()) > 0.0f;
}

bool CPedIntelligence::FindRespectedFriendInInformRange()
{
    bool bFoundFriendInRange = false;
    const int32 nRespected = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_RESPECT);
    int i = 0;
    const int N = 16;
    CEntity **ppNearbyPeds = GetNearbyPeds();
    while (!bFoundFriendInRange && i < N && i < m_iMaxNumFriendsToInform)
    {
        CPed *pNextPed = (CPed *)ppNearbyPeds[i++];
        if (pNextPed && (CPedType::GetPedFlag(pNextPed->GetPedType()) & nRespected))
        {
            CVector vDiff;
            vDiff.FromSubtract(m_pPed->GetPosition(), pNextPed->GetPosition());
            const float f2 = vDiff.MagnitudeSqr();
            if (f2 < m_fMaxInformFriendDistance * m_fMaxInformFriendDistance)
                bFoundFriendInRange = true;
        }
    }
    return bFoundFriendInRange;
}

float CPedIntelligence::CanSeeEntityWithLights(const CEntity *pTargetEnt, bool bHasSeenEnt) const
{
    if (!pTargetEnt->GetIsTypePed() || !((CPed *)pTargetEnt)->IsPlayer())
        return LIGHT_AI_LEVEL_MAX;

    float fLightLevel = ((CPhysical *)pTargetEnt)->GetLightingTotal();
    if (fLightLevel > LIGHT_AI_LEVEL_MAX)
        return LIGHT_AI_LEVEL_MAX;

    float fDist = (pTargetEnt->GetPosition() - m_pPed->GetPosition()).Magnitude() - 0.7f;

    fLightLevel = fLightLevel * fLightLevel - LIGHT_AI_LEVEL_MAX * LIGHT_AI_LEVEL_MAX * (fDist / LIGHT_AI_SCALE_RANGE);
    if (fLightLevel > 0.0f)
        return fLightLevel;

    fLightLevel = fLightLevel * fLightLevel - LIGHT_AI_LEVEL_MAX * LIGHT_AI_LEVEL_MAX * (fDist / LIGHT_AI_SCALE_RANGE2);
    if (fLightLevel > 0.0f)
        return -fLightLevel;

    return 0.0f;
}

bool CPedIntelligence::IsRespondingToEvent(const int iEventType) const
{
    return m_eventHandler.IsRespondingToEvent(iEventType);
}

void CPedIntelligence::AddTaskPhysResponse(CTask *pTask, const bool bForce)
{
    m_taskManager.SetTask(pTask, TASK_PRIMARY_PHYSICAL_RESPONSE, bForce);
}

void CPedIntelligence::AddTaskEventResponseTemp(CTask *pTask, const bool bForce)
{
    m_taskManager.SetTask(pTask, TASK_PRIMARY_EVENT_RESPONSE_TEMP, bForce);
}

void CPedIntelligence::AddTaskEventResponseNonTemp(CTask *pTask, const bool bForce)
{
    m_taskManager.SetTask(pTask, TASK_PRIMARY_EVENT_RESPONSE_NONTEMP, bForce);
}

void CPedIntelligence::AddTaskPrimaryMaybeInGroup(CTask *pTask, const bool bAcceptWhenDead)
{
    CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(m_pPed);
    if (!m_pPed->IsPlayer() && pPedGroup)
    {
        pPedGroup->GetGroupIntelligence()->SetScriptCommandTask(m_pPed, *pTask);
        delete pTask;
    }
    else
    {
        CEventScriptCommand event(TASK_PRIMARY_PRIMARY, pTask, bAcceptWhenDead);
        AddEvent(event, false);
    }
}

CTask *CPedIntelligence::FindTaskByType(const int iType) const
{
    CTask *pTask = FindTaskDefaultByType(iType);
    if (!pTask)
        pTask = FindTaskPrimaryByType(iType);
    if (!pTask)
        pTask = FindTaskEventResponseByType(iType);
    return pTask;
}

CTaskSimpleFight *CPedIntelligence::GetTaskFighting() const
{
    CTaskSimpleFight *pTask = NULL;
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_FIGHT)
        pTask = (CTaskSimpleFight *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK);
    return pTask;
}

CTaskSimpleUseGun *CPedIntelligence::GetTaskUseGun() const
{
    CTaskSimpleUseGun *pTask = NULL;
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_USE_GUN)
        pTask = (CTaskSimpleUseGun *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK);
    return pTask;
}

CTaskSimpleThrowProjectile *CPedIntelligence::GetTaskThrow() const
{
    CTaskSimpleThrowProjectile *pTask = NULL;
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_THROW)
        pTask = (CTaskSimpleThrowProjectile *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK);
    return pTask;
}

CTaskSimpleHoldEntity *CPedIntelligence::GetTaskHold(const bool bOnlyReturnSecondaryTask) const
{
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM)->GetTaskType() ==
            CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
        return (CTaskSimpleHoldEntity *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM);
    if (!bOnlyReturnSecondaryTask)
    {
        CTask *pTask = m_taskManager.GetSimplestActiveTask();
        if (pTask && (pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_PICKUP_ENTITY ||
                      pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_PUTDOWN_ENTITY))
            return (CTaskSimpleHoldEntity *)pTask;
    }
    return NULL;
}

CTaskSimpleSwim *CPedIntelligence::GetTaskSwim() const
{
    CTask *pTask = m_taskManager.GetSimplestActiveTask();
    if (!pTask || pTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_SWIM)
        pTask = NULL;
    return (CTaskSimpleSwim *)pTask;
}

CTaskSimpleDuck *CPedIntelligence::GetTaskDuck(bool bSecondaryVersionOnly) const
{
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_DUCK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_DUCK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_DUCK)
        return (CTaskSimpleDuck *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_DUCK);
    if (!bSecondaryVersionOnly)
    {
        CTask *pTask = m_taskManager.GetSimplestActiveTask();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_DUCK)
            return (CTaskSimpleDuck *)pTask;
    }
    return NULL;
}

CTaskSimpleJetPack *CPedIntelligence::GetTaskJetPack() const
{
    if (m_pPed->IsPlayer() == true)
    {
        CTask *pTask = m_taskManager.GetSimplestActiveTask();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_JETPACK)
            return (CTaskSimpleJetPack *)pTask;
    }
    return NULL;
}

CTaskSimpleInAir *CPedIntelligence::GetTaskInAir() const
{
    CTask *pTask = m_taskManager.GetSimplestActiveTask();
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_IN_AIR)
        return (CTaskSimpleInAir *)pTask;
    return NULL;
}

CTaskSimpleClimb *CPedIntelligence::GetTaskClimb() const
{
    CTask *pTask = m_taskManager.GetSimplestActiveTask();
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_CLIMB)
        return (CTaskSimpleClimb *)pTask;
    return NULL;
}

bool CPedIntelligence::GetUsingParachute() const
{
    if (m_pPed->GetWeapon()->GetWeaponType() == WEAPONTYPE_PARACHUTE && !m_pPed->GetIsStanding() &&
        !m_pPed->m_nPhysicalFlags.bIsInWater)
    {
        for (CAnimBlendAssociation *pAnim =
                 RpAnimBlendClumpGetFirstAssociation((RpClump *)m_pPed->m_pRwObject, ASSOC_PARTIAL);
             pAnim; pAnim = RpAnimBlendGetNextAssociation(pAnim))
        {
            if (!strcasecmp(CAnimManager::GetAnimationBlock(pAnim->GetAnimHierarchy()->GetAnimBlock())->m_name,
                            "parachute"))
                return true;
        }
    }
    return false;
}

void CPedIntelligence::SetTaskDuckSecondary(const uint16 nTime)
{
    if (GetTaskDuck(true) && GetTaskDuck(true)->GetControlType() == DUCK_SCRIPT_CONTROLLED)
        return;

    AddTaskSecondaryDuck(new CTaskSimpleDuck(DUCK_TASK_CONTROLLED, nTime, -1));
    if (GetTaskUseGun())
        GetTaskUseGun()->ClearAnim(m_pPed);
    ((CTaskSimple *)GetTaskSecondaryDuck())->ProcessPed(m_pPed);
}

void CPedIntelligence::ClearTaskDuckSecondary()
{
    if (GetTaskSecondaryDuck())
    {
        GetTaskSecondaryDuck()->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, NULL);

        if (m_pPed->GetPlayerData())
            m_pPed->GetPlayerData()->m_moveBlendRatio = 0.0f;
        else
            m_pPed->SetMoveState(PEDMOVE_STILL);

        if (GetTaskUseGun())
            GetTaskUseGun()->ClearAnim(m_pPed);
    }
}

void CPedIntelligence::ClearTasks(const bool bClearMainTask, const bool bClearSecondaryTask)
{
    if (bClearMainTask == true)
    {
        if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle)
        {
            if (!m_eventGroup.HasScriptCommandOfTaskType(CTaskTypes::TASK_SIMPLE_CAR_DRIVE))
            {
                if (GetTaskDefault()->GetTaskType() == CTaskTypes::TASK_SIMPLE_CAR_DRIVE)
                {
                    CEventScriptCommand event(TASK_PRIMARY_PRIMARY,
                                              new CTaskSimpleCarDriveTimed(m_pPed->m_pMyVehicle, 0), false);
                    AddEvent(event, false);
                }
                else
                {
                    CEventScriptCommand event(TASK_PRIMARY_PRIMARY,
                                              new CTaskSimpleCarDrive(m_pPed->m_pMyVehicle, NULL, false), false);
                    AddEvent(event, false);
                }
            }
        }
        else if (!m_eventGroup.HasScriptCommandOfTaskType(CTaskTypes::TASK_SIMPLE_STAND_STILL))
        {
            CEventScriptCommand event(TASK_PRIMARY_PRIMARY, new CTaskSimpleStandStill(0, false, false, 8.0f), false);
            AddEvent(event, false);
        }

        m_eventHandler.HandleEvents();
        m_taskManager.ManageTasks();
        CPedScriptedTaskRecord::Process();
    }

    if (bClearSecondaryTask == true)
    {
        for (int i = 0; i < TASK_SECONDARY_MAX; i++)
        {
            if (i == TASK_SECONDARY_FACIAL_COMPLEX)
                continue;

            CTask *pTask = m_taskManager.GetTaskSecondary(i);
            if (pTask)
            {
                if (pTask->MakeAbortable(m_pPed, ABORT_PRIORITY_URGENT, NULL) == true)
                    m_taskManager.SetTaskSecondary(NULL, i);
                else
                    pTask->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, NULL);
            }
        }
    }
}

void CPedIntelligence::FlushImmediately(const bool bRestartDefaultTasks)
{
    CTask *pTask = GetTaskPrimary();
    CTask *pTaskGroup = NULL;
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_BE_IN_GROUP)
        pTaskGroup = pTask->Clone();

    CTask *pTaskHold = GetTaskHold(true);
    int32 objCreatedBy = -1;
    bool bVisible = false;
    if (pTaskHold && pTaskHold->GetTaskType() == CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
    {
        CTaskSimpleHoldEntity *pHoldEntityTask = (CTaskSimpleHoldEntity *)pTaskHold;
        if (pHoldEntityTask->GetEntityBeingHeld())
        {
            if (pHoldEntityTask->GetEntityBeingHeld()->GetIsTypeObject())
            {
                objCreatedBy = ((CObject *)pHoldEntityTask->GetEntityBeingHeld())->ObjectCreatedBy;
                bVisible = pHoldEntityTask->GetEntityBeingHeld()->m_nFlags.bIsVisible;
                pTaskHold = pTaskHold->Clone();
            }
            else
            {
                pTaskHold = pTaskHold->Clone();
            }
        }
        else
            pTaskHold = NULL;
    }
    else
        pTaskHold = NULL;

    CTask *pTaskFacial = GetTaskSecondaryFacialComplex();
    if (pTaskFacial && pTaskFacial->GetTaskType() == CTaskTypes::TASK_COMPLEX_FACIAL)
        pTaskFacial = pTaskFacial->Clone();
    else
        pTaskFacial = NULL;

    m_eventGroup.Flush(true);
    m_eventHandler.FlushImmediately();
    m_taskManager.FlushImmediately();

    CPedScriptedTaskRecord::Process();

    if (pTaskGroup)
    {
        CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(m_pPed);
        if (pPedGroup && !m_pPed->IsPlayer())
        {
            pPedGroup->GetGroupIntelligence()->ComputeDefaultTasks(m_pPed);
            AddTaskPrimary(pTaskGroup, false);
        }
        else
        {
            delete pTaskGroup;
        }
    }

    if (pTaskHold)
    {
        if (objCreatedBy != -1)
        {
            ((CObject *)((CTaskSimpleHoldEntity *)pTaskHold)->GetEntityBeingHeld())->ObjectCreatedBy = objCreatedBy;
            ((CTaskSimpleHoldEntity *)pTaskHold)->GetEntityBeingHeld()->m_nFlags.bIsVisible = bVisible;
        }
        AddTaskSecondaryPartialAnim(pTaskHold);
        ((CTaskSimple *)pTaskHold)->ProcessPed(m_pPed);
    }

    if (pTaskFacial)
        AddTaskSecondaryFacialComplex(pTaskFacial);

    if (bRestartDefaultTasks == true)
    {
        if (m_pPed->IsPlayer() == true)
            AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
        else if (m_pPed->GetCharCreatedBy() == MISSION_CHAR)
            AddTaskDefault(new CTaskSimpleStandStill(0, true, false, 8.0f), false);
        else
            AddTaskDefault(CTaskComplexWander::GetWanderTaskByPedType(*m_pPed), false);
    }
}

C2dEffect *CPedIntelligence::GetEffectInUse() const
{
    return m_eventScanner.m_attractorScanner.GetEffectInUse();
}

void CPedIntelligence::SetEffectInUse(C2dEffect *pEffect)
{
    m_eventScanner.m_attractorScanner.SetEffectInUse(pEffect);
}

void CPedIntelligence::ProcessFirst()
{
    g_LoadMonitor.StartTimer(ePedAI);

    ProcessStaticCounter();

    if (!m_stuckChecker.TestPedStuck(m_pPed, &m_eventGroup))
        m_collisionEventScanner.ScanForCollisionEvents(*m_pPed, &m_eventGroup);

    if (m_pPed->GetDamageImpulseMagnitude() > 0.0f && m_pPed->GetDamageEntity() &&
        !m_pPed->GetDamageEntity()->GetIsTypePed() &&
        DotProduct(m_pPed->m_vecDamageNormal, m_pPed->GetMatrix().GetForward()) < -0.5f)
    {
        m_pPed->m_nPedFlags.bPedHitWallLastFrame = true;
    }

    if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle &&
        m_pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        ((CBike *)m_pPed->m_pMyVehicle)->m_nFixLeftHand = false;
        ((CBike *)m_pPed->m_pMyVehicle)->m_nFixRightHand = false;
    }

    m_pPed->m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask = false;

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::Process()
{
    g_LoadMonitor.StartTimer(ePedAI);

    m_vehicleScanner.ScanForVehiclesInRange(*m_pPed);
    m_pedScanner.ScanForPedsInRange(*m_pPed);

    m_eventScanner.ScanForEvents(*m_pPed);

    m_eventHandler.HandleEvents();

    m_taskManager.ManageTasks();

    GetPlayerRelationshipRecorder()->RecordRelationshipWithPlayer(m_pPed);

    LookAtInterestingEntities();

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::ProcessAfterProcCol()
{
    g_LoadMonitor.StartTimer(ePedAI);

    bool bDidPositioning = false;
    CTask *pSimplestTask = m_taskManager.GetSimplestActiveTask();
    if (pSimplestTask && pSimplestTask->IsSimpleTask() == true)
    {
        bDidPositioning = ((CTaskSimple *)pSimplestTask)->SetPedPosition(m_pPed);
        if (!bDidPositioning)
        {
            pSimplestTask = m_taskManager.GetSimplestTask(TASK_PRIMARY_DEFAULT);
            if (pSimplestTask && pSimplestTask->IsSimpleTask() == true)
                bDidPositioning = ((CTaskSimple *)pSimplestTask)->SetPedPosition(m_pPed);
        }

        if (bDidPositioning == true)
        {
            m_pPed->UpdateRwMatrix();
            m_pPed->UpdateRwFrame();
        }
    }

    m_pPed->m_nPedFlags.bCalledPreRender = false;

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::ProcessAfterPreRender()
{
    g_LoadMonitor.StartTimer(ePedAI);

    if (GetTaskSecondaryPartialAnim() && GetTaskSecondaryPartialAnim()->IsSimpleTask() == true)
    {
        if (((CTaskSimple *)GetTaskSecondaryPartialAnim())->SetPedPosition(m_pPed) == true)
        {
            if (GetTaskSecondaryAttack())
            {
                if (GetTaskSecondaryAttack()->GetTaskType() == CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
                    ((CTaskSimple *)GetTaskSecondaryAttack())->SetPedPosition(m_pPed);
            }
        }
    }

    if (GetTaskUseGun())
        GetTaskUseGun()->SetPedPosition(m_pPed);

    CWeapon *pWeapon = m_pPed->GetWeapon();
    if (pWeapon->GetWeaponType() == WEAPONTYPE_MOLOTOV)
    {
        if (pWeapon->m_pWeaponFxSys)
        {
            RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)m_pPed->m_pRwObject);
            int32 boneId = RpHAnimIDGetIndex(pHierarchy, 24);
            RwMatrix *pPedHandMat = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[boneId];

            RwV3d offsetPos = {0.05f, 0.05f, 0.14f};
            RwV3d newOffsetPos;
            RwV3dTransformPoint(&newOffsetPos, &offsetPos, pPedHandMat);

            RwMatrix fxMat = *m_pPed->GetRwMatrix();
            fxMat.pos = newOffsetPos;

            RwMatrixUpdate(&fxMat);
            pWeapon->m_pWeaponFxSys->SetMatrix(&fxMat);
        }
    }

    if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle &&
        m_pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        ((CBike *)m_pPed->m_pMyVehicle)->FixHandsToBars(m_pPed);
    }

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::ProcessEventHandler()
{
    m_eventHandler.HandleEvents();
}

bool CPedIntelligence::IsFriendlyWith(const CPed &otherPed) const
{
    const int nBitFieldRespect = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_RESPECT);
    const int nBitFieldLike = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_LIKE);
    const int32 pedflag = CPedType::GetPedFlag(otherPed.GetPedType());
    return (nBitFieldRespect & pedflag) || m_pPed->GetPedType() == otherPed.GetPedType() || (nBitFieldLike & pedflag);
}

bool CPedIntelligence::IsThreatenedBy(const CPed &otherPed) const
{
    const int nBitFieldDislike = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_DISLIKE);
    const int nBitFieldHate = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_HATE);
    const int32 pedflag = CPedType::GetPedFlag(otherPed.GetPedType());
    return ((nBitFieldDislike | nBitFieldHate) & pedflag) != 0;
}

bool CPedIntelligence::Respects(const CPed &otherPed) const
{
    const uint32 iRespect = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_RESPECT);
    const uint32 iPedFlag = CPedType::GetPedFlag(otherPed.GetPedType());
    return (iRespect & iPedFlag) != 0;
}

CVehicle *CPedIntelligence::IsInACarOrEnteringOne()
{
    CTask *pTask = FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
    if (!pTask)
        pTask = FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
    if (pTask)
        return ((CTaskComplexEnterCar *)pTask)->GetTargetVehicle();

    pTask = FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_CAR_DRIVE);
    if (pTask)
        return ((CTaskSimpleCarDrive *)pTask)->m_pTargetVehicle;

    return NULL;
}

bool CPedIntelligence::AreFriends(const CPed &ped1, const CPed &ped2)
{
    return ped1.GetPedIntelligence()->IsFriendlyWith(ped2) || ped2.GetPedIntelligence()->IsFriendlyWith(ped1);
}

bool CPedIntelligence::IsPedGoingSomewhereOnFoot() const
{
    CTask *pTask = GetTaskActiveSimplest();
    if (!pTask)
        return false;
    return CTask::IsGoToTask(pTask) != 0;
}

int CPedIntelligence::GetMoveStateFromGoToTask() const
{
    CTask *pTask = GetTaskActiveSimplest();
    if (pTask && CTask::IsGoToTask(pTask))
        return ((CTaskSimpleGoTo *)pTask)->GetMoveState();
    return PEDMOVE_STILL;
}

void CPedIntelligence::FlushIntelligence()
{
    m_taskManager.Flush();
    m_eventHandler.ResetResponse();
    m_eventHandler.ResetHistory();
    m_eventGroup.Flush(false);
    m_vehicleScanner.Clear();
    m_pedScanner.Clear();
    m_eventScanner.Clear();
}

void CPedIntelligence::RecordEventForScript(const int iEventType, const int iEventPriority)
{
    if (iEventType != 32)
    {
        if (iEventType == 0 || iEventPriority > m_iHighestPriorityEventPriority)
        {
            m_iHighestPriorityEventType = iEventType;
            m_iHighestPriorityEventPriority = iEventPriority;
        }
    }
}

bool8 CPedIntelligence::HasInterestingEntites()
{
    for (int i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i])
            return true;
    }
    return false;
}

bool8 CPedIntelligence::IsInterestingEntity(CEntity *pEntity)
{
    for (int i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i] == pEntity)
            return true;
    }
    return false;
}

void CPedIntelligence::AddInterestingEntity(CEntity *pEntity)
{
    for (int32 i = 2; i > 0; i--)
    {
        if (m_pInterestingEntities[i])
            m_pInterestingEntities[i]->CleanUpOldReference(&m_pInterestingEntities[i]);
        m_pInterestingEntities[i] = m_pInterestingEntities[i - 1];
        if (m_pInterestingEntities[i])
            m_pInterestingEntities[i]->RegisterReference(&m_pInterestingEntities[i]);
    }

    if (m_pInterestingEntities[0])
        m_pInterestingEntities[0]->CleanUpOldReference(&m_pInterestingEntities[0]);
    m_pInterestingEntities[0] = pEntity;
    if (pEntity)
        pEntity->RegisterReference(&m_pInterestingEntities[0]);
}

bool8 CPedIntelligence::RemoveInterestingEntity(CEntity *pEntity)
{
    int32 shift_loop;
    for (int32 i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i] == pEntity)
        {
            for (shift_loop = i; shift_loop < 2; shift_loop++)
            {
                if (m_pInterestingEntities[shift_loop])
                    m_pInterestingEntities[shift_loop]->CleanUpOldReference(&m_pInterestingEntities[shift_loop]);
                m_pInterestingEntities[shift_loop] = m_pInterestingEntities[shift_loop + 1];
                if (m_pInterestingEntities[shift_loop])
                    m_pInterestingEntities[shift_loop]->RegisterReference(&m_pInterestingEntities[shift_loop]);
            }
            if (m_pInterestingEntities[2])
                m_pInterestingEntities[2]->CleanUpOldReference(&m_pInterestingEntities[2]);
            m_pInterestingEntities[2] = NULL;
            return true;
        }
    }
    return false;
}

void CPedIntelligence::RemoveAllInterestingEntities()
{
    for (int32 i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i])
            m_pInterestingEntities[i]->CleanUpOldReference(&m_pInterestingEntities[i]);
        m_pInterestingEntities[i] = NULL;
    }
}

bool CPedIntelligence::IsPedGoingForCarDoor()
{
    CTask *pTaskActiveSimplest = GetTaskActiveSimplest();
    if (!pTaskActiveSimplest)
        return false;

    if (pTaskActiveSimplest->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
        return true;

    CTask *pParent = pTaskActiveSimplest->GetParent();
    if (!pParent)
        return false;

    if (pParent->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
        return true;

    {
        CTask *pGrandParent = pParent->GetParent();
        if (pGrandParent && pGrandParent->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
            return true;
    }
    return false;
}

void *CPedIntelligence::operator new(size_t nSize)
{
    return CPools::GetPedIntelligencePool().New();
}

void *CPedIntelligence::operator new(size_t nSize, int32 index)
{
    return CPools::GetPedIntelligencePool().New(index);
}

void CPedIntelligence::operator delete(void *pVoid)
{
    CPools::GetPedIntelligencePool().Delete((CPedIntelligence *)pVoid);
}

void CPedIntelligence::operator delete(void *pVoid, int32 index)
{
    CPools::GetPedIntelligencePool().Delete((CPedIntelligence *)pVoid);
}
