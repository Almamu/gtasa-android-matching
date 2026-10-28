// Draft: 156 of the unit's functions match (the header's Clone/GetTaskType/Serialize copies included). Left:
// - not matching yet: CTaskSimpleFall::ProcessPed (the original loads m_bIsFinished once for both of its tests),
//   CTaskSimpleFall::ProcessFall (block layout), CTaskSimpleLand::ProcessPed (addressing in the moveAnims loop),
//   CTaskSimpleJetPack's constructor and Clone (store merging of the bool/int8 members at 0x8-0xe),
//   CTaskComplexFallToDeath::CreateFirstSubTask (what the knocked-back animation test after the switch is: the
//   original blends m_KnockedBackAnimID only when the direction is out of range and the ID is 0-3; unconfirmed),
//   CTaskComplexInAirAndLand::ControlSubTask (an extra return block);
// - not drafted: CTaskComplexInAirAndLand::CreateNextSubTask, CTaskSimpleInAir::ProcessPed,
//   CTaskComplexFallToDeath::CreateNextSubTask and CalcFall, CTaskSimpleJump (MakeAbortable, ProcessPed,
//   HasPedHitHead, Launch, StartLaunchAnim), CTaskComplexJump (MakeAbortable, Create*SubTask), CTaskSimpleClimb
//   (Shutdown, MakeAbortable, StartSpeech, ProcessPed, StartAnim, TestForClimb, TestForVault, TestForStandUp,
//   GetCameraTargetPos, GetCameraStickModifier, ScanToGrab, ScanToGrabSectorList, CreateColModel),
//   CTaskSimpleJetPack (MakeAbortable, ProcessPed, ProcessAnims, ProcessControlInput, ProcessControlAI,
//   ProcessThrust, DropJetPack, ApplyRollAndPitch, RenderJetPack, DoJetPackEffect), CTaskComplexStuckInAir
//   (Create*SubTask, ControlSubTask), every CreateTask, the static members and the static initialiser.
//   aTempPedColPts's size is a guess. The functions are in source order except where noted by defsites.py
//   (TestForClimb sits among CTaskSimpleInAir's functions in the original).
#include "TaskJumpFall.h"
#include "TaskBasic.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendClumpData.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColPoint.h"
#include "../Collision/Collision.h"
#include "../Core/Pad.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Effects/fxSystem.h"
#include "../FrontEnd/WidgetHelpText.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../RwStuff/handy.h"
#include "../Event/EventGroup.h"
#include "../Event/EventTypes.h"
#include "../Event/Events.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/pedplacement.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/WeaponInfo.h"

bool IsVehiclePointerValid(CVehicle *pVeh);

static CColPoint aTempPedColPts[32];

CTaskSimpleGetUp::CTaskSimpleGetUp()
    : CTaskSimple(),
      m_bHasPedGotUp(false),
      m_bIsFinished(false),
      m_pAnim(NULL)
{
}

CTaskSimpleGetUp::~CTaskSimpleGetUp()
{
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleGetUp::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    switch (iPriority)
    {
    case ABORT_PRIORITY_IMMEDIATE:
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        pPed->m_nPedFlags.bStuckUnderCar = false;
        return true;
    case ABORT_PRIORITY_URGENT:
    {
        bool bInvalidDamage = false;
        bool bKillDamage = false;
        if (pEvent && pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE)
        {
            if (((const CEventDamage *)pEvent)->HasKilledPed() && ((const CEventDamage *)pEvent)->m_bWitnessedFirstHand)
                bKillDamage = true;
            else if (CTimer::GetTimeElapsedInMilliseconds() * 3.0f <
                     CTimer::GetTimeInMilliseconds() - ((const CEventDamage *)pEvent)->GetDamageTime())
                bInvalidDamage = true;
        }
        else if (pEvent && pEvent->GetEventPriority() < 61)
            return false;

        if (!bInvalidDamage && m_pAnim)
        {
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
            m_bHasPedGotUp = true;
            m_bIsFinished = true;
            pPed->m_nPedFlags.bStuckUnderCar = false;
            return true;
        }
        if (m_bHasPedGotUp)
        {
            pPed->m_nPedFlags.bStuckUnderCar = false;
            return true;
        }
        else if (bKillDamage)
        {
            pPed->m_nPedFlags.bStuckUnderCar = false;
            return true;
        }
        return false;
    }
    }
    return false;
}

bool CTaskSimpleGetUp::ProcessPed(CPed *pPed)
{
    pPed->m_ik.SetFlag(8);
    if (m_bIsFinished)
        return true;

    if (!m_pAnim)
        StartAnim(pPed);

    if (m_pAnim)
        pPed->m_nPedFlags.bStuckUnderCar = false;

    if (!m_pAnim || m_pAnim->GetCurrentTime() < m_pAnim->GetTotalTime() * 0.75f)
        pPed->m_nPedFlags.bFallenDown = true;
    return false;
}

bool CTaskSimpleGetUp::StartAnim(CPed *pPed)
{
    CVehicle *pOffendingVehicle = (CVehicle *)CPedPlacement::IsPositionClearOfCars(pPed);

    bool bStuckUnderCar = false;
    if (pOffendingVehicle && pOffendingVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE &&
        pOffendingVehicle->GetVehicleType() != VEHICLE_TYPE_QUADBIKE && pOffendingVehicle != pPed->m_pAttachToEntity &&
        pOffendingVehicle != pPed->m_pGroundPhysical)
        bStuckUnderCar = true;
    else if (pPed->m_pNOCollisionVehicle && pPed->m_pNOCollisionVehicle->GetIsTypeVehicle() &&
             ((CVehicle *)pPed->m_pNOCollisionVehicle)->GetBaseVehicleType() != VEHICLE_TYPE_BIKE &&
             ((CVehicle *)pPed->m_pNOCollisionVehicle)->GetVehicleType() != VEHICLE_TYPE_QUADBIKE &&
             IsVehiclePointerValid((CVehicle *)pPed->m_pNOCollisionVehicle))
    {
        if (((CTimer::m_FrameCounter + pPed->RandomSeed + 5) & 7) == 0)
        {
            if (CCollision::ProcessColModels(pPed->GetMatrix(), CModelInfo::GetColModel(pPed->GetModelIndex()),
                                             pPed->m_pNOCollisionVehicle->GetMatrix(),
                                             CModelInfo::GetColModel(pPed->m_pNOCollisionVehicle->GetModelIndex()),
                                             aTempPedColPts, NULL, NULL, false) > 0)
                bStuckUnderCar = true;
        }
        else
            bStuckUnderCar = true;
    }

    if (bStuckUnderCar)
    {
        pPed->m_nPedFlags.bStuckUnderCar = true;
        float fDamage = 0.0f;
        if (!pPed->IsPlayer())
        {
            if (CPad::GetPad(0)->DisablePlayerControls)
                fDamage = 1000.0f;
        }
        else
            fDamage = CTimer::GetTimeStep();
        if (fDamage > 0.0f)
        {
            CPedDamageResponseCalculator damageResponseCalculator(pOffendingVehicle, fDamage, WEAPONTYPE_RUNOVERBYCAR,
                                                                  PED_SPHERE_CHEST, false);
            CEventDamage event(pOffendingVehicle, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_RUNOVERBYCAR,
                               PED_SPHERE_CHEST, 0, false, pPed->m_nPedFlags.bInVehicle);
            if (event.AffectsPed(pPed))
                damageResponseCalculator.ComputeDamageResponse(pPed, event.GetDamageResponseData(), true);
            else
                event.GetDamageResponseData().SetDamageCalculated();
            pPed->GetPedIntelligence()->AddEvent(event, false);
        }
        return false;
    }

    pPed->m_pNOCollisionVehicle = NULL;
    CAnimBlendAssociation *pFallAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)pPed->m_pRwObject, 0x800);
    if (pFallAnim)
        m_pAnim =
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_GET_UP_FRONT, 1000.0f);
    else
        m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_GET_UP, 1000.0f);
    m_pAnim->SetFinishCallback(FinishAnimGetUpCB, this);
    pPed->SetPedState(PED_IDLE);
    return true;
}

void CTaskSimpleGetUp::FinishAnimGetUpCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleGetUp *p = (CTaskSimpleGetUp *)pData;
    p->m_bIsFinished = true;
    p->m_pAnim->SetBlendDelta(-1000.0f);
    p->m_pAnim = NULL;
    p->m_bHasPedGotUp = true;
}

CTaskComplexGetUpAndStandStill::CTaskComplexGetUpAndStandStill()
    : CTaskComplex()
{
}

CTaskComplexGetUpAndStandStill::~CTaskComplexGetUpAndStandStill()
{
}

CTask *CTaskComplexGetUpAndStandStill::CreateSubTask(const int iSubTaskType)
{
    CTask *pSubTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_GET_UP:
        pSubTask = new CTaskSimpleGetUp();
        break;
    case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        pSubTask = new CTaskSimpleStandStill(0, false, false, 8.0f);
        break;
    case CTaskTypes::TASK_FINISHED:
        pSubTask = NULL;
        break;
    }
    return pSubTask;
}

CTask *CTaskComplexGetUpAndStandStill::CreateNextSubTask(CPed *pPed)
{
    CTask *pNextSubTask = NULL;
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_GET_UP:
    {
        CTaskSimpleGetUp *p = (CTaskSimpleGetUp *)m_pSubTask;
        if (p->HasPedGotUp())
            pNextSubTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_STAND_STILL);
        else
            pNextSubTask = CreateSubTask(CTaskTypes::TASK_FINISHED);
        break;
    }
    case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        pNextSubTask = CreateSubTask(CTaskTypes::TASK_FINISHED);
        break;
    }
    return pNextSubTask;
}

CTask *CTaskComplexGetUpAndStandStill::CreateFirstSubTask(CPed *pPed)
{
    return CreateSubTask(CTaskTypes::TASK_SIMPLE_GET_UP);
}

CTask *CTaskComplexGetUpAndStandStill::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTaskSimpleFall::CTaskSimpleFall(const AnimationId animID, const AssocGroupId animGroup, uint32 nPauseLength)
    : CTaskSimple(),
      m_bIsFinished(false),
      m_animID(animID),
      m_animGroup(animGroup),
      m_pAnim(NULL),
      m_nPauseLength(nPauseLength),
      m_nPauseCountdown(nPauseLength)
{
}

CTaskSimpleFall::~CTaskSimpleFall()
{
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleFall::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    CAnimBlendAssociation *pFallingAnim =
        RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_FALL_ONFRONT);
    if (!pFallingAnim)
        pFallingAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_FALL_ONBACK);

    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_animID);
        if (pAnim)
            pAnim->SetBlendDelta(-1000.0f);
        if (pFallingAnim)
            pFallingAnim->SetBlendDelta(-1000.0f);

        m_bIsFinished = true;
        m_nPauseCountdown = 0;
        return true;
    }
    else if (iPriority == ABORT_PRIORITY_URGENT && pEvent &&
             ((pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE && pPed->m_nHealth < 1.0f) ||
              pEvent->GetEventType() == CEventTypes::EVENT_IN_WATER ||
              pEvent->GetEventPriority() == E_PRIORITY_SCRIPT_COMMAND_SP ||
              pEvent->GetEventType() == CEventTypes::EVENT_STUCK_IN_AIR))
    {
        float fBlendOutDelta = -2.0f;
        if (pEvent->GetEventType() == CEventTypes::EVENT_IN_WATER ||
            pEvent->GetEventType() == CEventTypes::EVENT_STUCK_IN_AIR)
            fBlendOutDelta = -8.0f;

        if (pFallingAnim)
            pFallingAnim->SetBlendDelta(fBlendOutDelta);

        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(fBlendOutDelta);
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
        }
        m_pAnim = NULL;
        m_bIsFinished = true;
        m_nPauseCountdown = 0;
        return true;
    }
    return false;
}

bool CTaskSimpleFall::ProcessPed(CPed *pPed)
{
    pPed->m_nPedFlags.bFallenDown = true;
    pPed->m_ik.SetFlag(8);

    if ((pPed->m_nPedFlags.bIsStanding | pPed->m_nPedFlags.bIsDrowning) && m_bIsFinished)
    {
        if (m_nPauseCountdown > CTimer::GetTimeElapsedInMilliseconds())
        {
            m_nPauseCountdown -= CTimer::GetTimeElapsedInMilliseconds();

            if (m_nPauseCountdown > 500 && pPed->IsPlayer() && !pPed->m_nPedFlags.bIsBeingArrested &&
                pPed->GetPedState() != PED_ARRESTED && ((CPlayerPed *)pPed)->GetPadFromPlayer() &&
                !((CPlayerPed *)pPed)->GetPadFromPlayer()->DisablePlayerControls)
                m_nPauseCountdown = 500 - CTimer::GetTimeElapsedInMilliseconds();
        }
        else
        {
            m_nPauseCountdown = 0;
            return true;
        }
    }
    else
    {
        if (!m_pAnim && !m_bIsFinished)
            StartAnim(pPed);

        ProcessFall(pPed);
    }
    return false;
}

void CTaskSimpleFall::ProcessFall(CPed *pPed)
{
    if (pPed->IsPlayer() && (pPed->m_nPedFlags.bKnockedUpIntoAir || pPed->m_nPedFlags.bKnockedOffBike) &&
        !pPed->GetIsStanding())
    {
        CAnimBlendAssociation *pFallAnim, *pFallingAnim;
        pFallAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)pPed->m_pRwObject, ASSOC_PARTIAL);
        if (pFallAnim &&
            (pFallAnim->GetAnimId() == ANIM_STD_FALL_ONBACK || pFallAnim->GetAnimId() == ANIM_STD_FALL_ONFRONT))
            pFallingAnim = pFallAnim;
        else
        {
            pFallingAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_FALL_ONBACK);
            if (!pFallingAnim)
                pFallingAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_FALL_ONFRONT);

            if (pFallAnim && !pFallingAnim && pFallAnim->GetCurrentTime() > pFallAnim->GetTotalTime() * 0.8f)
            {
                if (pFallAnim->IsFlagSet(0x800))
                    CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_FALL_ONFRONT,
                                                 8.0f);
                else
                    CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_FALL_ONBACK,
                                                 8.0f);
                return;
            }
        }

        if (pFallingAnim && pFallingAnim->GetBlendAmount() > 0.3f && pFallingAnim->GetBlendDelta() >= 0.0f &&
            pFallingAnim->GetCurrentTime() > 0.667f &&
            pFallingAnim->GetCurrentTime() - pFallingAnim->GetTimeStep() <= 0.667f)
        {
            pFallingAnim->SetCurrentTime(0.0f);
            pFallingAnim->SetFlag(ASSOC_RUNNING);
        }
    }
    else if (pPed->m_nPedFlags.bIsStanding && !pPed->m_nPedFlags.bWasStanding &&
             (pPed->m_nPedFlags.bKnockedUpIntoAir || pPed->m_nPedFlags.bKnockedOffBike))
    {
        CAnimBlendAssociation *pAnim =
            RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_FALL_ONBACK);
        if (!pAnim)
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_FALL_ONFRONT);
        if (pAnim)
        {
            pPed->m_nPedFlags.bKnockedUpIntoAir = false;
            pAnim->SetSpeed(3.0f);
        }
        else
        {
            pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)pPed->m_pRwObject, ASSOC_PARTIAL);
            if (pAnim && !pAnim->IsFlagSet(ASSOC_RUNNING))
                pPed->m_nPedFlags.bKnockedUpIntoAir = false;
        }
    }
}

bool CTaskSimpleFall::StartAnim(CPed *pPed)
{
    if (pPed->m_pAttachToEntity)
        return false;

    if (m_animID == ANIM_STD_NUM)
    {
        m_pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_BIKE_FALLOFF);
        if (!m_pAnim)
            m_pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_BIKE_FALLBACK);

        if (m_pAnim)
            m_pAnim->SetFinishCallback(FinishAnimFallCB, this);
    }
    else
    {
        m_pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_animID);
        if (m_pAnim)
        {
            m_pAnim->SetCurrentTime(0.0f);
            m_pAnim->SetBlendAmount(0.0f);
            m_pAnim->SetBlendDelta(8.0f);
            m_pAnim->SetFlag(ASSOC_RUNNING | ASSOC_DELETEFADEDOUT);
            m_pAnim->ClearFlag(ASSOC_FADEOUTWHENDONE);
            m_pAnim->SetFinishCallback(FinishAnimFallCB, this);
        }
        else
        {
            m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, m_animGroup, m_animID, 8.0f);
            m_pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
            m_pAnim->ClearFlag(ASSOC_FADEOUTWHENDONE);
            m_pAnim->SetFinishCallback(FinishAnimFallCB, this);

            if (m_animID == ANIM_STD_BIKE_FALLBACK)
                m_pAnim->SetCurrentTime(0.4f);
        }
    }
    return true;
}

void CTaskSimpleFall::FinishAnimFallCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleFall *p = (CTaskSimpleFall *)pData;
    p->m_pAnim = NULL;
    p->m_bIsFinished = true;
}

CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(const AnimationId animID, const AssocGroupId animGroup,
                                                   const int iDownTime)
    : CTaskComplex(),
      m_animID(animID),
      m_animGroup(animGroup),
      m_iDownTime(iDownTime)
{
}

CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(const int iDir, const int iDownTime)
    : CTaskComplex(),
      m_iDownTime(iDownTime)
{
    switch (iDir)
    {
    case 0:
        m_animID = ANIM_STD_HIGHIMPACT_FRONT;
        break;
    case 1:
        m_animID = ANIM_STD_HIGHIMPACT_LEFT;
        break;
    case 2:
        m_animID = ANIM_STD_HIGHIMPACT_BACK;
        break;
    case 3:
        m_animID = ANIM_STD_HIGHIMPACT_RIGHT;
        break;
    }
    m_animGroup = ANIM_STD_PED;
}

CTaskComplexFallAndGetUp::~CTaskComplexFallAndGetUp()
{
}

void CTaskComplexFallAndGetUp::SetDownTime(const int iDownTime)
{
    m_iDownTime = iDownTime;

    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_FALL)
    {
        CTaskSimpleFall *pTaskFall = (CTaskSimpleFall *)m_pSubTask;
        pTaskFall->SetDownTime(m_iDownTime);
    }
}

bool CTaskComplexFallAndGetUp::IsFalling() const
{
    return m_pSubTask && m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_FALL;
}

bool CTaskComplexFallAndGetUp::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
        return m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_IMMEDIATE, pEvent);

    if (pPed->GetPedState() == PED_ARRESTED || pPed->m_nPedFlags.bIsBeingArrested)
        return false;

    if (iPriority == ABORT_PRIORITY_URGENT)
        return m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, pEvent);
    else if (m_pSubTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_FALL)
    {
        m_iDownTime = 0;
        m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    }
    return false;
}

CTask *CTaskComplexFallAndGetUp::CreateNextSubTask(CPed *pPed)
{
    CTask *pNextSubTask = NULL;
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_FALL:
        pNextSubTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_GET_UP);
        break;
    case CTaskTypes::TASK_SIMPLE_GET_UP:
        pNextSubTask = CreateSubTask(CTaskTypes::TASK_FINISHED);
        break;
    }
    return pNextSubTask;
}

CTask *CTaskComplexFallAndGetUp::CreateFirstSubTask(CPed *pPed)
{
    return CreateSubTask(CTaskTypes::TASK_SIMPLE_FALL);
}

CTask *CTaskComplexFallAndGetUp::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTask *CTaskComplexFallAndGetUp::CreateSubTask(const int iSubTaskType)
{
    CTask *pSubTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_FALL:
        pSubTask = new CTaskSimpleFall(m_animID, m_animGroup, m_iDownTime);
        break;
    case CTaskTypes::TASK_SIMPLE_GET_UP:
        pSubTask = new CTaskSimpleGetUp();
        break;
    case CTaskTypes::TASK_FINISHED:
        pSubTask = NULL;
        break;
    }
    return pSubTask;
}

CTaskComplexFallAndStayDown::CTaskComplexFallAndStayDown(const AnimationId animID, const AssocGroupId animGroup)
    : CTaskComplex(),
      m_animID(animID),
      m_animGroup(animGroup)
{
}

CTaskComplexFallAndStayDown::CTaskComplexFallAndStayDown(const int iDir)
    : CTaskComplex()
{
    switch (iDir)
    {
    case 0:
        m_animID = ANIM_STD_HIGHIMPACT_FRONT;
        break;
    case 1:
        m_animID = ANIM_STD_HIGHIMPACT_LEFT;
        break;
    case 2:
        m_animID = ANIM_STD_HIGHIMPACT_BACK;
        break;
    case 3:
        m_animID = ANIM_STD_HIGHIMPACT_RIGHT;
        break;
    }
    m_animGroup = ANIM_STD_PED;
}

CTaskComplexFallAndStayDown::~CTaskComplexFallAndStayDown()
{
}

bool CTaskComplexFallAndStayDown::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    switch (iPriority)
    {
    case ABORT_PRIORITY_IMMEDIATE:
        return m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_IMMEDIATE, pEvent);
    case ABORT_PRIORITY_URGENT:
    {
        bool bAbort = false;
        if (m_pSubTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_FALL)
            bAbort = m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, pEvent);
        return bAbort;
    }
    default:
        if (m_pSubTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_FALL)
            m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
        return false;
    }
}

CTask *CTaskComplexFallAndStayDown::CreateNextSubTask(CPed *pPed)
{
    CTask *pNextSubTask = NULL;
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_FALL:
        pNextSubTask = NULL;
        break;
    }
    return pNextSubTask;
}

CTask *CTaskComplexFallAndStayDown::CreateFirstSubTask(CPed *pPed)
{
    return new CTaskSimpleFall(m_animID, m_animGroup, 99999999);
}

CTask *CTaskComplexFallAndStayDown::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTask *CTaskComplexFallAndStayDown::CreateSubTask(const int iSubTaskType)
{
    CTask *pSubTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_FALL:
        pSubTask = new CTaskSimpleFall(m_animID, m_animGroup, 99999999);
        break;
    }
    return pSubTask;
}

CTaskComplexInAirAndLand::CTaskComplexInAirAndLand(bool bIsJumping, bool bIsFallingToDeath)
    : CTaskComplex(),
      m_bIsJumping(bIsJumping),
      m_bIsFallingToDeath(bIsFallingToDeath),
      m_bDisableClimb(false)
{
}

CTaskComplexInAirAndLand::~CTaskComplexInAirAndLand()
{
}

CTask *CTaskComplexInAirAndLand::CreateFirstSubTask(CPed *pPed)
{
    return new CTaskSimpleInAir(m_bIsJumping, m_bIsFallingToDeath, false);
}

CTask *CTaskComplexInAirAndLand::ControlSubTask(CPed *pPed)
{
    CTask *pNewSubtask = m_pSubTask;

    if (pNewSubtask && !m_bIsFallingToDeath && pNewSubtask->GetTaskType() == CTaskTypes::TASK_SIMPLE_IN_AIR &&
        !m_bDisableClimb)
    {
        CTaskSimpleInAir *pTaskInAir = (CTaskSimpleInAir *)m_pSubTask;
        if (pTaskInAir->HasPedFoundEdge())
        {
            uint8 nHeight = 1;
            if (pTaskInAir->m_vecEdge.z - pPed->GetPosition().z < CTaskSimpleClimb::ms_fMinForStretchGrab - 0.3f)
                nHeight = 2;

            pNewSubtask =
                new CTaskSimpleClimb(pTaskInAir->HasPedFoundEdge(), pTaskInAir->m_vecEdge, pTaskInAir->m_fEdgeHeading,
                                     pTaskInAir->m_nEdgeSurfaceType, nHeight, false);
        }
    }
    return pNewSubtask;
}

CTaskSimpleInAir::CTaskSimpleInAir(bool bIsJumping, bool bIsFallingToDeath, bool bTumbleWhilstFalling)
    : CTaskSimple(),
      m_pAnim(NULL),
      m_fFallVel(0.0f),
      m_bIsJumping(bIsJumping),
      m_bIsFallingToDeath(bIsFallingToDeath),
      m_bTumbleWhilstFalling(bTumbleWhilstFalling),
      m_iNumStuckFrames(0),
      m_pClimbEnt(NULL)
{
    m_FallScreamTimer.Set(CTimer::GetTimeInMilliseconds(), 500);
}

CTaskSimpleInAir::~CTaskSimpleInAir()
{
    if (m_pAnim)
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);

    if (m_pClimbEnt)
        m_pClimbEnt->CleanUpOldReference(&m_pClimbEnt);
}

bool CTaskSimpleInAir::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    bool bAbort = false;
    switch (iPriority)
    {
    case ABORT_PRIORITY_IMMEDIATE:
        bAbort = true;
        break;
    case ABORT_PRIORITY_URGENT:
        if (pPed->m_nPedFlags.bIsDrowning)
            bAbort = true;
        else if (pEvent && ((pEvent->GetEventType() == CEventTypes::EVENT_SCRIPT_COMMAND &&
                             pEvent->GetEventPriority() == E_PRIORITY_SCRIPT_COMMAND_SP) ||
                            pEvent->GetEventType() == CEventTypes::EVENT_STUCK_IN_AIR))
            bAbort = true;
        break;
    }

    if (bAbort)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-8.0f);
            m_pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        pPed->m_nPedFlags.bIsInTheAir = false;
    }
    return bAbort;
}

void CTaskSimpleInAir::DeleteInAirAnimCB(CAnimBlendAssociation *pAnim, void *pData)
{
    if (pAnim && pData)
    {
        if (((CTaskSimpleInAir *)pData)->m_pAnim == pAnim)
            ((CTaskSimpleInAir *)pData)->m_pAnim = NULL;
    }
}

void CTaskSimpleInAir::ApplyRollAndPitch(CPed *pPed)
{
}

CTaskSimpleLand::CTaskSimpleLand(const AnimationId animID)
    : CTaskSimple(),
      m_pAnim(NULL),
      m_animID(animID)
{
    m_bIsFinished = false;
    m_bFirstTime = true;
    m_bDontPlayAnim = (m_animID == -1);
}

CTaskSimpleLand::~CTaskSimpleLand()
{
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleLand::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-1000.0f);
            m_pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }

        pPed->m_nPedFlags.bIsLanding = false;
        return true;
    }
    return false;
}

bool CTaskSimpleLand::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
    {
        pPed->m_nPedFlags.bIsLanding = false;

        if (!m_bDontPlayAnim)
        {
            AnimationId moveAnims[3] = {ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST};
            for (int32 i = 0; i < 3; i++)
            {
                m_pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, moveAnims[i]);
                if (m_pAnim)
                    m_pAnim->SetCurrentTime(0.0f);
            }
        }
        m_pAnim = NULL;
        return true;
    }

    if (!m_bDontPlayAnim && !m_pAnim)
    {
        m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, m_animID, 100.0f);
        m_pAnim->SetFinishCallback(FinishAnimLandCB, this);
    }

    if (m_bFirstTime)
    {
        if (pPed->GetMatrix().GetUp().z != 1.0f || pPed->m_vecTurnSpeed.x != 0.0f || pPed->m_vecTurnSpeed.y != 0.0f ||
            pPed->m_vecTurnSpeed.z != 0.0f)
        {
            pPed->SetTurnSpeed(0.0f, 0.0f, 0.0f);
            pPed->SetHeading(pPed->GetCurrentHeading());
        }

        pPed->m_nPedFlags.bIsLanding = true;

        if (pPed->IsPlayer())
        {
            CPad *pPad = ((CPlayerPed *)pPed)->GetPadFromPlayer();
            if (pPed->GetMoveState() == PEDMOVE_SPRINT && pPad->GetSprint(0))
                m_pAnim->SetSpeed(2.0f);

            if (m_animID != ANIM_STD_IDLE_TIRED)
                m_pAnim->SetSpeed(m_pAnim->GetSpeed() * CStats::GetFatAndMuscleModifier(STAT_MODIFIER_JUMP_SPEED));
        }

        m_bFirstTime = false;

        if (m_bDontPlayAnim)
            m_bIsFinished = true;
    }
    return false;
}

void CTaskSimpleLand::FinishAnimLandCB(CAnimBlendAssociation *pAnim, void *pData)
{
    if (pData)
    {
        ((CTaskSimpleLand *)pData)->m_bIsFinished = true;
        ((CTaskSimpleLand *)pData)->m_pAnim = NULL;
    }

    if (pAnim && (pAnim->GetAnimId() == ANIM_STD_JUMP_LAND || pAnim->GetAnimId() == ANIM_STD_IDLE_TIRED))
        pAnim->SetBlendDelta(-100.0f);
}

bool8 CTaskSimpleLand::RightFootLanded()
{
    if (!m_pAnim)
        return false;

    return m_pAnim->GetCurrentTime() >= 0.1f && m_pAnim->GetCurrentTime() - m_pAnim->GetTimeStep() < 0.1f;
}

bool8 CTaskSimpleLand::LeftFootLanded()
{
    if (!m_pAnim)
        return false;

    return m_pAnim->GetCurrentTime() >= 0.2f && m_pAnim->GetCurrentTime() - m_pAnim->GetTimeStep() < 0.2f;
}

CTaskComplexFallToDeath::CTaskComplexFallToDeath(const int iNudgeDir, const CVector &vecNudge, bool bFallingOverRailing,
                                                 bool bTumbleWhilstFalling)
    : CTaskComplex(),
      m_NudgeVec(vecNudge),
      m_KnockedBackAnimID((AnimationId)-1),
      m_DeathAnimID((AnimationId)-1),
      m_NudgeDir(iNudgeDir),
      m_bReadyToDie(false),
      m_bDying(false),
      m_bLandedWithImpact(false),
      m_bFallingOverRailing(bFallingOverRailing),
      m_bTumbleWhilstFalling(bTumbleWhilstFalling)
{
}

CTaskComplexFallToDeath::~CTaskComplexFallToDeath()
{
}

bool CTaskComplexFallToDeath::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority != ABORT_PRIORITY_IMMEDIATE)
        return false;

    if (m_KnockedBackAnimID != -1)
    {
        CAnimBlendAssociation *pKnockedBackAnim =
            RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_KnockedBackAnimID);
        if (pKnockedBackAnim)
            pKnockedBackAnim->SetBlendDelta(-1000.0f);
    }

    if (m_DeathAnimID != -1)
    {
        CAnimBlendAssociation *pDeathAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_DeathAnimID);
        if (pDeathAnim)
            pDeathAnim->SetBlendDelta(-1000.0f);
    }
    return true;
}

CTask *CTaskComplexFallToDeath::CreateFirstSubTask(CPed *pPed)
{
    CVector linear_force(m_NudgeVec.x * ms_LateralForceMagnitude, m_NudgeVec.y * ms_LateralForceMagnitude,
                         m_bFallingOverRailing ? ms_OverRailingVerticalForce : ms_NoRailingVerticalForce);
    pPed->SetIsStanding(false);
    pPed->ApplyMoveForce(linear_force);

    switch (m_NudgeDir)
    {
    case 0:
        m_KnockedBackAnimID = ANIM_STD_HIGHIMPACT_BACK;
        break;
    case 1:
        m_KnockedBackAnimID = ANIM_STD_HIGHIMPACT_RIGHT;
        break;
    case 2:
        m_KnockedBackAnimID = ANIM_STD_HIGHIMPACT_FRONT;
        break;
    case 3:
        m_KnockedBackAnimID = ANIM_STD_HIGHIMPACT_LEFT;
        break;
    default:
        if ((uint32)m_KnockedBackAnimID <= 3)
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, m_KnockedBackAnimID, 1000.0f);
        break;
    }

    return new CTaskSimpleInAir(false, true, false);
}

CTask *CTaskComplexFallToDeath::ControlSubTask(CPed *pPed)
{
    CTask *pNewSubtask = m_pSubTask;

    if (pPed->m_nPhysicalFlags.bIsInWater && !m_bDying)
    {
        m_bDying = true;
        pPed->m_nPedFlags.bIsDrowning = true;
        pNewSubtask =
            new CTaskComplexDie(WEAPONTYPE_DROWNING, ANIM_STD_PED, ANIM_STD_DROWN, 4.0f, 1.0f, false, false, 0, false);
    }
    else if (m_bReadyToDie && !m_bDying && m_pSubTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_DEAD &&
             CMaths::Abs(pPed->m_vecMoveSpeed.z) < 0.01f)
    {
        m_bDying = true;
        m_bLandedWithImpact = true;

        if (m_KnockedBackAnimID != -1)
        {
            CAnimBlendAssociation *pKnockedBackAnim =
                RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_KnockedBackAnimID);
            if (pKnockedBackAnim)
                pKnockedBackAnim->SetBlendDelta(-1000.0f);
        }

        if (m_DeathAnimID != -1)
        {
            CAnimBlendAssociation *pDeathAnim =
                RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_DeathAnimID);
            if (pDeathAnim)
                pDeathAnim->SetBlendDelta(-1000.0f);
        }

        pNewSubtask = new CTaskSimpleLand(ANIM_STD_HIGHIMPACT_FRONT);
    }
    return pNewSubtask;
}

CTaskSimpleJump::CTaskSimpleJump(const bool bForceEdgeSearch)
    : CTaskSimple(),
      m_pClimbEnt(NULL),
      m_bIsFinished(false),
      m_bHasHitHead(false),
      m_bFacingWall(false),
      m_bHasPedJumped(false),
      m_bForceEdgeSearch(bForceEdgeSearch),
      m_bUsePlayerLaunchForce(false),
      m_pAnim(NULL)
{
}

CTaskSimpleJump::~CTaskSimpleJump()
{
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);

    if (m_pClimbEnt)
        m_pClimbEnt->CleanUpOldReference(&m_pClimbEnt);
}

void CTaskSimpleJump::FinishAnimLaunchCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleJump *p = (CTaskSimpleJump *)pData;
    p->m_pAnim = NULL;
    p->m_bIsFinished = true;
}

CTaskComplexJump::CTaskComplexJump(int32 nForceClimb)
    : CTaskComplex(),
      m_nForceClimb(nForceClimb),
      m_bUsePlayerLaunchForce(false)
{
}

CTaskComplexJump::~CTaskComplexJump()
{
}

CTask *CTaskComplexJump::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTaskSimpleClimb::CTaskSimpleClimb(CEntity *pClimbEnt, const CVector &vecTarget, float fHeading, uint8 nSurfaceType,
                                   int8 nHeight, const bool bForceClimb)
    : CTaskSimple(),
      m_bIsFinished(false),
      m_bChangeAnimation(false),
      m_bChangePosition(false),
      m_bInvalidClimb(false),
      m_pClimbEnt(pClimbEnt),
      m_pAnim(NULL)
{
    CWidgetHelpText::ConditionSatisfied(0x400);

    if (m_pClimbEnt)
        m_pClimbEnt->RegisterReference(&m_pClimbEnt);

    m_vecHandholdPos = vecTarget;
    m_fHandholdHeading = fHeading;
    m_nSurfaceType = nSurfaceType;

    m_nHeightForAnim = nHeight;

    m_bForceClimb = bForceClimb;

    m_nHeightForPos = 0;
    m_nFallAfterVault = -1;
    m_nGetToPosCounter = 0;
}

CTaskSimpleClimb::~CTaskSimpleClimb()
{
    if (m_pClimbEnt)
        m_pClimbEnt->CleanUpOldReference(&m_pClimbEnt);

    if (m_pAnim)
    {
        m_pAnim->SetDeleteCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
        m_pAnim = NULL;
    }
}

void CTaskSimpleClimb::DeleteAnimClimbCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleClimb *pTask = (CTaskSimpleClimb *)pData;
    pTask->m_pAnim = NULL;
}

CTaskSimpleJetPack::CTaskSimpleJetPack(const CVector *pTargetPos, float fCruiseHeight, int32 nHoverTime,
                                       CEntity *pTargetEnt)
    : CTaskSimple(),
      m_bIsFinished(false),
      m_bAddedIdleAnim(false),
      m_bAnimsReferenced(false),
      m_bAttackButtonPressed(false),
      m_bSwitchedWeapons(false),
      m_nThrustStop(0),
      m_nThrustFwd(0),
      m_fThrustStrafe(0.0f),
      m_fThrustAngle(0.0f),
      m_fLegSwingFwd(0.0f),
      m_fLegSwingSide(0.0f),
      m_fLegTwist(0.0f),
      m_fLegSwingFwdSpeed(0.0f),
      m_fLegSwingSideSpeed(0.0f),
      m_fLegTwistSpeed(0.0f),
      m_vecOldSpeed(0.0f, 0.0f, 0.0f),
      m_fOldHeading(0.0f),
      m_pJetPackClump(NULL),
      m_pAnim(NULL),
      m_vecTargetPos(0.0f, 0.0f, 0.0f),
      m_fCruiseHeight(fCruiseHeight),
      m_nHoverTime(nHoverTime),
      m_nStartHover(0),
      m_pTargetEnt(pTargetEnt)
{
    if (m_pTargetEnt)
        m_pTargetEnt->RegisterReference(&m_pTargetEnt);

    if (pTargetPos)
        m_vecTargetPos = *pTargetPos;

    m_pFxSysL = NULL;
    m_pFxSysR = NULL;
}

CTaskSimpleJetPack::~CTaskSimpleJetPack()
{
    if (m_pJetPackClump)
    {
        CClumpModelInfo *pModelInfo = CVisibilityPlugins::GetClumpModelInfo(m_pJetPackClump);
        pModelInfo->RemoveRef();
        RpAtomic *pAtomic = GetFirstAtomic(m_pJetPackClump);
        if (pAtomic && RpSkinGeometryGetSkin(RpAtomicGetGeometry(pAtomic)))
            RpClumpForAllAtomics(m_pJetPackClump, AtomicRemoveAnimFromSkinCB, NULL);
        RpClumpDestroy(m_pJetPackClump);
        m_pJetPackClump = NULL;
    }
    StopJetPackEffect();

    if (m_pTargetEnt)
        m_pTargetEnt->CleanUpOldReference(&m_pTargetEnt);
}

void CTaskSimpleJetPack::StopJetPackEffect()
{
    if (m_pFxSysL)
    {
        m_pFxSysL->Kill();
        m_pFxSysL = NULL;
    }
    if (m_pFxSysR)
    {
        m_pFxSysR->Kill();
        m_pFxSysR = NULL;
    }
}

CTaskComplexStuckInAir::CTaskComplexStuckInAir()
    : CTaskComplex()
{
}

CTaskComplexStuckInAir::~CTaskComplexStuckInAir()
{
}
