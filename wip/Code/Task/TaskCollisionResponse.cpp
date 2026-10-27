// Work in progress: 203 of the 221 functions in the compiled draft match (header inlines and weak copies included);
// every function is drafted. Left:
// - CTaskSimpleKillPedWithCar::ProcessPed (1204 against 1200): register allocation from the start
// - CTaskComplexWalkRoundCar: ComputeRouteRoundBigCar (552 against 524: the original keeps `this` in r4 and builds
//   0.7f before the route copy), ComputeRouteRoundSmallCar (same size: in the four plane tests the original loads each
//   normal before the target), CreateFirstSubTask (620 against 624: the original loads vDir and the ped's forward
//   before IsPlayer()), ControlSubTask (484 against 480); ComputeRoute only differs in its tail-call offset
// - CTaskComplexWalkRoundBuildingAttempt: ComputeRoute (1200 against 1176), ComputeCrapRoute (484 against 488: the
//   original keeps the cross product in registers across the second rand()), CreateSubTask (496 against 472: the
//   original returns each constructor's result directly, ours merges them into one exit, whether written as returns
//   or with a pTask local), and with it CreateNextSubTask (the original inlines CreateSubTask), CreateFirstSubTask
//   (356 against 348) and ControlSubTask (460 against 484)
// - CTaskComplexWalkRoundObject::ControlSubTask (428 against 404: the original puts the abort block at the end)
// - CTaskComplexHitPedWithCar::CreateSubTask (324 against 312: ours puts "HitFromBehind" in the function's constant
//   island, the original loads it from .rodata), so CreateFirstSubTask's tail call is off too
// - CTaskComplexDiveFromAttachedEntityAndGetUp::CreateFirstSubTask (same size: the original predicates the side and
//   vehicle tests, itttt eq) and CreateNextSubTask (tail-call offset); CTaskSimpleHurtPedWithCar::ProcessPed (same
//   size, from +0xec)
// Matching shapes: two-case switches compare in reverse source order (cases written in the reverse of the original's
// compare order); two adjacent member stores come out in reverse source order (the FinishAnim callbacks); a value
// built in a local then stored once (DamageCarBonnet's bonnet speed).
#include "TaskCollisionResponse.h"
#include "TaskAnims.h"
#include "TaskBasic.h"
#include "TaskGoTo.h"
#include "TaskJumpFall.h"
#include "TaskManager.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Collision/ColSphere.h"
#include "../Control/Route.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/localisation.h"
#include "../Event/EventGroup.h"
#include "../Event/Events.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGeometryAnalyser.h"
#include "../Peds/PedIntelligence.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Vehicle.h"
#include "TaskCarUtils.h"
#include "../ModelInfo/ModelInfo.h"

CTaskSimpleHitHead::CTaskSimpleHitHead()
    : m_bIsFinished(false),
      m_pAnim(NULL)
{
}

CTaskSimpleHitHead::~CTaskSimpleHitHead()
{
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleHitHead::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-4.0f);
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        m_bIsFinished = true;
        return true;
    }
    if (m_pAnim)
        m_pAnim->SetBlendDelta(-4.0f);
    return false;
}

bool CTaskSimpleHitHead::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return false;
    StartAnim(pPed);
    return m_bIsFinished;
}

void CTaskSimpleHitHead::StartAnim(CPed *pPed)
{
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->GetRwObject(), ANIM_STD_PED, ANIM_STD_HIT_WALL, 8.0f);
    m_pAnim->SetFinishCallback(FinishAnimHitHeadCB, this);
}

void CTaskSimpleHitHead::FinishAnimHitHeadCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleHitHead *pTask = (CTaskSimpleHitHead *)pData;
    pTask->m_pAnim = NULL;
    pTask->m_bIsFinished = true;
}

CTaskSimpleEvasiveStep::CTaskSimpleEvasiveStep(CEntity *pTargetEntity)
    : m_pTargetEntity(pTargetEntity),
      m_bIsFinished(false),
      m_pAnim(NULL)
{
    if (m_pTargetEntity)
        m_pTargetEntity->RegisterReference(&m_pTargetEntity);
}

CTaskSimpleEvasiveStep::~CTaskSimpleEvasiveStep()
{
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
    if (m_pTargetEntity)
        m_pTargetEntity->CleanUpOldReference(&m_pTargetEntity);
}

bool CTaskSimpleEvasiveStep::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
        {
            m_pAnim->SetBlendDelta(-4.0f);
            m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
            m_pAnim = NULL;
        }
        return true;
    }
    return false;
}

bool CTaskSimpleEvasiveStep::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished || !m_pTargetEntity)
        return true;
    if (m_pAnim)
        return false;
    if (m_pTargetEntity->GetType() == ENTITY_TYPE_VEHICLE)
        pPed->Say(74, 0, 1.0f, 0, 0, 0);
    StartAnim(pPed);
    return false;
}

void CTaskSimpleEvasiveStep::StartAnim(CPed *pPed)
{
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->GetRwObject(), ANIM_STD_PED, ANIM_STD_EVADE_STEP, 8.0f);
    m_pAnim->ClearFlag(ASSOC_DELETEFADEDOUT);
    m_pAnim->SetFinishCallback(FinishAnimEvasiveStepCB, this);
}

void CTaskSimpleEvasiveStep::FinishAnimEvasiveStepCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleEvasiveStep *pTask = (CTaskSimpleEvasiveStep *)pData;
    pTask->m_pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
    if (pTask->m_pAnim->GetBlendDelta() >= 0.0f)
        pTask->m_pAnim->SetBlendDelta(-4.0f);
    pTask->m_bIsFinished = true;
    pTask->m_pAnim = NULL;
}

CTaskComplexEvasiveStep::CTaskComplexEvasiveStep(CEntity *pTargetEntity, const CVector &vMoveDir)
    : m_vMoveDir(vMoveDir),
      m_pTargetEntity(pTargetEntity)
{
    if (m_pTargetEntity)
        m_pTargetEntity->RegisterReference(&m_pTargetEntity);
}

CTaskComplexEvasiveStep::~CTaskComplexEvasiveStep()
{
    if (m_pTargetEntity)
        m_pTargetEntity->CleanUpOldReference(&m_pTargetEntity);
}

float CTaskComplexEvasiveStep::ComputeTargetHeading() const
{
    return CGeneral::GetRadianAngleBetweenPoints(-m_vMoveDir.x, -m_vMoveDir.y, 0.0f, 0.0f);
}

CTask *CTaskComplexEvasiveStep::CreateSubTask(const int iSubTaskType) const
{
    CTask *pTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        pTask = new CTaskSimpleAchieveHeading(ComputeTargetHeading(), 2.0f,
                                              CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
        break;

    case CTaskTypes::TASK_SIMPLE_EVASIVE_STEP:
        pTask = new CTaskSimpleEvasiveStep(m_pTargetEntity);
        break;
    }
    return pTask;
}

CTask *CTaskComplexEvasiveStep::CreateNextSubTask(CPed *pPed)
{
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_EVASIVE_STEP);

    case CTaskTypes::TASK_SIMPLE_EVASIVE_STEP:
        return CreateSubTask(CTaskTypes::TASK_FINISHED);
    default:
        return NULL;
    }
}

CTask *CTaskComplexEvasiveStep::CreateFirstSubTask(CPed *pPed)
{
    return CreateSubTask(CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING);
}

CTask *CTaskComplexEvasiveStep::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTaskSimpleEvasiveDive::CTaskSimpleEvasiveDive(CVehicle *pTargetVehicle)
    : m_pTargetVehicle(pTargetVehicle),
      m_bIsFinished(false),
      m_pAnim(NULL)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskSimpleEvasiveDive::~CTaskSimpleEvasiveDive()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
    if (m_pAnim)
        m_pAnim->SetFinishCallback(CDefaultAnimCallback::DefaultAnimCB, NULL);
}

bool CTaskSimpleEvasiveDive::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        if (m_pAnim)
            m_pAnim->SetBlendDelta(-1000.0f);
        return true;
    }
    if (pEvent && pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE)
    {
        const CEventDamage *pDamageEvent = (const CEventDamage *)pEvent;
        if (pDamageEvent->GetInflictor() && pDamageEvent->GetInflictor()->GetType() == ENTITY_TYPE_VEHICLE &&
            (pDamageEvent->GetWeaponUsed() == WEAPONTYPE_RAMMEDBYCAR ||
             pDamageEvent->GetWeaponUsed() == WEAPONTYPE_RUNOVERBYCAR))
            return true;
    }
    return false;
}

bool CTaskSimpleEvasiveDive::ProcessPed(CPed *pPed)
{
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return false;
    StartAnim(pPed);
    return false;
}

void CTaskSimpleEvasiveDive::StartAnim(CPed *pPed)
{
    pPed->Say(74, 0, 1.0f, 0, 0, 0);
    m_pAnim = CAnimManager::BlendAnimation((RpClump *)pPed->GetRwObject(), ANIM_STD_PED, ANIM_STD_EVADE_DIVE, 8.0f);
    m_pAnim->SetFinishCallback(FinishAnimEvasiveDiveCB, this);
    if (m_pTargetVehicle && pPed->GetPedType() == PEDTYPE_COP && m_pTargetVehicle->pDriver &&
        m_pTargetVehicle->pDriver->IsPlayer())
    {
        FindPlayerWanted(-1)->RegisterCrime_Immediately(CRIME_RECKLESS_DRIVING, pPed->GetPosition(), (u_native)pPed,
                                                        false);
        FindPlayerWanted(-1)->RegisterCrime_Immediately(CRIME_SPEEDING, pPed->GetPosition(), (u_native)pPed, false);
    }
}

void CTaskSimpleEvasiveDive::FinishAnimEvasiveDiveCB(CAnimBlendAssociation *pAnim, void *pData)
{
    CTaskSimpleEvasiveDive *pTask = (CTaskSimpleEvasiveDive *)pData;
    pTask->m_bIsFinished = true;
    pTask->m_pAnim = NULL;
}

CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle *pTargetVehicle, const int iUnconsciousTime,
                                                                 const CVector &vDiveDir, bool bAchieveHeadingFirst)
    : m_pTargetVehicle(pTargetVehicle),
      m_iUnconsciousTime(iUnconsciousTime),
      m_vDiveDir(vDiveDir),
      m_bAchieveHeadingFirst(bAchieveHeadingFirst)
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->RegisterReference((CEntity **)&m_pTargetVehicle);
}

CTaskComplexEvasiveDiveAndGetUp::~CTaskComplexEvasiveDiveAndGetUp()
{
    if (m_pTargetVehicle)
        m_pTargetVehicle->CleanUpOldReference((CEntity **)&m_pTargetVehicle);
}

bool CTaskComplexEvasiveDiveAndGetUp::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    const bool b = m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    if (b == true && iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        CAnimBlendAssociation *pAnim =
            RpAnimBlendClumpGetAssociation((RpClump *)pPed->GetRwObject(), ANIM_STD_EVADE_DIVE);
        if (pAnim)
            pAnim->SetBlendDelta(-1000.0f);
    }
    return b;
}

float CTaskComplexEvasiveDiveAndGetUp::ComputeTargetHeading() const
{
    return CGeneral::GetRadianAngleBetweenPoints(m_vDiveDir.x, m_vDiveDir.y, 0.0f, 0.0f);
}

CTask *CTaskComplexEvasiveDiveAndGetUp::CreateNextSubTask(CPed *pPed)
{
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_GET_UP:
        return CreateSubTask(CTaskTypes::TASK_FINISHED);
    case CTaskTypes::TASK_SIMPLE_PAUSE:
    {
        float fHeading = CGeneral::LimitRadianAngle(pPed->m_fCurrentHeading) - HALFPI;
        pPed->m_fCurrentHeading = fHeading;
        pPed->m_fDesiredHeading = fHeading;
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_GET_UP);
    }
    case CTaskTypes::TASK_SIMPLE_EVASIVE_DIVE:
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_PAUSE);
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_EVASIVE_DIVE);
    default:
        return NULL;
    }
}

CTask *CTaskComplexEvasiveDiveAndGetUp::CreateFirstSubTask(CPed *pPed)
{
    return CreateSubTask(!m_bAchieveHeadingFirst ? CTaskTypes::TASK_SIMPLE_EVASIVE_DIVE
                                                 : CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING);
}

CTask *CTaskComplexEvasiveDiveAndGetUp::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTask *CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(const int iSubTaskType) const
{
    CTask *pTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_GET_UP:
        pTask = new CTaskSimpleGetUp();
        break;
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        pTask = new CTaskSimpleAchieveHeading(ComputeTargetHeading(), 2.0f,
                                              CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
        break;
    case CTaskTypes::TASK_SIMPLE_EVASIVE_DIVE:
        pTask = new CTaskSimpleEvasiveDive(m_pTargetVehicle);
        break;
    case CTaskTypes::TASK_SIMPLE_PAUSE:
        pTask = new CTaskSimplePause(m_iUnconsciousTime);
        break;
    }
    return pTask;
}

const float CTaskComplexHitPedWithCar::ms_iDownTime = 1000.0f;
const float CTaskComplexHitPedWithCar::ms_fMinDamageImpulse = 6.0f;
const float CTaskComplexHitPedWithCar::ms_fMinDieImpulse = 12.0f;
const float CTaskComplexHitPedWithCar::ms_fMinPlayerDamageImpulse = 10.0f;
const float CTaskComplexHitPedWithCar::ms_fMinPlayerDieImpulse = 20.0f;
const float CTaskComplexHitPedWithCar::ms_fMinVertDamageImpulse = 3.0f;

CTaskComplexHitPedWithCar::CTaskComplexHitPedWithCar(CVehicle *pVehicle, const float fImpulseMagnitude)
    : m_pVehicle(pVehicle),
      m_fImpulseMagnitude(fImpulseMagnitude),
      m_iDownTime(ms_iDownTime)
{
    if (m_pVehicle)
        m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
}

CTaskComplexHitPedWithCar::~CTaskComplexHitPedWithCar()
{
    if (m_pVehicle)
        m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
}

CTask *CTaskComplexHitPedWithCar::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_HURT_PED_WITH_CAR &&
        !((CTaskSimpleHurtPedWithCar *)m_pSubTask)->WillKillPed())
    {
        AnimationId anim;
        switch (m_iPedHitSide)
        {
        case 1:
            anim = ANIM_STD_HIGHIMPACT_LEFT;
            break;
        case 2:
            anim = ANIM_STD_HIGHIMPACT_FRONT;
            break;
        case 3:
            anim = ANIM_STD_HIGHIMPACT_RIGHT;
            break;
        default:
            anim = ANIM_STD_HIGHIMPACT_BACK;
            break;
        }
        return new CTaskComplexFallAndGetUp(anim, ANIM_STD_PED, m_iDownTime);
    }
    return NULL;
}

CTask *CTaskComplexHitPedWithCar::CreateSubTask(const int iSubTaskType)
{
    CTask *pTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_NONE:
        pTask = new CTaskSimpleNone();
        break;
    case CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP:
    {
        AnimationId anim;
        switch (m_iPedHitSide)
        {
        case 1:
            anim = ANIM_STD_HIGHIMPACT_LEFT;
            break;
        case 2:
            anim = ANIM_STD_HIGHIMPACT_FRONT;
            break;
        case 3:
            anim = ANIM_STD_HIGHIMPACT_RIGHT;
            break;
        default:
            anim = ANIM_STD_HIGHIMPACT_BACK;
            break;
        }
        pTask = new CTaskComplexFallAndGetUp(anim, ANIM_STD_PED, m_iDownTime);
        break;
    }
    case CTaskTypes::TASK_SIMPLE_HIT_BEHIND:
        pTask = new CTaskSimpleHitFromBehind();
        break;
    case CTaskTypes::TASK_COMPLEX_EVASIVE_STEP:
        pTask = new CTaskComplexEvasiveStep(m_pVehicle, m_vMoveDir);
        break;
    case CTaskTypes::TASK_SIMPLE_KILL_PED_WITH_CAR:
        pTask = new CTaskSimpleKillPedWithCar(m_pVehicle, m_fImpulseMagnitude);
        break;
    case CTaskTypes::TASK_SIMPLE_HURT_PED_WITH_CAR:
        pTask = new CTaskSimpleHurtPedWithCar(m_pVehicle, m_fImpulseMagnitude);
        break;
    }
    return pTask;
}

CTask *CTaskComplexHitPedWithCar::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTask *CTaskComplexHitPedWithCar::CreateFirstSubTask(CPed *pPed)
{
    m_iPedHitSide = CPedGeometryAnalyser::ComputePedHitSide(*pPed, *m_pVehicle);
    if (HitKillsPed(pPed))
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_KILL_PED_WITH_CAR);
    if (HitHurtsPed(pPed))
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_HURT_PED_WITH_CAR);
    m_vMoveDir = ComputeEvasiveStepMoveDir(*pPed, m_pVehicle);
    return CreateSubTask(CTaskTypes::TASK_COMPLEX_EVASIVE_STEP);
}

bool CTaskComplexHitPedWithCar::HitKillsPed(CPed *pPed) const
{
    const float fMinImpulse = pPed->IsPlayer() ? ms_fMinPlayerDieImpulse : ms_fMinDieImpulse;
    return m_fImpulseMagnitude > fMinImpulse;
}

bool CTaskComplexHitPedWithCar::HitHurtsPed(CPed *pPed) const
{
    const float fMinImpulse = pPed->IsPlayer() ? ms_fMinPlayerDamageImpulse : ms_fMinDamageImpulse;
    if (m_fImpulseMagnitude > fMinImpulse)
        return true;
    return pPed->m_vecDamageNormal.z < -0.8f && m_fImpulseMagnitude > ms_fMinVertDamageImpulse;
}

CVector CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(const CPed &ped, CVehicle *pVehicle)
{
    CVector vMoveDir;
    switch (CPedGeometryAnalyser::ComputeEntityHitSide(ped, *pVehicle))
    {
    case 0:
        vMoveDir = pVehicle->m_pMat->GetForward();
        break;
    case 1:
        vMoveDir = pVehicle->m_pMat->GetRight();
        vMoveDir = -vMoveDir;
        break;
    case 2:
        vMoveDir = pVehicle->m_pMat->GetForward();
        vMoveDir = -vMoveDir;
        break;
    case 3:
        vMoveDir = pVehicle->m_pMat->GetRight();
        break;
    }
    return vMoveDir;
}

const float CTaskSimpleKillPedWithCar::ms_fDamage = 1000.0f;

CTaskSimpleKillPedWithCar::CTaskSimpleKillPedWithCar(CVehicle *pVehicle, const float fImpulseMagnitude)
    : m_pVehicle(pVehicle),
      m_fImpulseMagnitude(fImpulseMagnitude)
{
    if (m_pVehicle)
        m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
}

CTaskSimpleKillPedWithCar::~CTaskSimpleKillPedWithCar()
{
    if (m_pVehicle)
        m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
}

void CTaskSimpleKillPedWithCar::SetPlayerPadJolt() const
{
    if (FindPlayerVehicle(-1, false) != m_pVehicle)
        return;
    uint8 nTime;
    if (m_pVehicle->m_vecMoveSpeed.Magnitude() * 100.0f * 2000.0f / m_pVehicle->m_fMass + 80.0f > 250.0f)
        nTime = 250;
    else
        nTime = m_pVehicle->m_vecMoveSpeed.Magnitude() * 100.0f * 2000.0f / m_pVehicle->m_fMass + 80.0f;
    CPad::GetPad(0)->StartShake(40000 / nTime, nTime, 0);
}

bool CTaskSimpleKillPedWithCar::ProcessPed(CPed *pPed)
{
    const CVector &vPedPos = pPed->GetPosition();
    const CVector &vVehPos = m_pVehicle->GetPosition();
    CVector vDiff = vPedPos - vVehPos;

    const CMatrix &mat = *m_pVehicle->m_pMat;
    const float fDistLat = DotProduct(vDiff, mat.GetRight());
    const float fDistLong = DotProduct(vDiff, mat.GetForward());
    const float fDistVert = DotProduct(vDiff, mat.GetUp());

    const float fForwardSpeed = DotProduct(m_pVehicle->m_vecMoveSpeed, mat.GetForward());

    CColModel &colModel = CModelInfo::GetModelInfo(m_pVehicle->m_nModelIndex)->GetColModel();
    const float fCarWidth = colModel.GetBoundBoxMax().x * 0.99f;
    const float fCarLengthToFront = colModel.GetBoundBoxMax().y;
    const float fCarLengthToBack = colModel.GetBoundBoxMin().y;
    const float fCarHeight = colModel.GetBoundBoxMax().z;

    int iPedHitSide = CPedGeometryAnalyser::ComputePedHitSide(*pPed, *m_pVehicle);

    int iPedPushDir;
    eWeaponType eHitType;
    if (ABS(fDistLat) > fCarWidth)
    {
        iPedPushDir = 1;
        if (ABS(fDistLong) > ABS((fForwardSpeed > 0.0f ? fCarLengthToFront : fCarLengthToBack) * 0.85f))
            iPedPushDir = 3;
        if (ABS(fDistLong) >= ABS((fForwardSpeed > 0.0f ? fCarLengthToFront : fCarLengthToBack) * 0.85f))
            eHitType = WEAPONTYPE_RAMMEDBYCAR;
        else
        {
            pPed->m_vecMoveSpeed =
                CVector(m_pVehicle->m_vecMoveSpeed.x * 0.9f, m_pVehicle->m_vecMoveSpeed.y * 0.9f, 0.0f);
            if (CLocalisation::KnockDownPeds())
                m_pVehicle->m_VehicleAudioEntity.AddAudioEvent(119, 0.0f);
            if (iPedHitSide == 1 || iPedHitSide == 3)
                iPedHitSide = 0;
            eHitType = WEAPONTYPE_RUNOVERBYCAR;
        }
    }
    else if (fDistVert > 0.1f)
    {
        float fLength;
        float fHeight;
        if (mat.GetForward().z < -0.2f)
        {
            fHeight = fCarLengthToBack * mat.GetForward().z + fCarHeight * mat.GetUp().z;
            fLength = (fForwardSpeed > 0.0f ? fCarLengthToFront : -0.0f) - fCarLengthToBack;
        }
        else
        {
            if (mat.GetForward().z > 0.1f)
            {
                fHeight = fCarLengthToFront * mat.GetForward().z + fCarHeight * mat.GetUp().z;
                fLength = fCarLengthToFront - fCarLengthToBack;
            }
            else
            {
                fHeight = fCarHeight * mat.GetUp().z;
                fLength = -fCarLengthToBack;
            }
            if (fForwardSpeed > 0.0f)
                fLength = fCarLengthToFront;
        }
        const float fZ = vVehPos.z + fHeight;
        const float fSpeed = m_pVehicle->m_vecMoveSpeed.Magnitude();
        CVector vSpeed = m_pVehicle->m_vecMoveSpeed;
        vSpeed.Normalise();
        vSpeed *= (fZ - pPed->GetPosition().z) / (fLength / fSpeed);
        pPed->m_vecMoveSpeed = vSpeed;
        DamageCarBonnet(pPed);
        iPedPushDir = 4;
        eHitType = WEAPONTYPE_RAMMEDBYCAR;
    }
    else
    {
        pPed->m_vecMoveSpeed = CVector(m_pVehicle->m_vecMoveSpeed.x * 0.9f, m_pVehicle->m_vecMoveSpeed.y * 0.9f, 0.0f);
        if (iPedHitSide == 1 || iPedHitSide == 3)
            iPedHitSide = 0;
        if (CLocalisation::KnockDownPeds())
            m_pVehicle->m_VehicleAudioEntity.AddAudioEvent(119, 0.0f);
        iPedPushDir = 5;
        eHitType = WEAPONTYPE_RUNOVERBYCAR;
    }

    CEventVehicleHitAndRun globalEvent(pPed, m_pVehicle);
    GetEventGlobalGroup()->Add(globalEvent, false);
    CPedDamageResponseCalculator damageResponseCalculator(m_pVehicle, ms_fDamage, eHitType, PED_SPHERE_HEAD, false);
    CEventDamage event(m_pVehicle, CTimer::GetTimeInMilliseconds(), eHitType, PED_SPHERE_HEAD, iPedHitSide, false,
                       pPed->m_nPedFlags.bInVehicle);
    switch (iPedPushDir)
    {
    case 1:
        event.SetHitZone(PED_SPHERE_UPPERARM_L);
        break;
    case 3:
        event.SetHitZone(PED_SPHERE_UPPERARM_R);
        break;
    case 4:
        event.SetHitZone(PED_SPHERE_MIDSECTION);
        break;
    case 5:
        event.SetHitZone(PED_SPHERE_HEAD);
        break;
    }
    if (event.AffectsPed(pPed) == true)
        damageResponseCalculator.ComputeDamageResponse(pPed, event.GetDamageResponseData(), true);
    else
        event.GetDamageResponseData().SetDamageCalculated();
    pPed->GetPedIntelligence()->AddEvent(event, false);
    SetPlayerPadJolt();
    pPed->m_nPedFlags.bIsStanding = false;
    pPed->m_nPedFlags.bKnockedUpIntoAir = iPedPushDir == 4;

    CVector vForce = vDiff;
    vForce.Normalise();
    vForce *= MIN(m_pVehicle->m_fMass / 1400.0f, 1.0f) * -100.0f;
    m_pVehicle->ApplyMoveForce(vForce);
    return true;
}

void CTaskSimpleKillPedWithCar::DamageCarBonnet(const CPed *pPed) const
{
    if (m_pVehicle->GetVehicleType() != VEHICLE_TYPE_CAR)
        return;
    CPhysical *pBonnet = ((CAutomobile *)m_pVehicle)->RemoveBonnetInPedCollision();
    if (!pBonnet)
        return;
    CVector vSpeed;
    if (rand() * (1.0f / RAND_MAX) + 0.0f > 0.5f)
        vSpeed = pPed->m_vecMoveSpeed + 0.1f * m_pVehicle->m_pMat->GetRight();
    else
        vSpeed = pPed->m_vecMoveSpeed - 0.1f * m_pVehicle->m_pMat->GetRight();
    pBonnet->m_vecMoveSpeed = vSpeed + 0.5f * m_pVehicle->m_pMat->GetUp();
    pBonnet->ApplyTurnForce(10.0f * m_pVehicle->m_pMat->GetUp(), m_pVehicle->m_pMat->GetForward());
}

const float CTaskSimpleHurtPedWithCar::ms_fDamage = 30.0f;

CTaskSimpleHurtPedWithCar::CTaskSimpleHurtPedWithCar(CVehicle *pVehicle, const float fImpulseMagnitude)
    : m_pVehicle(pVehicle),
      m_fImpulseMagnitude(fImpulseMagnitude),
      m_bWillKillPed(false)
{
    if (m_pVehicle)
        m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
}

CTaskSimpleHurtPedWithCar::~CTaskSimpleHurtPedWithCar()
{
    if (m_pVehicle)
        m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
}

bool CTaskSimpleHurtPedWithCar::ProcessPed(CPed *pPed)
{
    int iPedHitSide = CPedGeometryAnalyser::ComputePedHitSide(*pPed, *m_pVehicle);
    CPedDamageResponseCalculator damageResponseCalculator(m_pVehicle, ms_fDamage, WEAPONTYPE_RAMMEDBYCAR,
                                                          PED_SPHERE_CHEST, false);
    CEventDamage event(m_pVehicle, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_RAMMEDBYCAR, PED_SPHERE_CHEST,
                       iPedHitSide, false, pPed->m_nPedFlags.bInVehicle);
    if (event.AffectsPed(pPed) == true)
        damageResponseCalculator.ComputeDamageResponse(pPed, event.GetDamageResponseData(), true);
    m_bWillKillPed = event.GetDamageResponseData().m_bKilled;
    if (m_bWillKillPed)
        pPed->GetPedIntelligence()->AddEvent(event, false);
    pPed->m_nPedFlags.bIsStanding = false;
    pPed->m_nPedFlags.bKnockedUpIntoAir = false;
    pPed->m_vecMoveSpeed = CVector(m_pVehicle->m_vecMoveSpeed.x * 0.75f, m_pVehicle->m_vecMoveSpeed.y * 0.75f, 0.0f);
    CVector vForce = pPed->GetPosition() - m_pVehicle->GetPosition();
    vForce.Normalise();
    vForce *= MIN(m_pVehicle->m_fMass / 1400.0f, 1.0f) * -60.0f;
    m_pVehicle->ApplyMoveForce(vForce);
    return true;
}

const int CTaskComplexWalkRoundCar::ms_iWalkRoundTimeWalking = 20000;
const int CTaskComplexWalkRoundCar::ms_iWalkRoundTimeRunning = 15000;
const float CTaskComplexWalkRoundCar::ms_fVehiclePosChangedThresholdSq = 0.0625f;
const float CTaskComplexWalkRoundCar::ms_fVehicleDotAngleChangedThreshold = 0.9f;

CTaskComplexWalkRoundCar::CTaskComplexWalkRoundCar(const int iMoveState, const CVector &vTargetPos,
                                                   const CVehicle *pVehicle, const bool bGoingForDoor,
                                                   const int iForceThisDirectionRoundCar)
    : m_iMoveState(iMoveState),
      m_bGoingForDoor(bGoingForDoor),
      m_bNewVehicle(false),
      m_iForceThisDirectionRoundCar(iForceThisDirectionRoundCar),
      m_vTargetPos(vTargetPos),
      m_pVehicle((CVehicle *)pVehicle),
      m_timer(),
      m_iEnterCarStartTime(-1)
{
    if (m_pVehicle)
        m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
    m_pPointRoute = new CPointRoute;
}

CTaskComplexWalkRoundCar::~CTaskComplexWalkRoundCar()
{
    if (m_pVehicle)
        m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
    if (m_pPointRoute)
        delete m_pPointRoute;
}

CTask *CTaskComplexWalkRoundCar::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING)
        return CreateRouteTask(pPed);
    return NULL;
}

void CTaskComplexWalkRoundCar::SetNewVehicle(CVehicle *vehicle, const int iForceThisDirectionRoundCar)
{
    if (m_pVehicle)
        m_pVehicle->CleanUpOldReference((CEntity **)&m_pVehicle);
    m_pVehicle = vehicle;
    m_pVehicle->RegisterReference((CEntity **)&m_pVehicle);
    m_bNewVehicle = true;
    m_iForceThisDirectionRoundCar = iForceThisDirectionRoundCar;
    m_pPointRoute->Clear();
}

CTask *CTaskComplexWalkRoundCar::CreateRouteTask(CPed *pPed)
{
    CTask *pTask = NULL;
    if (m_pPointRoute->GetSize())
        pTask = new CTaskComplexFollowPointRoute(
            m_iMoveState, *m_pPointRoute, 0, CTaskComplexFollowPointRoute::ms_fTargetRadius, 0.0f, true, false, false);
    return pTask;
}

CTask *CTaskComplexWalkRoundCar::CreateFirstSubTask(CPed *pPed)
{
    m_pPointRoute->Clear();
    float fDist = ComputeRoute(pPed);
    if (!m_pPointRoute->GetSize())
        return NULL;

    int iWalkRoundTime = m_iMoveState == PEDMOVE_WALK ? ms_iWalkRoundTimeWalking : ms_iWalkRoundTimeRunning;
    if (m_pVehicle->m_pVehicleBeingTowed || m_pVehicle->m_pTowingVehicle)
        iWalkRoundTime = iWalkRoundTime * 4.0f;
    m_timer.Set(CTimer::GetTimeInMilliseconds(), iWalkRoundTime);
    m_VehiclePos = m_pVehicle->GetPosition();
    const CMatrix *pVehicleMat = m_pVehicle->m_pMat;
    m_VehicleForwardsVec = pVehicleMat->GetForward();
    m_VehicleRightVec = pVehicleMat->GetRight();

    CVector vDir = m_pPointRoute->Get(0) - pPed->GetPosition();
    float fDistToFirst = vDir.NormaliseAndMag();
    const float fDot = DotProduct(vDir, pPed->m_pMat->GetForward());
    float fMinDist = 6.0f;
    if (m_iMoveState == PEDMOVE_RUN)
        fMinDist = 4.0f;
    if (m_iMoveState == PEDMOVE_WALK)
        fMinDist = 2.0f;

    if (pPed->IsPlayer() == true)
    {
        CTask *pEnterTask = pPed->GetPedIntelligence()->GetTaskManager()->FindTaskByType(
            TASK_PRIMARY_PRIMARY, CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
        if (pEnterTask)
            m_iEnterCarStartTime = *(int *)((uint8 *)pEnterTask + 0x4c);
    }

    if (fDistToFirst > fMinDist && !m_pVehicle->m_nVehicleFlags.bIsBig)
    {
        if (fDot > 0.0f && fDist > fMinDist)
            return CreateRouteTask(pPed);
    }

    CTaskSimpleStandStill standStill(0, false, false, 8.0f);
    standStill.ProcessPed(pPed);
    CVector vToFirst = m_pPointRoute->Get(0) - pPed->GetPosition();
    float fHeading =
        CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(vToFirst.x, vToFirst.y, 0.0f, 0.0f));
    return new CTaskSimpleAchieveHeading(fHeading, 1.0f, 0.1f);
}

float CTaskComplexWalkRoundCar::ComputeRoute(const CPed *pPed)
{
    if (m_pVehicle->m_nVehicleFlags.bIsBig)
    {
        ComputeRouteRoundBigCar(pPed);
        return 0.0f;
    }
    return ComputeRouteRoundSmallCar(pPed);
}

CTask *CTaskComplexWalkRoundCar::ControlSubTask(CPed *pPed)
{
    if (m_bNewVehicle)
    {
        m_bNewVehicle = false;
        return CreateFirstSubTask(pPed);
    }

    int iNewSubTaskType;
    bool bQuit;
    if (pPed->IsPlayer() == true && m_pVehicle && m_iEnterCarStartTime != -1 &&
        CCarEnterExit::IsPlayerToQuitCarEnter(*pPed, *m_pVehicle, m_iEnterCarStartTime, m_pSubTask) == true &&
        m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE)
    {
        iNewSubTaskType = CTaskTypes::TASK_FINISHED;
        bQuit = true;
    }
    else
    {
        iNewSubTaskType = CTaskTypes::TASK_NONE;
        if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE && m_timer.IsOutOfTime())
            iNewSubTaskType = CTaskTypes::TASK_FINISHED;
        bQuit = false;
    }

    if (m_pVehicle && (m_VehiclePos - m_pVehicle->GetPosition()).MagnitudeSqr() <= ms_fVehiclePosChangedThresholdSq &&
        DotProduct(m_VehicleForwardsVec, m_pVehicle->m_pMat->GetForward()) >= ms_fVehicleDotAngleChangedThreshold &&
        iNewSubTaskType == CTaskTypes::TASK_NONE &&
        DotProduct(m_VehicleRightVec, m_pVehicle->m_pMat->GetRight()) >= ms_fVehicleDotAngleChangedThreshold)
        return m_pSubTask;

    if (m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
    {
        if (bQuit == true)
        {
            CTask *pTask = pPed->GetPedIntelligence()->GetTaskManager()->GetTask(TASK_PRIMARY_PRIMARY);
            if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER)
                pTask->MakeAbortable(pPed, ABORT_PRIORITY_LEISURE, NULL);
        }
        return NULL;
    }
    return m_pSubTask;
}

float CTaskComplexWalkRoundCar::ComputeRouteRoundBigCar(const CPed *pPed)
{
    const int iPedSide = CPedGeometryAnalyser::ComputeEntityHitSide(*pPed, *m_pVehicle);
    const int iTargetSide = CPedGeometryAnalyser::ComputeEntityHitSide(m_vTargetPos, *m_pVehicle);
    CVector vClosestPoint;
    if (iPedSide == iTargetSide)
    {
        CVector vPedPoint;
        const float fOldRadius = CPedGeometryAnalyser::ms_fPedNominalRadius;
        CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(*pPed, *m_pVehicle, vPedPoint);
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pVehicle, vClosestPoint);
        CPedGeometryAnalyser::ms_fPedNominalRadius = fOldRadius;
        m_pPointRoute->Add(vPedPoint);
    }
    else
    {
        CVector vTargetPoint;
        const float fOldRadius = CPedGeometryAnalyser::ms_fPedNominalRadius;
        CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(*pPed, *m_pVehicle, vClosestPoint);
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pVehicle, vTargetPoint);
        CPedGeometryAnalyser::ms_fPedNominalRadius = fOldRadius;

        const CVector vPedPos = pPed->GetPosition();
        ((CPed *)pPed)->SetPosition(vClosestPoint);
        const CVector vTargetPos = m_vTargetPos;
        m_vTargetPos = vTargetPoint;
        ComputeRouteRoundSmallCar(pPed);
        m_vTargetPos = vTargetPos;
        ((CPed *)pPed)->SetPosition(vPedPos);

        CPointRoute route(*m_pPointRoute);
        m_pPointRoute->Clear();
        m_pPointRoute->Add(vClosestPoint);
        for (int i = 0; i < route.GetSize(); i++)
            m_pPointRoute->Add(route.Get(i));

        const float fOldRadius2 = CPedGeometryAnalyser::ms_fPedNominalRadius;
        CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pVehicle, vClosestPoint);
        CPedGeometryAnalyser::ms_fPedNominalRadius = fOldRadius2;
    }
    m_pPointRoute->Add(vClosestPoint);
    return 0.0f;
}

float CTaskComplexWalkRoundCar::ComputeRouteRoundSmallCar(const CPed *pPed)
{
    CVector vCorners[4];
    CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(pPed->GetPosition().z, *m_pVehicle, vCorners);
    CVector vNormals[4];
    float fDs[4];
    CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(pPed->GetPosition().z, *m_pVehicle, vNormals, fDs);
    const int iSide = CPedGeometryAnalyser::ComputeEntityHitSide(*pPed, *m_pVehicle);
    float fDist;
    if (iSide != -1)
        fDist = fDs[iSide] + DotProduct(vNormals[iSide], pPed->GetPosition());
    else
        fDist = 0.0f;

    if (m_bGoingForDoor)
    {
        float fDists[4];
        bool bInside = true;
        for (int i = 0; i < 4; i++)
        {
            fDists[i] = fDs[i] + DotProduct(vNormals[i], m_vTargetPos);
            if (fDists[i] >= 0.0f)
            {
                bInside = false;
                break;
            }
        }
        if (bInside)
        {
            const int iTargetSide = CPedGeometryAnalyser::ComputeEntityHitSide(m_vTargetPos, *m_pVehicle);
            if (iTargetSide != -1)
                m_vTargetPos += (0.05f - fDists[iTargetSide]) * vNormals[iTargetSide];
        }
    }

    m_iDirectionGoingRoundCar = CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(
        *pPed, *m_pVehicle, m_vTargetPos, *m_pPointRoute, m_iForceThisDirectionRoundCar);
    return fDist;
}

const bool CTaskComplexWalkRoundCar::GoingForDoor() const
{
    if (m_bGoingForDoor && m_pVehicle)
        return m_pVehicle->m_nVehicleFlags.bIsBig;
    return false;
}

const int CTaskComplexWalkRoundBuildingAttempt::ms_iMaxAttempts = 20;
const float CTaskComplexWalkRoundBuildingAttempt::ms_SmallMovedEpsSqr = 4.0f;
const float CTaskComplexWalkRoundBuildingAttempt::ms_LargeMovedEpsSqr = 16.0f;

CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(const int iMoveState, const CVector &vTarget,
                                                                           const CVector &vPos, const CVector &vNormal,
                                                                           const bool bIsHeadOnCollision)
    : m_vTarget(vTarget),
      m_vPos(vPos),
      m_vNormal(vNormal),
      m_TargetEntity(NULL),
      m_iMoveState(iMoveState),
      m_bIsHeadOnCollision(bIsHeadOnCollision),
      m_bRouteComplete(false),
      m_bTrackingEntity(false),
      m_bCrapRouteComplete(false),
      m_bGivingUp(false),
      m_bRouteTaskHasBeenSet(false),
      m_iAttempts(0)
{
    m_vNormal.z = 0.0f;
    m_vNormal.Normalise();
    m_pRoute = new CPointRoute;
    m_pCrapRoute = new CPointRoute;
}

CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(const int iMoveState, CEntity *pTargetEntity,
                                                                           const CVector &vOffset, const CVector &vPos,
                                                                           const CVector &vNormal,
                                                                           const bool bIsHeadOnCollision)
    : m_vPos(vPos),
      m_vNormal(vNormal),
      m_TargetEntity(pTargetEntity),
      m_OffsetVector(vOffset),
      m_iMoveState(iMoveState),
      m_bIsHeadOnCollision(bIsHeadOnCollision),
      m_bRouteComplete(false),
      m_bTrackingEntity(true),
      m_bCrapRouteComplete(false),
      m_bGivingUp(false),
      m_bRouteTaskHasBeenSet(false),
      m_iAttempts(0)
{
    m_vNormal.z = 0.0f;
    m_vNormal.Normalise();
    m_pRoute = new CPointRoute;
    m_pCrapRoute = new CPointRoute;
    m_TargetEntity->RegisterReference(&m_TargetEntity);
}

CTaskComplexWalkRoundBuildingAttempt::~CTaskComplexWalkRoundBuildingAttempt()
{
    if (m_pRoute)
        delete m_pRoute;
    if (m_pCrapRoute)
        delete m_pCrapRoute;
    if (m_TargetEntity)
        m_TargetEntity->CleanUpOldReference(&m_TargetEntity);
}

bool CTaskComplexWalkRoundBuildingAttempt::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    bool bRet = m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    if (bRet == true)
        pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
    return bRet;
}

CTask *CTaskComplexWalkRoundBuildingAttempt::CreateNextSubTask(CPed *pPed)
{
    if (!m_bGivingUp)
    {
        switch (m_pSubTask->GetTaskType())
        {
        case CTaskTypes::TASK_SIMPLE_STAND_STILL:
            break;
        case CTaskTypes::TASK_SIMPLE_HIT_WALL:
        case CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD:
        case CTaskTypes::TASK_SIMPLE_GO_TO_POINT:
            return CreateSubTask(
                m_bRouteComplete ? CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING : CTaskTypes::TASK_SIMPLE_LOOK_ABOUT, pPed);
        case CTaskTypes::TASK_SIMPLE_LOOK_ABOUT:
            return CreateSubTask(
                m_bRouteComplete ? CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING : CTaskTypes::TASK_SIMPLE_LOOK_ABOUT, pPed);
        case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
            return CreateSubTask(CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE, pPed);
        case CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE:
            return NULL;
        }
    }
    pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
    return NULL;
}

CTask *CTaskComplexWalkRoundBuildingAttempt::CreateFirstSubTask(CPed *pPed)
{
    if (m_bTrackingEntity)
    {
        if (!m_TargetEntity)
        {
            pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
            return NULL;
        }
        m_vTarget = m_TargetEntity->GetMatrix() * m_OffsetVector;
    }
    pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = true;
    switch (m_iMoveState)
    {
    case PEDMOVE_STILL:
    case PEDMOVE_TURN_L:
    case PEDMOVE_TURN_R:
        return new CTaskSimpleScratchHead();
    case PEDMOVE_RUN:
    case PEDMOVE_SPRINT:
        return new CTaskSimpleHitWall();
    case PEDMOVE_WALK:
        return new CTaskSimpleScratchHead();
    default:
        pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
        return NULL;
    }
}

void CTaskComplexWalkRoundBuildingAttempt::ComputeMoveDir(const CPed &ped, CVector &vMoveDir) const
{
    CVector vDiff = m_vTarget - ped.GetPosition();
    vMoveDir = m_vNormal;
    float fDot = vDiff.x * m_vNormal.x + vDiff.y * m_vNormal.y + m_vNormal.z * 0.0f;
    vMoveDir.z = 0.0f;
    vMoveDir.x = vDiff.x - vMoveDir.x * fDot;
    vMoveDir.y = vDiff.y - vMoveDir.y * fDot;
    if (vMoveDir.x * vMoveDir.x + vMoveDir.y * vMoveDir.y + 0.0f >= 1.0e-8f)
        vMoveDir.Normalise();
    else
        vMoveDir = ped.GetMatrix().GetRight();
}

void CTaskComplexWalkRoundBuildingAttempt::AddNormalToMoveDir(CVector &vMoveDir) const
{
    vMoveDir += 0.35f * m_vNormal;
}

void CTaskComplexWalkRoundBuildingAttempt::ComputeRoute(const CPed &ped)
{
    const CVector vHeightOffset(0.0f, 0.0f, -0.5f);
    CVector vMoveDir, vInitialMoveDir, n, v1, v1Prime, v2Prime, v2, vMoveDirNormalised;
    m_pRoute->Clear();
    m_iAttempts++;
    if (m_iAttempts >= ms_iMaxAttempts)
    {
        if (!m_bCrapRouteComplete)
            ComputeCrapRoute(ped);
        *m_pRoute = *m_pCrapRoute;
        m_bRouteComplete = true;
        return;
    }

    int iBlockedSides = 0;
    const int iMaxBlockedSides = m_bIsHeadOnCollision + 1;
    n = m_vNormal * 2.0f;
    for (int i = 1; i >= -1; i -= 3 - m_bIsHeadOnCollision)
    {
        ComputeMoveDir(ped, vInitialMoveDir);
        const float fRandom = CGeneral::GetRandomNumberInRange(-0.2f, 0.2f) + m_iAttempts;
        vMoveDir = 0.35f * m_vNormal + vInitialMoveDir * fRandom * (float)i;
        vMoveDirNormalised = vMoveDir;
        vMoveDirNormalised.Normalise();
        vMoveDirNormalised *= 0.7f;
        v1 = m_vPos + vMoveDir + vHeightOffset;
        v2 = v1 - vMoveDirNormalised;
        if (CWorld::GetIsLineOfSightClear(ped.GetPosition() + vHeightOffset, v1, true, false, false, false, false,
                                          false, false))
        {
            if (CWorld::GetIsLineOfSightClear(v1, m_vTarget, true, false, false, false, false, false, false))
            {
                m_pRoute->Add(v1);
                m_bRouteComplete = true;
                return;
            }
            v1Prime = v1 - n;
            v2Prime = v2 - n;
            if (CWorld::GetIsLineOfSightClear(v1, v1Prime, true, false, false, false, false, false, false) &&
                CWorld::GetIsLineOfSightClear(v2, v2Prime, true, false, false, false, false, false, false))
            {
                if (!m_bCrapRouteComplete)
                {
                    m_pCrapRoute->Clear();
                    m_pCrapRoute->Add(v1);
                    m_pCrapRoute->Add(v1Prime);
                    m_bCrapRouteComplete = true;
                }
                if (CWorld::GetIsLineOfSightClear(v1Prime, m_vTarget, true, false, false, false, false, false, false))
                {
                    m_pRoute->Add(v1);
                    m_pRoute->Add(v1Prime);
                    m_bRouteComplete = true;
                }
            }
        }
        else
            iBlockedSides++;
    }
    if (iBlockedSides == iMaxBlockedSides && m_iAttempts == 1)
        m_iAttempts = ms_iMaxAttempts;
}

void CTaskComplexWalkRoundBuildingAttempt::ComputeCrapRoute(const CPed &ped)
{
    const int iRand1 = rand();
    const CVector vNormal = m_vNormal;
    CVector vTarget(0.0f, 0.0f, 1.0f);
    const CVector vSide = CrossProduct(m_vNormal, vTarget);
    const int iRand2 = rand();
    const float fNormalDist = iRand1 * (1.0f / 2147483648.0f) + 0.0f + 1.0f;
    const float fSideDist = iRand2 * (1.0f / 2147483648.0f) * 2.0f + -1.0f;
    CVector vStart = ped.GetPosition();
    vStart.z += -0.5f;
    vTarget = vStart + vNormal * fNormalDist + vSide * fSideDist;
    CColPoint colPoint;
    CEntity *pEntity;
    if (CWorld::ProcessLineOfSight(vStart, vTarget, colPoint, pEntity, true, false, false, false, false, false, false,
                                   false))
    {
        CVector vDiff = colPoint.GetPosition() - vStart;
        if (vDiff.NormaliseAndMag() < 0.35f)
            return;
        vTarget = colPoint.GetPosition() - vDiff * 0.35f;
    }
    m_pCrapRoute->Add(vTarget);
    m_bCrapRouteComplete = true;
}

CTask *CTaskComplexWalkRoundBuildingAttempt::ControlSubTask(CPed *pPed)
{
    if (m_bGivingUp)
        return m_pSubTask;
    if (m_bTrackingEntity)
    {
        if (!m_TargetEntity ||
            (m_TargetEntity->GetMatrix() * m_OffsetVector - m_vTarget).MagnitudeSqr() > ms_LargeMovedEpsSqr)
        {
            m_bGivingUp = true;
            return new CTaskSimpleStandStill(1000, false, false, 8.0f);
        }
    }
    if (!m_bRouteComplete)
        ComputeRoute(*pPed);
    else if (!m_bRouteTaskHasBeenSet && m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
    {
        m_bRouteTaskHasBeenSet = true;
        if (m_pRoute->GetSize())
            return new CTaskComplexFollowPointRoute(m_iMoveState, *m_pRoute, 0,
                                                    CTaskComplexFollowPointRoute::ms_fTargetRadius,
                                                    CTaskComplexFollowPointRoute::ms_fTargetRadius, false, false, true);
        m_bGivingUp = true;
        return new CTaskSimpleHitWall();
    }
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE &&
        pPed->GetPedIntelligence()->GetStaticCounter() > CPedIntelligence::ms_iStaticCounterStuckCount &&
        m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
    {
        m_bGivingUp = true;
        return new CTaskSimpleHitWall();
    }
    return m_pSubTask;
}

CTask *CTaskComplexWalkRoundBuildingAttempt::CreateSubTask(const int iSubTaskType, CPed *pPed) const
{
    CTask *pTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        pTask = new CTaskSimpleStandStill(1000, false, false, 8.0f);
        break;
    case CTaskTypes::TASK_SIMPLE_HIT_WALL:
        pTask = new CTaskSimpleHitWall();
        break;
    case CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD:
        pTask = new CTaskSimpleScratchHead();
        break;
    case CTaskTypes::TASK_SIMPLE_LOOK_ABOUT:
        pTask = new CTaskSimpleLookAbout(1000);
        break;
    case CTaskTypes::TASK_SIMPLE_GO_TO_POINT:
        pTask = new CTaskSimpleGoToPoint(m_iMoveState, m_vTarget, CTaskSimpleGoTo::ms_fTargetRadius, false, false);
        break;
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
    {
        CVector vDir = m_pRoute->Get(0) - pPed->GetPosition();
        vDir.Normalise();
        pTask = new CTaskSimpleAchieveHeading(
            CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(vDir.x, vDir.y, 0.0f, 0.0f)), 1.0f, 0.1f);
        break;
    }
    case CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE:
        pTask =
            new CTaskComplexFollowPointRoute(m_iMoveState, *m_pRoute, 0, CTaskComplexFollowPointRoute::ms_fTargetRadius,
                                             CTaskComplexFollowPointRoute::ms_fTargetRadius, false, false, true);
        break;
    }
    return pTask;
}

const int CTaskComplexWalkRoundObject::ms_iWalkRoundTimeRunning = 4000;
const int CTaskComplexWalkRoundObject::ms_iWalkRoundTimeWalking = 8000;
const float CTaskComplexWalkRoundObject::ms_fObjectPosChangedThresholdSq = 0.0625f;
const float CTaskComplexWalkRoundObject::ms_fObjectDotAngleChangedThreshold = 0.9f;

CTaskComplexWalkRoundObject::CTaskComplexWalkRoundObject(const int iMoveState, const CVector &vTargetPos,
                                                         CEntity *pObject)
    : m_iMoveState(iMoveState),
      m_vTargetPos(vTargetPos),
      m_pObject(pObject),
      m_timer()
{
    if (m_pObject)
        m_pObject->RegisterReference(&m_pObject);
    m_pPointRoute = new CPointRoute;
}

CTaskComplexWalkRoundObject::~CTaskComplexWalkRoundObject()
{
    if (m_pObject)
        m_pObject->CleanUpOldReference(&m_pObject);
    if (m_pPointRoute)
        delete m_pPointRoute;
}

CTask *CTaskComplexWalkRoundObject::CreateNextSubTask(CPed *pPed)
{
    if (!m_pObject)
        return NULL;
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
    {
        if (m_pPointRoute->GetSize())
            return CreateRouteTask(pPed);
        CVector vClosestPoint;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(*pPed, *m_pObject, vClosestPoint);
        if (CPedGeometryAnalyser::ComputeEntityHitSide(vClosestPoint, *m_pObject) ==
            CPedGeometryAnalyser::ComputeEntityHitSide(m_vTargetPos, *m_pObject))
        {
            m_pPointRoute->Add(vClosestPoint);
            CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pObject, vClosestPoint);
            m_pPointRoute->Add(vClosestPoint);
            return CreateRouteTask(pPed);
        }
        return new CTaskComplexGoToPointAndStandStill(
            PEDMOVE_WALK, vClosestPoint, CTaskComplexGoToPointAndStandStill::ms_fTargetRadius,
            CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance, false, false);
    }

    case CTaskTypes::TASK_COMPLEX_GO_TO_POINT_AND_STAND_STILL:
        return CreateRouteTask(pPed);
    default:
        return NULL;
    }
}

CTask *CTaskComplexWalkRoundObject::CreateFirstSubTask(CPed *pPed)
{
    if (!m_pObject)
        return NULL;
    m_pPointRoute->Clear();
    float fDist = ComputeRoute(pPed);
    if (!m_pPointRoute->GetSize())
        return NULL;

    m_timer.Set(CTimer::GetTimeInMilliseconds(),
                m_iMoveState == PEDMOVE_WALK ? ms_iWalkRoundTimeWalking : ms_iWalkRoundTimeRunning);
    m_ObjectPos = m_pObject->GetPosition();
    m_ObjectForwardsVec = m_pObject->GetMatrix().GetForward();
    m_ObjectRightVec = m_pObject->GetMatrix().GetRight();

    CVector vDir = m_pPointRoute->Get(0) - pPed->GetPosition();
    float fDistToFirst = vDir.NormaliseAndMag();
    float fMinDist = 6.0f;
    if (m_iMoveState == PEDMOVE_RUN)
        fMinDist = 4.0f;
    if (m_iMoveState == PEDMOVE_WALK)
        fMinDist = 2.0f;
    if (fDistToFirst > fMinDist && fDist > fMinDist && DotProduct(vDir, pPed->m_pMat->GetForward()) > 0.0f)
        return CreateRouteTask(pPed);

    CVector vToFirst = m_pPointRoute->Get(0) - pPed->GetPosition();
    float fHeading =
        CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(vToFirst.x, vToFirst.y, 0.0f, 0.0f));
    return new CTaskSimpleAchieveHeading(fHeading, 1.0f, 0.2f);
}

CTask *CTaskComplexWalkRoundObject::CreateRouteTask(const CPed *pPed) const
{
    CTask *pTask = NULL;
    if (m_pPointRoute->GetSize())
        pTask = new CTaskComplexFollowPointRoute(
            m_iMoveState, *m_pPointRoute, 0, CTaskComplexFollowPointRoute::ms_fTargetRadius, 0.0f, true, false, false);
    return pTask;
}

float CTaskComplexWalkRoundObject::ComputeRoute(CPed *pPed)
{
    const float fOldRadius = CPedGeometryAnalyser::ms_fPedNominalRadius;
    CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
    CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(*pPed, *m_pObject, m_vTargetPos, *m_pPointRoute, 0);
    CPedGeometryAnalyser::ms_fPedNominalRadius = fOldRadius;

    CVector vNormals[4];
    float fDs[4];
    CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(pPed->GetPosition().z, *m_pObject, vNormals, fDs);
    const int iSide = CPedGeometryAnalyser::ComputeEntityHitSide(pPed->GetPosition(), *m_pObject);
    return DotProduct(vNormals[iSide], pPed->GetPosition()) + fDs[iSide];
}

CTask *CTaskComplexWalkRoundObject::ControlSubTask(CPed *pPed)
{
    if (m_pObject &&
        !(m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE && m_timer.IsOutOfTime()) &&
        pPed->GetPedIntelligence()->GetStaticCounter() <= CPedIntelligence::ms_iStaticCounterStuckCount)
    {
        if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_STAND_STILL)
            return m_pSubTask;
        if ((m_ObjectPos - m_pObject->GetPosition()).MagnitudeSqr() <= ms_fObjectPosChangedThresholdSq &&
            DotProduct(m_ObjectForwardsVec, m_pObject->GetMatrix().GetForward()) >=
                ms_fObjectDotAngleChangedThreshold &&
            DotProduct(m_ObjectRightVec, m_pObject->GetMatrix().GetRight()) >= ms_fObjectDotAngleChangedThreshold)
            return m_pSubTask;
    }
    if (m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
        return new CTaskSimpleStandStill(500, false, false, 8.0f);
    return m_pSubTask;
}

CTask *CTaskComplexWalkRoundObject::CreateSubTask(const int iSubTaskType, const CPed *pPed) const
{
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE:
        return CreateRouteTask(pPed);

    case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        return new CTaskSimpleStandStill(500, false, false, 8.0f);
    default:
        return NULL;
    }
}

CTaskComplexMoveBackAndJump::CTaskComplexMoveBackAndJump()
{
}

CTaskComplexMoveBackAndJump::~CTaskComplexMoveBackAndJump()
{
}

CTask *CTaskComplexMoveBackAndJump::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_HIT_WALL)
        return CreateSubTask(CTaskTypes::TASK_COMPLEX_JUMP);
    return NULL;
}

CTask *CTaskComplexMoveBackAndJump::CreateFirstSubTask(CPed *pPed)
{
    return CreateSubTask(CTaskTypes::TASK_SIMPLE_HIT_WALL);
}

CTask *CTaskComplexMoveBackAndJump::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTask *CTaskComplexMoveBackAndJump::CreateSubTask(const int iSubTaskType) const
{
    CTask *pTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_COMPLEX_JUMP:
        pTask = new CTaskComplexJump(0);
        break;

    case CTaskTypes::TASK_SIMPLE_HIT_WALL:
        pTask = new CTaskSimpleHitWall();
        break;
    }
    return pTask;
}

CTaskComplexEvasiveCower::CTaskComplexEvasiveCower(CEntity *pTargetEntity, const CVector &vMoveDir)
    : m_vMoveDir(vMoveDir),
      m_pTargetEntity(pTargetEntity)
{
    if (m_pTargetEntity)
        m_pTargetEntity->RegisterReference(&m_pTargetEntity);
}

CTaskComplexEvasiveCower::~CTaskComplexEvasiveCower()
{
    if (m_pTargetEntity)
        m_pTargetEntity->CleanUpOldReference(&m_pTargetEntity);
}

float CTaskComplexEvasiveCower::ComputeTargetHeading() const
{
    return CGeneral::GetRadianAngleBetweenPoints(-m_vMoveDir.x, -m_vMoveDir.y, 0.0f, 0.0f);
}

CTask *CTaskComplexEvasiveCower::CreateSubTask(const int iSubTaskType) const
{
    CTask *pTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        pTask = new CTaskSimpleAchieveHeading(ComputeTargetHeading(), 2.0f,
                                              CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
        break;

    case CTaskTypes::TASK_SIMPLE_COWER:
        pTask = new CTaskSimpleCower();
        break;
    }
    return pTask;
}

CTask *CTaskComplexEvasiveCower::CreateNextSubTask(CPed *pPed)
{
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        return CreateSubTask(CTaskTypes::TASK_SIMPLE_COWER);

    case CTaskTypes::TASK_SIMPLE_COWER:
        return CreateSubTask(CTaskTypes::TASK_FINISHED);
    default:
        return NULL;
    }
}

CTask *CTaskComplexEvasiveCower::CreateFirstSubTask(CPed *pPed)
{
    return CreateSubTask(CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING);
}

CTask *CTaskComplexEvasiveCower::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

CTask *CTaskComplexDiveFromAttachedEntityAndGetUp::CreateNextSubTask(CPed *pPed)
{
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING)
        pPed->DettachPedFromEntity();
    return CTaskComplexEvasiveDiveAndGetUp::CreateNextSubTask(pPed);
}

CTask *CTaskComplexDiveFromAttachedEntityAndGetUp::CreateFirstSubTask(CPed *pPed)
{
    if (pPed->m_pAttachToEntity)
    {
        const int iSide = CPedGeometryAnalyser::ComputeEntityHitSide(*pPed, *pPed->m_pAttachToEntity);
        CVector vDirs[4];
        CPedGeometryAnalyser::ComputeEntityDirs(*pPed->m_pAttachToEntity, vDirs);
        m_vDiveDir = vDirs[iSide];
        if ((iSide == 0 || iSide == 2) && pPed->m_pAttachToEntity->GetType() == ENTITY_TYPE_VEHICLE &&
            DotProduct(((CPhysical *)pPed->m_pAttachToEntity)->m_vecMoveSpeed, m_vDiveDir) > 0.0f)
        {
            CVector vNormals[4];
            float fDs[4];
            CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(pPed->GetPosition().z, *pPed->m_pAttachToEntity,
                                                                 vNormals, fDs);
            const CVector &vPos = pPed->GetPosition();
            if (ABS(DotProduct(vNormals[1], vPos) + fDs[1]) < ABS(DotProduct(vNormals[3], vPos) + fDs[3]))
                m_vDiveDir = vDirs[1];
            else
                m_vDiveDir = vDirs[3];
        }
    }
    else
        m_vDiveDir = pPed->m_pMat->GetForward();
    if (pPed->m_pAttachToEntity)
        pPed->m_fAttachHeadingLimit = TWOPI;
    return CreateSubTask(!m_bAchieveHeadingFirst ? CTaskTypes::TASK_SIMPLE_EVASIVE_DIVE
                                                 : CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING);
}

CTask *CTaskComplexDiveFromAttachedEntityAndGetUp::ControlSubTask(CPed *pPed)
{
    return m_pSubTask;
}

const float CTaskComplexWalkRoundFire::ms_fFireRadius = 3.0f;

CTaskComplexWalkRoundFire::CTaskComplexWalkRoundFire(const int iMoveState, const CVector &vFirePos,
                                                     const float fFireRadius, const CVector &vTarget)
    : m_iMoveState(iMoveState),
      m_vFirePos(vFirePos),
      m_fFireRadius(fFireRadius),
      m_vTarget(vTarget)
{
}

CTaskComplexWalkRoundFire::~CTaskComplexWalkRoundFire()
{
}

CTask *CTaskComplexWalkRoundFire::CreateNextSubTask(CPed *pPed)
{
    return NULL;
}

CTask *CTaskComplexWalkRoundFire::CreateFirstSubTask(CPed *pPed)
{
    m_vStartPos = pPed->GetPosition();
    CVector vDetourTarget;
    ComputeDetourTarget(*pPed, vDetourTarget);
    return new CTaskSimpleGoToPoint(m_iMoveState, vDetourTarget, CTaskSimpleGoTo::ms_fTargetRadius, false, false);
}

CTask *CTaskComplexWalkRoundFire::ControlSubTask(CPed *pPed)
{
    CVector vDetourTarget;
    ComputeDetourTarget(*pPed, vDetourTarget);
    ((CTaskSimpleGoToPoint *)m_pSubTask)->SetTarget(vDetourTarget, CTaskSimpleGoTo::ms_fTargetRadius, false);
    return m_pSubTask;
}

void CTaskComplexWalkRoundFire::ComputeDetourTarget(const CPed &ped, CVector &vDetourTarget)
{
    CColSphere sphere;
    sphere.Set(m_fFireRadius, m_vFirePos, 0, 0, 255);
    CVector vMid;
    CPedGeometryAnalyser::ComputeRouteRoundSphere(ped, sphere, m_vStartPos, m_vTarget, vMid, vDetourTarget);
}
