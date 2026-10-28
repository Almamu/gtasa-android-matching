// Draft (chunk #168): 44 functions (about 14.9 KB) aren't written yet, mostly the big ones: every
// CTaskComplexGoToCarDoorAndStandStill sub-task function and ComputeRouteToDoor; ProcessPed of SetPedInAsPassenger,
// SetPedInAsDriver, GetOut, JumpOut, ForcePedOut, SetPedOut, SlowDragPedOut, SlowBeDraggedOut, SetPedSlowDraggedOut,
// BikeJacked, FallOut, CreateCarAndGetIn, WaitUntilPedIsOutCar and WaitUntilPedIsInCar; GetOut's ComputeAnimID and
// StartAnim; JumpOut's SetPedPosition; SlowDragPedOut's and SlowBeDraggedOut's MakeAbortable, ComputeAnimID,
// StartAnim (and SlowDragPedOut's finish callback, SlowBeDraggedOut's SetPedPosition);
// CTaskSimpleCarSetPedOut::PositionPedOutOfCollision; the sub-task functions of CTaskComplexCarSlowBeDraggedOut(AndStandUp)
// and CTaskComplexGoToBoatSteeringWheel (with ComputeTargetPos); CTaskComplexCarSlowBeDraggedOut's MakeAbortable and
// PreparePedForVehicleExit; SayJacking. Written but not matching: CTaskSimpleSetPedAsAutoDriver::ProcessPed (the
// original stores m_nVehicleFlags' first two words together when it sets bEngineOn from bEngineBroken).
#include "TaskCarAccessories.h"
#include "TaskCarUtils.h"
#include "TaskAnims.h"
#include "TaskBasic.h"
#include "TaskGoTo.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimManager.h"
#include "../Control/Route.h"
#include "../Control/carctrl.h"
#include "../Control/cheat.h"
#include "../Control/script.h"
#include "../Core/Pools.h"
#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Core/Physical.h"
#include "../Core/player.h"
#include "../Event/Events.h"
#include "../Maths/matrix.h"
#include "../Peds/Ped.h"
#include "../Peds/PedType.h"
#include "../Peds/pedplacement.h"
#include "../Core/Pad.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/DamageMgr.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/VehicleAnimGroupData.h"

float BMX_PUSHOFF_FORCE_MULT = 0.01f;
float BMX_PUSHOFF_START_FRAME = 10.0f;

const float CTaskComplexGoToCarDoorAndStandStill::ms_fTargetRadius = 0.5f;
const float CTaskComplexGoToCarDoorAndStandStill::ms_fSlowDownDistance = 4.0f;
const float CTaskComplexGoToCarDoorAndStandStill::ms_fMaxSeekDistance = 50.0f;
const int CTaskComplexGoToCarDoorAndStandStill::ms_iMaxSeekTime = 30000;
const float CTaskComplexGoToCarDoorAndStandStill::ms_fSmallDistSq = 0.01f;

CTaskComplexGoToCarDoorAndStandStill::CTaskComplexGoToCarDoorAndStandStill(
    CVehicle *pTargetVehicle, const int iMoveState, const bool bIsDriver, const int iTargetSeat,
    const float fTargetRadius, const float fSlowDownDistance, const float fMaxSeekDistance, const int iMaxSeekTime)
    : m_pTargetVehicle(pTargetVehicle),
      m_iMoveState(iMoveState),
      m_bIsDriver(bIsDriver),
      m_fTargetRadius(fTargetRadius),
      m_fSlowDownDistance(fSlowDownDistance),
      m_fMaxSeekDistance(fMaxSeekDistance),
      m_iMaxSeekTime(iMaxSeekTime),
      m_iTargetDoor(0),
      m_vTarget(0.0f, 0.0f, 0.0f),
      m_iTargetSeat(iTargetSeat),
      m_bTryingToEnterInWater(false),
      m_bAchievedTargetDoor(false),
      m_RouteToDoor(NULL)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskComplexGoToCarDoorAndStandStill::~CTaskComplexGoToCarDoorAndStandStill()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_RouteToDoor)
        delete m_RouteToDoor;
}

bool CTaskComplexGoToCarDoorAndStandStill::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (m_bTryingToEnterInWater && m_pSubTask && m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_PAUSE && pEvent &&
        (pEvent->GetEventType() == CEventTypes::EVENT_IN_WATER || pEvent->GetEventType() == CEventTypes::EVENT_IN_AIR))
        return false;
    return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
}

bool CTaskComplexGoToCarDoorAndStandStill::IsVehicleInRange(const CPed &ped) const
{
    CVector vDiff = m_pTargetVehicle->GetPosition() - ped.GetPosition();
    return vDiff.MagnitudeSqr() < m_fMaxSeekDistance * m_fMaxSeekDistance;
}

const float CTaskSimpleCarAlign::ms_fMinHeightForJump = 4.4f;

CTaskSimpleCarAlign::CTaskSimpleCarAlign(CVehicle *pTargetVehicle, const CVector &vTargetDoorPos, const int iTargetDoor,
                                         CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_vTargetDoorPos(vTargetDoorPos),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarAlign::~CTaskSimpleCarAlign()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarAlign::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    return false;
}

bool CTaskSimpleCarAlign::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!m_pAnim)
    {
        FixHeading(pPed);
        StartAnim(pPed);
    }
    return false;
}

void CTaskSimpleCarAlign::FixHeading(CPed *pPed)
{
    if (m_pTargetVehicle && m_pTargetVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
    {
        bool bIsLeftDoor = false;
        if (m_iTargetDoor == CAR_DOOR_LF || m_iTargetDoor == CAR_DOOR_LR)
            bIsLeftDoor = true;
        CVector vCar = m_pTargetVehicle->GetMatrix().GetRight();
        if (bIsLeftDoor)
            vCar *= -1.0f;
        const float fDot = DotProduct(vCar, pPed->GetForward());
        if (fDot > 0.0f && fDot < 0.1f)
        {
            CVector vPed = pPed->GetForward();
            const float alpha = DotProduct(vPed, vCar);
            CVector APrime = vCar;
            APrime *= alpha;
            CVector B;
            B.FromSubtract(pPed->GetForward(), APrime);
            CVector vForward;
            vForward.FromSubtract(B, APrime);
            float fDesiredHeading = CGeneral::GetRadianAngleBetweenPoints(vForward.x, vForward.y, 0.0f, 0.0f);
            fDesiredHeading = CGeneral::LimitRadianAngle(fDesiredHeading);
            pPed->SetCurrentHeading(fDesiredHeading);
            pPed->SetDesiredHeading(fDesiredHeading);
        }
    }
}

void CTaskSimpleCarAlign::StartAnim(const CPed *pPed)
{
    CVector vecDoorPos = CCarEnterExit::GetPositionToOpenCarDoor(*m_pTargetVehicle, m_iTargetDoor);
    float fHeight = vecDoorPos.z - pPed->GetPosition().z;
    fHeight = CMaths::Max(fHeight, 0.0f);
    int animID;
    if (m_iTargetDoor == CAR_DOOR_LF || m_iTargetDoor == CAR_DOOR_LR)
    {
        if (fHeight > ms_fMinHeightForJump)
            animID = ANIM_VEH_ALIGNHI_LHS;
        else
            animID = ANIM_VEH_ALIGN_LHS;
    }
    else
    {
        if (fHeight > ms_fMinHeightForJump)
            animID = ANIM_VEH_ALIGNHI_RHS;
        else
            animID = ANIM_VEH_ALIGN_RHS;
    }
    int animGroup = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animID);
    m_pAnim =
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroup, (AnimationId)animID, 4.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarAlignCB, this);
}

bool CTaskSimpleCarAlign::SetPedPosition(CPed *pPed)
{
    CVector realDoorPos = CCarEnterExit::GetPositionToOpenCarDoor(*m_pTargetVehicle, m_iTargetDoor);
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarAlign::FinishAnimCarAlignCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarAlign *pTask = (CTaskSimpleCarAlign *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

CTaskSimpleCarOpenDoorFromOutside::CTaskSimpleCarOpenDoorFromOutside(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                                     CTaskUtilityLineUpPedWithCar *pUtility,
                                                                     const bool bQuitAfterOpeningDoor)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility),
      m_bQuitAfterOpeningDoor(bQuitAfterOpeningDoor),
      m_bHasSetCanPlayerExitCarFlag(false),
      m_fDoorStartRatio(0.0f)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarOpenDoorFromOutside::~CTaskSimpleCarOpenDoorFromOutside()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
    if (m_bHasSetCanPlayerExitCarFlag)
    {
        m_bHasSetCanPlayerExitCarFlag = false;
        FindPlayerPed(-1)->m_nPedFlags.bCanExitCar = true;
    }
}

bool CTaskSimpleCarOpenDoorFromOutside::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        if (m_pTargetVehicle)
        {
            int animGroup;
            int animID;
            ComputeAnimID(animGroup, animID);
            m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroup, animID, 1.0f);
        }
        if (m_bHasSetCanPlayerExitCarFlag)
        {
            m_bHasSetCanPlayerExitCarFlag = false;
            FindPlayerPed(-1)->m_nPedFlags.bCanExitCar = true;
        }
        return true;
    }
    return false;
}

bool CTaskSimpleCarOpenDoorFromOutside::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!CVehicleAnimGroupData::DoOpenDoorBeforeGettingIn(m_pTargetVehicle->pHandling->AnimGroup))
    {
        int animGroupId, animId;
        ComputeAnimID(animGroupId, animId);
        m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroupId, animId, 1.0f);
        return true;
    }
    if (!m_pAnim)
    {
        m_fDoorStartRatio = m_pTargetVehicle->GetDooorAngleOpenRatio((uint32)m_iTargetDoor);
        StartAnim(pPed);
        if (m_pTargetVehicle && m_pTargetVehicle->pDriver && m_pTargetVehicle->pDriver->IsPlayer() &&
            m_bQuitAfterOpeningDoor && pPed->GetPedType() == PEDTYPE_COP)
        {
            m_pTargetVehicle->pDriver->m_nPedFlags.bCanExitCar = false;
            m_bHasSetCanPlayerExitCarFlag = true;
        }
    }
    float fTimeToBeginOpenDoor;
    float fTimeToEndOpenDoor;
    CVehicleAnimGroupData::ComputeProcessDoorTimes(m_pTargetVehicle->pHandling->AnimGroup, 0, fTimeToBeginOpenDoor,
                                                   fTimeToEndOpenDoor);
    const float fCurrTime = m_pAnim->GetCurrentTime();
    if (fCurrTime < fTimeToBeginOpenDoor && m_pTargetVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
    {
        eDoors DoorId;
        switch (m_iTargetDoor)
        {
        case CAR_DOOR_LF:
            DoorId = FRONT_LEFT_DOOR;
            break;
        case CAR_DOOR_LR:
            DoorId = REAR_LEFT_DOOR;
            break;
        case CAR_DOOR_RF:
            DoorId = FRONT_RIGHT_DOOR;
            break;
        case CAR_DOOR_RR:
            DoorId = REAR_RIGHT_DOOR;
            break;
        }
        const float fRatio = (1.0f - fCurrTime / fTimeToBeginOpenDoor) * m_fDoorStartRatio;
        m_pTargetVehicle->OpenDoor(pPed, m_iTargetDoor, DoorId, fRatio, false);
    }
    else
    {
        const int animGroup =
            CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, m_pAnim->GetAnimId());
        m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroup, m_pAnim->GetAnimId(),
                                          m_pAnim->GetCurrentTime());
    }
    return false;
}

bool CTaskSimpleCarOpenDoorFromOutside::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarOpenDoorFromOutside::ComputeAnimID(int &animGroup, int &animID) const
{
    switch (m_iTargetDoor)
    {
    case CAR_DOOR_LF:
        animID = ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS;
        break;
    case CAR_DOOR_LR:
        animID = ANIM_VEH_OPEN_OUTSIDE_REAR_LHS;
        break;
    case CAR_DOOR_RF:
        animID = ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS;
        break;
    case CAR_DOOR_RR:
        animID = ANIM_VEH_OPEN_OUTSIDE_REAR_RHS;
        break;
    }
    animGroup = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animID);
}

void CTaskSimpleCarOpenDoorFromOutside::StartAnim(const CPed *pPed)
{
    int animGroup;
    int animID;
    ComputeAnimID(animGroup, animID);
    m_pAnim =
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroup, (AnimationId)animID, 4.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarOpenDoorFromOutsideCB, this);
}

void CTaskSimpleCarOpenDoorFromOutside::FinishAnimCarOpenDoorFromOutsideCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarOpenDoorFromOutside *pTask = (CTaskSimpleCarOpenDoorFromOutside *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
    int animGroup;
    int animID;
    pTask->ComputeAnimID(animGroup, animID);
    pTask->m_pTargetVehicle->ProcessOpenDoor(NULL, pTask->m_iTargetDoor, animGroup, animID, 1.0f);
}

CTaskSimpleCarOpenLockedDoorFromOutside::CTaskSimpleCarOpenLockedDoorFromOutside(CVehicle *pTargetVehicle,
                                                                                 const int iTargetDoor,
                                                                                 CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarOpenLockedDoorFromOutside::~CTaskSimpleCarOpenLockedDoorFromOutside()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarOpenLockedDoorFromOutside::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    return false;
}

bool CTaskSimpleCarOpenLockedDoorFromOutside::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!m_pAnim)
        StartAnim(pPed);
    return false;
}

bool CTaskSimpleCarOpenLockedDoorFromOutside::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarOpenLockedDoorFromOutside::StartAnim(const CPed *pPed)
{
    int animID;
    if (m_iTargetDoor == CAR_DOOR_LF || m_iTargetDoor == CAR_DOOR_LR)
        animID = ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS;
    else
        animID = ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS;
    int animGroup = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animID);
    m_pAnim =
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroup, (AnimationId)animID, 4.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarOpenLockedDoorFromOutsideCB, this);
}

void CTaskSimpleCarOpenLockedDoorFromOutside::FinishAnimCarOpenLockedDoorFromOutsideCB(CAnimBlendAssociation *pAnim,
                                                                                       void *pData)
{
    CTaskSimpleCarOpenLockedDoorFromOutside *pTask = (CTaskSimpleCarOpenLockedDoorFromOutside *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

CTaskSimplePickUpBike::CTaskSimplePickUpBike(CVehicle *pTargetVehicle, const int iTargetDoor,
                                             CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimplePickUpBike::~CTaskSimplePickUpBike()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimplePickUpBike::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        ((CBike *)m_pTargetVehicle)->m_nBikeFlags.bGettingPickedUp = false;
        return true;
    }
    return false;
}

bool CTaskSimplePickUpBike::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!m_pAnim)
        StartAnim(pPed);
    if (!((CBike *)m_pTargetVehicle)->m_nBikeFlags.bGettingPickedUp && m_pAnim)
    {
        if ((m_pAnim->GetAnimId() == ANIM_VEH_ALIGN_LHS || m_pAnim->GetAnimId() == ANIM_VEH_ALIGN_RHS) &&
            m_pAnim->GetCurrentTime() > 0.4667f)
            ((CBike *)m_pTargetVehicle)->m_nBikeFlags.bGettingPickedUp = true;
        else if ((m_pAnim->GetAnimId() == ANIM_VEH_ALIGNHI_LHS || m_pAnim->GetAnimId() == ANIM_VEH_ALIGNHI_RHS) &&
                 m_pAnim->GetCurrentTime() > 0.4667f)
            ((CBike *)m_pTargetVehicle)->m_nBikeFlags.bGettingPickedUp = true;
    }
    return false;
}

bool CTaskSimplePickUpBike::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimplePickUpBike::StartAnim(const CPed *pPed)
{
    int animID;
    if (m_iTargetDoor == CAR_DOOR_LF || m_iTargetDoor == CAR_DOOR_LR)
    {
        if (m_pTargetVehicle->GetMatrix().GetRight().z > 0.0f)
            animID = ANIM_VEH_ALIGN_LHS;
        else
            animID = ANIM_VEH_ALIGNHI_LHS;
    }
    else
    {
        if (m_pTargetVehicle->GetMatrix().GetRight().z < 0.0f)
            animID = ANIM_VEH_ALIGN_RHS;
        else
            animID = ANIM_VEH_ALIGNHI_RHS;
    }
    int animGroup = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animID);
    m_pAnim =
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroup, (AnimationId)animID, 8.0f);
    m_pAnim->SetFinishCallback(FinishAnimPickUpBikeCB, this);
}

void CTaskSimplePickUpBike::FinishAnimPickUpBikeCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimplePickUpBike *pTask = (CTaskSimplePickUpBike *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

CTaskSimpleCarCloseDoorFromInside::CTaskSimpleCarCloseDoorFromInside(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                                     CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarCloseDoorFromInside::~CTaskSimpleCarCloseDoorFromInside()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarCloseDoorFromInside::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        if (m_pTargetVehicle)
        {
            int animGroup;
            int animID;
            ComputeAnimID(animGroup, animID);
            m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroup, animID, 1.0f);
        }
    }
    return false;
}

bool CTaskSimpleCarCloseDoorFromInside::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!CVehicleAnimGroupData::DoCloseDoorAfterGettingIn(m_pTargetVehicle->pHandling->AnimGroup))
    {
        int animGroupId, animId;
        ComputeAnimID(animGroupId, animId);
        m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroupId, animId, 1.0f);
        return true;
    }
    if (!m_pAnim)
    {
        if (pPed->GetPedState() == PED_ARRESTED)
            return true;
        StartAnim(pPed);
    }
    const int animGroupId =
        CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, m_pAnim->GetAnimId());
    m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroupId, m_pAnim->GetAnimId(),
                                      m_pAnim->GetCurrentTime());
    return false;
}

bool CTaskSimpleCarCloseDoorFromInside::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarCloseDoorFromInside::ComputeAnimID(int &animGroupId, int &animId) const
{
    switch (m_iTargetDoor)
    {
    case CAR_DOOR_LF:
        animId = ANIM_VEH_CLOSE_INSIDE_FRONT_LHS;
        break;
    case CAR_DOOR_LR:
        animId = ANIM_VEH_CLOSE_INSIDE_REAR_LHS;
        break;
    case CAR_DOOR_RF:
        animId = ANIM_VEH_CLOSE_INSIDE_FRONT_RHS;
        break;
    case CAR_DOOR_RR:
        animId = ANIM_VEH_CLOSE_INSIDE_REAR_RHS;
        break;
    }
    animGroupId = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animId);
}

void CTaskSimpleCarCloseDoorFromInside::StartAnim(const CPed *pPed)
{
    int animGroupID;
    int animID;
    ComputeAnimID(animGroupID, animID);
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroupID, (AnimationId)animID,
                                           1000.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarCloseDoorFromInsideCB, this);
}

void CTaskSimpleCarCloseDoorFromInside::FinishAnimCarCloseDoorFromInsideCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarCloseDoorFromInside *pTask = (CTaskSimpleCarCloseDoorFromInside *)pData;
    pTask->m_bIsFinished = true;
    if (pTask->m_pTargetVehicle)
    {
        int animGroup;
        int animID;
        pTask->ComputeAnimID(animGroup, animID);
        pTask->m_pTargetVehicle->ProcessOpenDoor(NULL, pTask->m_iTargetDoor, animGroup, animID, 1.0f);
    }
    if (pTask->m_pAnim)
        pTask->m_pAnim->SetBlendDelta(-1000.0f);
    pTask->m_pAnim = NULL;
}

CTaskSimpleCarCloseDoorFromOutside::CTaskSimpleCarCloseDoorFromOutside(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                                       CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarCloseDoorFromOutside::~CTaskSimpleCarCloseDoorFromOutside()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarCloseDoorFromOutside::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        if (m_pTargetVehicle)
        {
            int animGroup;
            int animID;
            ComputeAnimID(animGroup, animID);
            m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroup, animID, 1.0f);
        }
        return true;
    }
    return false;
}

bool CTaskSimpleCarCloseDoorFromOutside::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!CVehicleAnimGroupData::DoCloseDoorAfterGettingOut(m_pTargetVehicle->pHandling->AnimGroup))
        return true;
    if (!m_pAnim)
    {
        StartAnim(pPed);
        if (!m_pAnim)
            return true;
    }
    int animGroupId, animId;
    ComputeAnimID(animGroupId, animId);
    m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroupId, animId, m_pAnim->GetCurrentTime());
    return false;
}

bool CTaskSimpleCarCloseDoorFromOutside::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarCloseDoorFromOutside::StartAnim(const CPed *pPed)
{
    bool bEngineOnFire = false;
    CVector vecRoadHeight = pPed->GetPosition();
    CPedPlacement::FindZCoorForPed(&vecRoadHeight);
    if (vecRoadHeight.z < pPed->GetPosition().z - 1.0f)
    {
        m_bIsFinished = true;
        return;
    }
    m_pTargetVehicle->m_nNoOfStaticFrames = 0;
    m_pTargetVehicle->m_vecMoveSpeed += CVector(0.001f, 0.001f, 0.001f);
    m_pTargetVehicle->m_vecTurnSpeed += CVector(0.001f, 0.001f, 0.001f);
    if (pPed->IsPlayer())
    {
        CPad *pPad;
        switch (pPed->GetPedType())
        {
        case PEDTYPE_PLAYER1:
            pPad = CPad::GetPad(0);
            break;
        case PEDTYPE_PLAYER2:
            pPad = CPad::GetPad(1);
            break;
        default:
            pPad = NULL;
            break;
        }
        if (m_pTargetVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        {
            if (((CAutomobile *)m_pTargetVehicle)->Damage.GetEngineStatus() > 224)
                bEngineOnFire = true;
        }
        if ((!pPad->IsDisabled() && m_pTargetVehicle->m_eDoorLockState != CARLOCK_FORCE_SHUT_DOORS &&
             (pPad->GetTarget(false) || pPad->GetLeftStickX() || pPad->GetLeftStickY() || pPad->GetDPadUp() ||
              pPad->GetDPadDown() || pPad->GetDPadLeft() || pPad->GetDPadRight())) ||
            m_pTargetVehicle->m_pFire || bEngineOnFire)
        {
            if (m_pTargetVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
            {
                if (((CAutomobile *)m_pTargetVehicle)->Damage.GetDoorStatus(m_iTargetDoor) == 0 ||
                    ((CAutomobile *)m_pTargetVehicle)->Damage.GetDoorStatus(m_iTargetDoor) == 2)
                {
                    uint32 nStatus = ((CAutomobile *)m_pTargetVehicle)->Damage.GetDoorStatus(m_iTargetDoor) + 1;
                    ((CAutomobile *)m_pTargetVehicle)->Damage.SetDoorStatus(m_iTargetDoor, nStatus);
                }
            }
            m_bIsFinished = true;
            return;
        }
    }
    int animGroupId, animId;
    ComputeAnimID(animGroupId, animId);
    m_pAnim = CAnimManager::AddAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroupId, (AnimationId)animId);
    m_pAnim->SetFinishCallback(FinishAnimCarCloseDoorFromOutsideCB, this);
}

void CTaskSimpleCarCloseDoorFromOutside::ComputeAnimID(int &animGroupId, int &animId)
{
    switch (m_iTargetDoor)
    {
    case CAR_DOOR_LF:
        animId = ANIM_VEH_CLOSE_OUTSIDE_FRONT_LHS;
        break;
    case CAR_DOOR_LR:
        animId = ANIM_VEH_CLOSE_OUTSIDE_REAR_LHS;
        break;
    case CAR_DOOR_RF:
        animId = ANIM_VEH_CLOSE_OUTSIDE_FRONT_RHS;
        break;
    case CAR_DOOR_RR:
        animId = ANIM_VEH_CLOSE_OUTSIDE_REAR_RHS;
        break;
    }
    animGroupId = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animId);
}

void CTaskSimpleCarCloseDoorFromOutside::FinishAnimCarCloseDoorFromOutsideCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarCloseDoorFromOutside *pTask = (CTaskSimpleCarCloseDoorFromOutside *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

CTaskSimpleCarGetIn::CTaskSimpleCarGetIn(CVehicle *pTargetVehicle, const int iTargetDoor,
                                         CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarGetIn::~CTaskSimpleCarGetIn()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarGetIn::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    return false;
}

bool CTaskSimpleCarGetIn::ProcessPed(CPed *pPed)
{
    if (!m_pTargetVehicle)
        return true;
    if (m_bIsFinished)
    {
        pPed->RemoveWeaponWhenEnteringVehicle(0);
        if (CCheat::IsCheatActive(CCheat::VEHICLEOFDEATH_CHEAT) && pPed->IsPlayer() && m_pTargetVehicle)
        {
            m_pTargetVehicle->m_nPhysicalFlags.bIgnoresExplosions = true;
            m_pTargetVehicle->m_nPhysicalFlags.bNotDamagedByBullets = true;
            m_pTargetVehicle->m_nVehicleFlags.bCanBeDamaged = false;
        }
        return true;
    }
    if (!m_pAnim)
        StartAnim(pPed);
    if (m_pTargetVehicle->GetVehicleType() == VEHICLE_TYPE_BMX && m_pAnim && m_pAnim->IsFlagSet(ASSOC_RUNNING) &&
        (m_pAnim->GetAnimId() == ANIM_VEH_GETIN_FRONT_LHS || m_pAnim->GetAnimId() == ANIM_VEH_GETIN_FRONT_RHS ||
         m_pAnim->GetAnimId() == ANIM_VEH_GETIN_REAR_LHS || m_pAnim->GetAnimId() == ANIM_VEH_GETIN_REAR_RHS) &&
        m_pAnim->GetCurrentTime() > BMX_PUSHOFF_START_FRAME / 30.0f)
    {
        float fPushForce = BMX_PUSHOFF_FORCE_MULT * m_pTargetVehicle->m_fMass * CTimer::GetTimeStep();
        m_pTargetVehicle->ApplyMoveForce(fPushForce * m_pTargetVehicle->GetMatrix().GetForward());
    }
    return false;
}

bool CTaskSimpleCarGetIn::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarGetIn::StartAnim(const CPed *pPed)
{
    int animID = ANIM_VEH_GETIN_FRONT_LHS;
    switch (m_iTargetDoor)
    {
    case CAR_DOOR_RF:
        animID = ANIM_VEH_GETIN_FRONT_RHS;
        break;
    case CAR_DOOR_RR:
        animID = ANIM_VEH_GETIN_REAR_RHS;
        break;
    case CAR_DOOR_LR:
        animID = ANIM_VEH_GETIN_REAR_LHS;
        break;
    case CAR_WINDSCREEN:
        animID = ANIM_VEH_GETIN_WINDOW;
        break;
    }
    int animGroup = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animID);
    if (animGroup == ANIM_VEH_CONVERTIBLE && m_iTargetDoor == CAR_DOOR_LF &&
        (m_pTargetVehicle->IsDoorMissing((uint32)m_iTargetDoor) ||
         !m_pTargetVehicle->IsDoorClosed((uint32)m_iTargetDoor)))
        animGroup = ANIM_VEH_STD;
    m_pAnim =
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroup, (AnimationId)animID, 4.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarGetInCB, this);
}

float CTaskSimpleCarGetIn::GetPositionInAnim()
{
    if (m_bIsFinished)
        return 1.0f;
    if (!m_pAnim)
        return 0.0f;
    return m_pAnim->GetCurrentTime() / m_pAnim->GetTotalTime();
}

void CTaskSimpleCarGetIn::FinishAnimCarGetInCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarGetIn *pTask = (CTaskSimpleCarGetIn *)pData;
    pTask->m_bIsFinished = true;
    if (pTask->m_pAnim)
        pTask->m_pAnim->SetBlendDelta(-1000.0f);
    pTask->m_pAnim = NULL;
}

CTaskSimpleCarShuffle::CTaskSimpleCarShuffle(CVehicle *pTargetVehicle, const int iTargetDoor,
                                             CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarShuffle::~CTaskSimpleCarShuffle()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarShuffle::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    return false;
}

bool CTaskSimpleCarShuffle::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (!m_pAnim)
        StartAnim(pPed);
    return false;
}

bool CTaskSimpleCarShuffle::SetPedPosition(CPed *pPed)
{
    if (pPed->m_nPedFlags.bInVehicle)
    {
        if (m_pAnim && m_pAnim->GetBlendAmount() > 0.9f)
            m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
        else
            pPed->SetPedPositionInCar();
    }
    else
        m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

void CTaskSimpleCarShuffle::StartAnim(const CPed *pPed)
{
    int animId = ANIM_VEH_SHUFFLE_RHS;
    int animGroupId = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animId);
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroupId, (AnimationId)animId,
                                           1000.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarShuffleCB, this);
}

void CTaskSimpleCarShuffle::FinishAnimCarShuffleCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarShuffle *pTask = (CTaskSimpleCarShuffle *)pData;
    if (pTask->m_pAnim)
        pTask->m_pAnim->SetBlendDelta(-1000.0f);
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

CTaskSimpleCarWaitToSlowDown::CTaskSimpleCarWaitToSlowDown(CVehicle *pTargetVehicle, const int iSlowType)
    : m_pTargetVehicle(pTargetVehicle),
      m_iSlowType(iSlowType)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarWaitToSlowDown::~CTaskSimpleCarWaitToSlowDown()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskSimpleCarWaitToSlowDown::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
        return true;
    if (iPriority == ABORT_PRIORITY_URGENT && pEvent && pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE &&
        ((CEventDamage *)pEvent)->HasKilledPed() && ((CEventDamage *)pEvent)->m_bWitnessedFirstHand)
        return true;
    m_iSlowType = 2;
    return false;
}

bool CTaskSimpleCarWaitToSlowDown::SetPedPosition(CPed *pPed)
{
    if (m_pTargetVehicle)
        pPed->SetPedPositionInCar();
    return true;
}

bool CTaskSimpleCarWaitToSlowDown::ProcessPed(CPed *pPed)
{
    if (!m_pTargetVehicle)
        return true;
    if (m_iSlowType == 2)
        return true;
    if (m_pTargetVehicle->pDriver && !m_pTargetVehicle->pDriver->IsPlayer() && m_pTargetVehicle->pDriver == pPed)
    {
        m_pTargetVehicle->AutoPilot.CruiseSpeed = 0;
        m_pTargetVehicle->AutoPilot.Mission = 0;
    }
    bool bReturnValue = false;
    switch (m_iSlowType)
    {
    case 0:
        bReturnValue = m_pTargetVehicle->CanPedStepOutCar(false) || m_pTargetVehicle->CanPedJumpOutCar(pPed);
        break;
    case 1:
        bReturnValue = m_pTargetVehicle->CanPedStepOutCar(false);
        break;
    }
    return bReturnValue;
}

CTaskSimpleCarWaitForDoorNotToBeInUse::CTaskSimpleCarWaitForDoorNotToBeInUse(CVehicle *pTargetVehicle,
                                                                             const int iTargetDoor,
                                                                             const int iTargetDoorOpposite)
    : m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_iTargetDoorOpposite(iTargetDoorOpposite)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarWaitForDoorNotToBeInUse::~CTaskSimpleCarWaitForDoorNotToBeInUse()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskSimpleCarWaitForDoorNotToBeInUse::IsValidTargetDoor(const int iTargetDoor)
{
    return iTargetDoor == CAR_DOOR_RF || iTargetDoor == CAR_DOOR_RR || iTargetDoor == CAR_DOOR_LF ||
           iTargetDoor == CAR_DOOR_LR || iTargetDoor == CAR_WINDSCREEN;
}

bool CTaskSimpleCarWaitForDoorNotToBeInUse::ProcessPed(CPed *pPed)
{
    if (!m_pTargetVehicle)
        return true;
    return !CCarEnterExit::IsCarDoorInUse(*m_pTargetVehicle, m_iTargetDoor, m_iTargetDoorOpposite);
}

bool CTaskSimpleCarWaitForDoorNotToBeInUse::SetPedPosition(CPed *pPed)
{
    if (m_pTargetVehicle && m_pTargetVehicle == pPed->m_pMyVehicle && pPed->m_nPedFlags.bInVehicle)
        pPed->SetPedPositionInCar();
    return true;
}

void CTaskSimpleCarWaitForDoorNotToBeInUse::CheckDoorsFreeOfPeds(const CVehicle &vehicle, const int iTargetDoor,
                                                                 bool &bQuit, bool &bWait)
{
    switch (iTargetDoor)
    {
    case CAR_DOOR_LF:
        if (vehicle.m_nGettingInFlags & 1)
            bQuit = true;
        if (vehicle.m_nGettingOutFlags & 1)
            bWait = true;
        break;
    case CAR_DOOR_LR:
        if (vehicle.m_nGettingInFlags & 2)
            bQuit = true;
        if (vehicle.m_nGettingOutFlags & 2)
            bWait = true;
        break;
    case CAR_DOOR_RF:
        if (vehicle.m_nGettingInFlags & 4)
            bQuit = true;
        if (vehicle.m_nGettingOutFlags & 4)
            bWait = true;
        break;
    case CAR_DOOR_RR:
        if (vehicle.m_nGettingInFlags & 8)
            bQuit = true;
        if (vehicle.m_nGettingOutFlags & 8)
            bWait = true;
        break;
    }
}

CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse(
    CVehicle *pTargetVehicle, const int iTargetDoor, const CVector &vTarget, const int iMoveState)
    : m_pTaskGoToPoint(new CTaskSimpleGoToPoint(iMoveState, vTarget, CTaskSimpleGoTo::ms_fTargetRadius, false, false)),
      m_pTaskWaitForDoor(new CTaskSimpleCarWaitForDoorNotToBeInUse(pTargetVehicle, iTargetDoor, 0))
{
}

CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::~CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse()
{
    if (m_pTaskGoToPoint)
        delete m_pTaskGoToPoint;
    if (m_pTaskWaitForDoor)
        delete m_pTaskWaitForDoor;
}

CTask *CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::Clone() const
{
    return new CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse(
        m_pTaskWaitForDoor->GetTargetVehicle(), m_pTaskWaitForDoor->m_iTargetDoor, m_pTaskGoToPoint->GetTarget(),
        m_pTaskGoToPoint->GetMoveState());
}

bool CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::ProcessPed(CPed *pPed)
{
    CVector vTarget;
    ComputeTarget(vTarget);
    m_pTaskGoToPoint->SetTarget(vTarget, CTaskSimpleGoTo::ms_fTargetRadius, false);
    if (m_pTaskGoToPoint->ProcessPed(pPed) == true)
    {
        CTaskSimpleStandStill taskStandStill(-1, false, false, 8.0f);
        taskStandStill.ProcessPed(pPed);
        return true;
    }
    return m_pTaskWaitForDoor->ProcessPed(pPed);
}

void CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::ComputeTarget(CVector &vTarget) const
{
    const CVector vPosToOpenDoor = CCarEnterExit::GetPositionToOpenCarDoor(*m_pTaskWaitForDoor->GetTargetVehicle(),
                                                                           m_pTaskWaitForDoor->m_iTargetDoor);
    const CVector vVehiclePos = m_pTaskWaitForDoor->GetTargetVehicle()->GetPosition();
    CVector vDir;
    vDir.FromSubtract(vPosToOpenDoor, vVehiclePos);
    vDir *= 2.0f;
    vTarget.FromAdd(vVehiclePos, vDir);
}

// CTaskSimpleCarSetPedInAsPassenger

CTaskSimpleCarSetPedInAsPassenger::CTaskSimpleCarSetPedInAsPassenger(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                                     CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility),
      m_bWarpingInToCar(false),
      m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarSetPedInAsPassenger::~CTaskSimpleCarSetPedInAsPassenger()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

// CTaskSimpleCarSetPedInAsDriver

CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle *pTargetVehicle,
                                                               CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_pUtility(pUtility),
      m_bWarpingInToCar(false),
      m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarSetPedInAsDriver::~CTaskSimpleCarSetPedInAsDriver()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

// CTaskSimpleCarGetOut

CTaskSimpleCarGetOut::CTaskSimpleCarGetOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                           CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_bHasDoorToOpen(false),
      m_pAnim(NULL),
      m_bIsUpsideDown(false),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarGetOut::~CTaskSimpleCarGetOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarGetOut::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    return false;
}

bool CTaskSimpleCarGetOut::SetPedPosition(CPed *pPed)
{
    if (!m_pAnim || m_pAnim->GetBlendAmount() == 0.0f)
    {
        pPed->SetPedPositionInCar();
    }
    else
    {
        m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    }
    return true;
}

void CTaskSimpleCarGetOut::FinishAnimCarGetOutCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarGetOut *pTask = (CTaskSimpleCarGetOut *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

// CTaskSimpleCarJumpOut

CTaskSimpleCarJumpOut::CTaskSimpleCarJumpOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                             CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_fStartCarSpeed(0.0f),
      m_iTargetDoor(iTargetDoor),
      m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
    {
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
        m_fStartCarSpeed = m_pTargetVehicle->m_vecMoveSpeed.Magnitude();
    }
}

CTaskSimpleCarJumpOut::~CTaskSimpleCarJumpOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

void CTaskSimpleCarJumpOut::FinishAnimCarJumpOutCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarJumpOut *pTask = (CTaskSimpleCarJumpOut *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

bool CTaskSimpleCarJumpOut::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    if (iPriority == ABORT_PRIORITY_URGENT && pEvent &&
        (pEvent->GetEventType() == CEventTypes::EVENT_IN_AIR || pEvent->GetEventType() == CEventTypes::EVENT_IN_WATER))
    {
        if (m_pAnim && !pPed->m_nPedFlags.bInVehicle)
        {
            m_pAnim->SetBlendDelta(-2.0f);
            m_bIsFinished = true;
            return true;
        }
    }
    return false;
}

void CTaskSimpleCarJumpOut::ComputeAnimID(int &animGroupId, int &animId)
{
    switch (m_iTargetDoor)
    {
    case CAR_DOOR_LF:
    case CAR_DOOR_LR:
        animId = ANIM_VEH_JUMPOUT_LHS;
        break;
    case CAR_DOOR_RF:
    case CAR_DOOR_RR:
        animId = ANIM_VEH_JUMPOUT_RHS;
        break;
    }
    animGroupId = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animId);
}

void CTaskSimpleCarJumpOut::StartAnim(const CPed *pPed)
{
    int animGroupId, animId;
    ComputeAnimID(animGroupId, animId);
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroupId, (AnimationId)animId,
                                           8.0f);
    m_pAnim->SetFinishCallback(FinishAnimCarJumpOutCB, this);
}

// CTaskSimpleCarForcePedOut

CTaskSimpleCarForcePedOut::CTaskSimpleCarForcePedOut(CVehicle *pTargetVehicle, const int iTargetDoor)
    : m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarForcePedOut::~CTaskSimpleCarForcePedOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

// CTaskSimpleCarSetPedOut

CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                 const bool bSwitchOffEngine)
    : m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_bSwitchOffEngine(bSwitchOffEngine),
      m_bWarpingOutOfCar(false),
      m_bFallingOutOfCar(false),
      m_bKnockedOffBike(false),
      m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarSetPedOut::~CTaskSimpleCarSetPedOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

// CTaskSimpleCarSlowDragPedOut

CTaskSimpleCarSlowDragPedOut::CTaskSimpleCarSlowDragPedOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                           CTaskUtilityLineUpPedWithCar *pUtility,
                                                           const bool bQuitAfterDraggingPedOut)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility),
      m_bQuitAfterDraggingPedOut(bQuitAfterDraggingPedOut)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarSlowDragPedOut::~CTaskSimpleCarSlowDragPedOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleCarSlowDragPedOut::SetPedPosition(CPed *pPed)
{
    m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    return true;
}

// CTaskSimpleCarSlowBeDraggedOut

CTaskSimpleCarSlowBeDraggedOut::CTaskSimpleCarSlowBeDraggedOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                               CTaskUtilityLineUpPedWithCar *pUtility,
                                                               const bool bDraggedBySelf)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_bDraggedBySelf(bDraggedBySelf),
      m_bFrontAnim(false),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarSlowBeDraggedOut::~CTaskSimpleCarSlowBeDraggedOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

void CTaskSimpleCarSlowBeDraggedOut::FinishAnimCarSlowBeDraggedOutCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarSlowBeDraggedOut *pTask = (CTaskSimpleCarSlowBeDraggedOut *)pData;
    pTask->m_bIsFinished = true;
    pTask->m_pAnim = NULL;
}

// CTaskSimpleCarSetPedSlowDraggedOut

CTaskSimpleCarSetPedSlowDraggedOut::CTaskSimpleCarSetPedSlowDraggedOut(CVehicle *pTargetVehicle, const int iTargetDoor)
    : m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarSetPedSlowDraggedOut::~CTaskSimpleCarSetPedSlowDraggedOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

// CTaskComplexCarSlowBeDraggedOut

CTaskComplexCarSlowBeDraggedOut::CTaskComplexCarSlowBeDraggedOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                                                 const bool bDraggedBySelf)
    : m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_bDraggedBySelf(bDraggedBySelf),
      m_pTaskUtilityLineUpPedWithCar(NULL)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskComplexCarSlowBeDraggedOut::~CTaskComplexCarSlowBeDraggedOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pTaskUtilityLineUpPedWithCar)
        delete m_pTaskUtilityLineUpPedWithCar;
}

CTask *CTaskComplexCarSlowBeDraggedOut::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

void CTaskComplexCarSlowBeDraggedOut::CreateTaskUtilityLineUpPedWithCar(CPed *pPed)
{
    const int iBlendTime = 0;
    const CVector vInitialBlendVector(0.0f, 0.0f, 0.0f);
    m_pTaskUtilityLineUpPedWithCar =
        new CTaskUtilityLineUpPedWithCar(vInitialBlendVector, iBlendTime, 0, m_iTargetDoor);
}

void CTaskComplexCarSlowBeDraggedOut::PrepareVehicleForPedExit(CPed *pPed)
{
    if (m_iTargetDoor == CAR_DOOR_LF)
    {
        // 9 isn't named in the status enum
        if (m_pTargetVehicle->pDriver && m_pTargetVehicle->pDriver->IsPlayer())
            m_pTargetVehicle->SetStatus(9);
        else
            m_pTargetVehicle->SetStatus(STATUS_ABANDONED);
    }
}

// CTaskComplexCarSlowBeDraggedOutAndStandUp

CTaskComplexCarSlowBeDraggedOutAndStandUp::CTaskComplexCarSlowBeDraggedOutAndStandUp(CVehicle *pTargetVehicle,
                                                                                     const int iTargetDoor)
    : m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskComplexCarSlowBeDraggedOutAndStandUp::~CTaskComplexCarSlowBeDraggedOutAndStandUp()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskComplexCarSlowBeDraggedOutAndStandUp::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
        return m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_IMMEDIATE, pEvent);
    return false;
}

CTask *CTaskComplexCarSlowBeDraggedOutAndStandUp::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

// CTaskSimpleBikeJacked

CTaskSimpleBikeJacked::CTaskSimpleBikeJacked(CVehicle *pTargetVehicle, const int iTargetDoor, const int iDownTime,
                                             CPed *pDraggingPed, const bool bWasDriver)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_nFinishAnim(ANIM_STD_NUM),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_iDownTime(iDownTime),
      m_pDraggingPed(pDraggingPed),
      m_bWasDriver(bWasDriver),
      m_pUtility(NULL)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
    if (m_pDraggingPed)
        m_pDraggingPed->RegisterReference((CEntity **)&m_pDraggingPed);
}

CTaskSimpleBikeJacked::~CTaskSimpleBikeJacked()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pDraggingPed)
        m_pDraggingPed->CleanUpOldReference((CEntity **)&m_pDraggingPed);
    if (m_pUtility)
        delete m_pUtility;
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleBikeJacked::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    return false;
}

bool CTaskSimpleBikeJacked::SetPedPosition(CPed *pPed)
{
    if (pPed->m_pMyVehicle && pPed->m_nPedFlags.bInVehicle)
        pPed->SetPedPositionInCar();
    return true;
}

void CTaskSimpleBikeJacked::FinishAnimBikeHitCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleBikeJacked *pTask = (CTaskSimpleBikeJacked *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
    if (pTask->m_iTargetDoor == CAR_DOOR_RF || pTask->m_iTargetDoor == CAR_DOOR_LF)
        pTask->m_nFinishAnim = ANIM_STD_BIKE_FALLOFF;
    else
        pTask->m_nFinishAnim = ANIM_STD_BIKE_FALLBACK;
}

// CTaskSimpleCarFallOut

CTaskSimpleCarFallOut::CTaskSimpleCarFallOut(CVehicle *pTargetVehicle, const int iTargetDoor,
                                             CTaskUtilityLineUpPedWithCar *pUtility)
    : m_bIsFinished(false),
      m_pAnim(NULL),
      m_pTargetVehicle(pTargetVehicle),
      m_iTargetDoor(iTargetDoor),
      m_pUtility(pUtility)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleCarFallOut::~CTaskSimpleCarFallOut()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskSimpleCarFallOut::SetPedPosition(CPed *pPed)
{
    if (m_pTargetVehicle)
    {
        if (!m_bIsFinished && (!m_pAnim || m_pAnim->GetBlendAmount() == 0.0f))
            pPed->SetPedPositionInCar();
        else
            m_pUtility->ProcessPed(pPed, m_pTargetVehicle, m_pAnim);
    }
    return true;
}

void CTaskSimpleCarFallOut::ComputeAnimID(int &animGroup, int &animID) const
{
    if (m_iTargetDoor == CAR_DOOR_LF || m_iTargetDoor == CAR_DOOR_LR)
        animID = ANIM_VEH_FALL_OUT_LHS;
    else
        animID = ANIM_VEH_FALL_OUT_RHS;
    animGroup = CVehicleAnimGroupData::GetAnimGroup(m_pTargetVehicle->pHandling->AnimGroup, animID);
}

bool CTaskSimpleCarFallOut::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-1000.0f);
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        if (m_pTargetVehicle)
        {
            int animGroup, animID;
            ComputeAnimID(animGroup, animID);
            m_pTargetVehicle->ProcessOpenDoor(pPed, m_iTargetDoor, animGroup, animID, 1.0f);
        }
        return true;
    }
    return false;
}

void CTaskSimpleCarFallOut::StartAnim(const CPed *pPed)
{
    CCarEnterExit::RemoveCarSitAnim(*pPed);
    int animGroup, animID;
    ComputeAnimID(animGroup, animID);
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, (AssocGroupId)animGroup, (AnimationId)animID,
                                           1000.0f);
    m_pAnim->SetFinishCallback(FinishAnimFallOutCB, this);
}

void CTaskSimpleCarFallOut::FinishAnimFallOutCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleCarFallOut *p = (CTaskSimpleCarFallOut *)pData;
    p->m_bIsFinished = true;
    p->m_pAnim = NULL;
    CVehicle *pVeh = p->m_pTargetVehicle;
    if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
    {
        const int iTargetDoor = p->m_iTargetDoor;
        if (((CAutomobile *)pVeh)->Damage.GetDoorStatus(iTargetDoor) == 0 ||
            ((CAutomobile *)pVeh)->Damage.GetDoorStatus(iTargetDoor) == 2)
        {
            uint32 nStatus = ((CAutomobile *)pVeh)->Damage.GetDoorStatus(iTargetDoor) + 1;
            ((CAutomobile *)pVeh)->Damage.SetDoorStatus(iTargetDoor, nStatus);
        }
    }
}

// CTaskSimpleSetPedAsAutoDriver

CTaskSimpleSetPedAsAutoDriver::CTaskSimpleSetPedAsAutoDriver(CVehicle *pTargetVehicle)
    : m_pTargetVehicle(pTargetVehicle)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleSetPedAsAutoDriver::~CTaskSimpleSetPedAsAutoDriver()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskSimpleSetPedAsAutoDriver::ProcessPed(CPed *pPed)
{
    CCarCtrl::JoinCarWithRoadSystem(m_pTargetVehicle);
    m_pTargetVehicle->SetStatus(STATUS_PHYSICS);
    m_pTargetVehicle->AutoPilot.Mission = 1;
    m_pTargetVehicle->AutoPilot.CruiseSpeed = 10;
    m_pTargetVehicle->m_nVehicleFlags.bEngineOn = !m_pTargetVehicle->m_nVehicleFlags.bEngineBroken;
    return true;
}

// CTaskComplexGoToBoatSteeringWheel

CTaskComplexGoToBoatSteeringWheel::CTaskComplexGoToBoatSteeringWheel(CVehicle *pTargetVehicle)
    : m_pTargetVehicle(pTargetVehicle),
      m_bAchievedPoint(false),
      m_iStartTime(0)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskComplexGoToBoatSteeringWheel::~CTaskComplexGoToBoatSteeringWheel()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

CTask *CTaskComplexGoToBoatSteeringWheel::CreateNextSubTask(CPed *pPed)
{
    CTask *pNextSubTask = NULL;
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_COMPLEX_GO_TO_POINT_AND_STAND_STILL:
        m_bAchievedPoint = true;
        break;
    }
    return pNextSubTask;
}

// CTaskComplexGetOnBoatSeat

CTaskComplexGetOnBoatSeat::CTaskComplexGetOnBoatSeat(CVehicle *pTargetVehicle)
    : m_pTargetVehicle(pTargetVehicle)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskComplexGetOnBoatSeat::~CTaskComplexGetOnBoatSeat()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskComplexGetOnBoatSeat::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
        return m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_IMMEDIATE, pEvent);
    return false;
}

CTask *CTaskComplexGetOnBoatSeat::CreateNextSubTask(CPed *pPed)
{
    return NULL;
}

CTask *CTaskComplexGetOnBoatSeat::CreateFirstSubTask(CPed *pPed)
{
    if (m_pTargetVehicle->pHandling->mFlags & MF_SIT_IN_BOAT)
        return new CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_CAR_SIT, 1.0f, false);
    else
        return new CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_BOAT_DRIVE, 1.0f, false);
}

CTask *CTaskComplexGetOnBoatSeat::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

// CTaskSimpleCreateCarAndGetIn

CTaskSimpleCreateCarAndGetIn::CTaskSimpleCreateCarAndGetIn(const CVector &vPedPos, const int iDesiredCarModel)
    : m_vPedPos(vPedPos),
      m_iDesiredCarModel(iDesiredCarModel),
      m_pVehicle(NULL)
{
}

CTaskSimpleCreateCarAndGetIn::~CTaskSimpleCreateCarAndGetIn()
{
    if (m_pVehicle)
    {
        CTheScripts::CleanUpThisVehicle(m_pVehicle);
        int VehicleID = CPools::GetVehiclePool().GetIndex(m_pVehicle);
        CTheScripts::MissionCleanUp.RemoveEntityFromList(VehicleID, CLEANUP_CAR);
    }
}

// CTaskSimpleWaitUntilPedIsOutCar

CTaskSimpleWaitUntilPedIsOutCar::CTaskSimpleWaitUntilPedIsOutCar(CPed *pTargetPed, const CVector &vDir)
    : m_pTargetPed(pTargetPed),
      m_bFirstTime(true),
      m_vDir(vDir)
{
    if (m_pTargetPed)
        m_pTargetPed->RegisterReference((CEntity **)&m_pTargetPed);
}

CTaskSimpleWaitUntilPedIsOutCar::~CTaskSimpleWaitUntilPedIsOutCar()
{
    if (m_pTargetPed)
        m_pTargetPed->CleanUpOldReference((CEntity **)&m_pTargetPed);
}

// CTaskSimpleWaitUntilPedIsInCar

CTaskSimpleWaitUntilPedIsInCar::CTaskSimpleWaitUntilPedIsInCar(CPed *pTargetPed)
    : m_pTargetPed(pTargetPed),
      m_bIsWalkingToDoor(false)
{
    if (m_pTargetPed)
        m_pTargetPed->RegisterReference((CEntity **)&m_pTargetPed);
}

CTaskSimpleWaitUntilPedIsInCar::~CTaskSimpleWaitUntilPedIsInCar()
{
    if (m_pTargetPed)
        m_pTargetPed->CleanUpOldReference((CEntity **)&m_pTargetPed);
}

bool SayJacked(CPed *pJackee, CVehicle *pVehicle, uint32 StartTimeDelay)
{
    uint16 nSpeechVariant;
    if (pVehicle->m_VehicleAudioEntity.GetVehicleTypeForAudio() == 0)
        nSpeechVariant = 0x76;
    else
        nSpeechVariant = 0x77;
    return pJackee->Say(nSpeechVariant, StartTimeDelay, 1.0f, false, false, false) != -1;
}
