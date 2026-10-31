// Work in progress: 225 of the 235 functions in the compiled draft match (header inlines and weak copies included);
// every function is drafted, and the .text order is the original's (WalkRoundCar::ControlSubTask is defined before
// ComputeRoute, as the DWARF's lines have it, and WalkRoundObject::CreateNextSubTask calls CreateSubTask, which the
// DWARF shows inlined there, so its out-of-line copy follows it). Left:
// - CTaskSimpleKillPedWithCar::ProcessPed (same size): float register allocation in the opening dot products and
//   col-model loads; the DWARF's inlined CModelInfo::GetColModel, the fCarWidth/fCarLengthToFront/fCarLengthToBack/
//   fCarHeight declaration order (lines 799-802) and the lateral branch's const fCarLength local aren't applied yet
// - CTaskComplexWalkRoundCar: ControlSubTask (472 against 480: the newTaskType test comes right after the distance
//   test, the original has it after the forward dot product; tried every operand order, nested ifs and a bool local),
//   CreateFirstSubTask (620 against 624: the original tests bIsBig and the dot product before distToClosestSide;
//   the DWARF's locals are distToClosestSide, iDuration, mat, vecToFirst, l, dot, mindist, min_dot, pTaskEnterCar),
//   ComputeRouteRoundBigCar (same size: block 2's v0 and vTargetPos stack slots swapped), ComputeRouteRoundSmallCar
//   (same size: in the four plane tests the original loads each normal before the target); ComputeRoute only differs
//   in its tail-call offset
// - CTaskComplexWalkRoundBuildingAttempt::ComputeRoute (1184 against 1176: the original keeps &v1 in fp across the
//   loop, and its compare/branch forms after the v1->v1Prime and v1Prime->target line-of-sight calls differ)
// - CTaskComplexDiveFromAttachedEntityAndGetUp::CreateNextSubTask (tail-call offset)
// - CTaskSimpleHitFromBehind::Serialize: the weak inline copy (discarded at link; AddDataFence and
//   ClassSerializeError aren't inline in our headers)
// In ComputeCrapRoute, crapRouteMag = 0.7f and crapRouteHalfMag = crapRouteMag * 0.5f are unconfirmed (only 0.35f is
// in the code).
// Matching shapes: two-case switches compare in reverse source order (cases written in the reverse of the original's
// compare order); two adjacent member stores come out in reverse source order (the FinishAnim callbacks); a value
// built in a local then stored once (DamageCarBonnet's bonnet speed); a helper called with constant arguments in both
// arms of an if/else is only inlined with one call per arm, each assigning a local and breaking; call arguments
// computed before `new` keep its result in r0 through the constructor.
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
    CTask *pSubTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_KILL_PED_WITH_CAR:
        pSubTask = new CTaskSimpleKillPedWithCar(m_pVehicle, m_fImpulseMagnitude);
        break;
    case CTaskTypes::TASK_SIMPLE_HURT_PED_WITH_CAR:
        pSubTask = new CTaskSimpleHurtPedWithCar(m_pVehicle, m_fImpulseMagnitude);
        break;
    case CTaskTypes::TASK_COMPLEX_EVASIVE_STEP:
        pSubTask = new CTaskComplexEvasiveStep(m_pVehicle, m_vMoveDir);
        break;
    case CTaskTypes::TASK_SIMPLE_HIT_BEHIND:
        pSubTask = new CTaskSimpleHitFromBehind();
        break;
    case CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP:
    {
        AnimationId animID;
        switch (m_iPedHitSide)
        {
        case 1:
            animID = ANIM_STD_HIGHIMPACT_LEFT;
            break;
        case 2:
            animID = ANIM_STD_HIGHIMPACT_FRONT;
            break;
        case 3:
            animID = ANIM_STD_HIGHIMPACT_RIGHT;
            break;
        default:
            animID = ANIM_STD_HIGHIMPACT_BACK;
            break;
        }
        pSubTask = new CTaskComplexFallAndGetUp(animID, ANIM_STD_PED, m_iDownTime);
        break;
    }
    case CTaskTypes::TASK_NONE:
        pSubTask = new CTaskSimpleNone();
        break;
    }
    return pSubTask;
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
    CVector vDiff;
    vDiff.FromSubtract(vPedPos, vVehPos);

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
        const CMatrix &mat = m_pVehicle->GetMatrix();
        const CVector &vForward = mat.GetForward();
        const CVector &vUp = mat.GetUp();

        float fMaxHeight;
        float fLongDistanceToMaxHeightPoint;
        if (vForward.z < -0.2f)
        {
            CVector vForwards;
            vForwards.FromMultiply(vForward, fCarLengthToBack);
            CVector vUpwards;
            vUpwards.FromMultiply(vUp, fCarHeight);
            CVector vTopPoint;
            vTopPoint.FromAdd(vForwards, vUpwards);
            vTopPoint += vVehPos;
            fMaxHeight = vTopPoint.z;
            fLongDistanceToMaxHeightPoint =
                fForwardSpeed > 0.0f ? fCarLengthToFront - fCarLengthToBack : -fCarLengthToBack;
        }
        else if (vForward.z > 0.1f)
        {
            CVector vForwards;
            vForwards.FromMultiply(vForward, fCarLengthToFront);
            CVector vUpwards;
            vUpwards.FromMultiply(vUp, fCarHeight);
            CVector vTopPoint;
            vTopPoint.FromAdd(vForwards, vUpwards);
            vTopPoint += vVehPos;
            fMaxHeight = vTopPoint.z;
            fLongDistanceToMaxHeightPoint =
                fForwardSpeed > 0.0f ? fCarLengthToFront : fCarLengthToFront - fCarLengthToBack;
        }
        else
        {
            CVector vUpwards;
            vUpwards.FromMultiply(vUp, fCarHeight);
            CVector vTopPoint = vUpwards;
            vTopPoint += vVehPos;
            fMaxHeight = vTopPoint.z;
            fLongDistanceToMaxHeightPoint = fForwardSpeed > 0.0f ? fCarLengthToFront : -fCarLengthToBack;
        }

        const float fRiseTime = fLongDistanceToMaxHeightPoint / m_pVehicle->m_vecMoveSpeed.Magnitude();
        const float fReqRiseSpeed = (fMaxHeight - pPed->GetPosition().z) / fRiseTime;

        CVector vRiseVelocity = m_pVehicle->m_vecMoveSpeed;
        vRiseVelocity.Normalise();
        vRiseVelocity *= fReqRiseSpeed;
        pPed->m_vecMoveSpeed = vRiseVelocity;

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
    pPed->SetIsStanding(false);
    if (iPedPushDir == 4)
        pPed->m_nPedFlags.bKnockedUpIntoAir = true;
    else
        pPed->m_nPedFlags.bKnockedUpIntoAir = false;

    CVector vForce = vDiff;
    vForce.Normalise();
    vForce *= MIN(1.0f, m_pVehicle->m_fMass / 1400.0f) * -100.0f;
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
    const int iPedHitDir = CPedGeometryAnalyser::ComputePedHitSide(*pPed, *m_pVehicle);
    CPedDamageResponseCalculator damageResponseCalculator(m_pVehicle, ms_fDamage, WEAPONTYPE_RAMMEDBYCAR,
                                                          PED_SPHERE_CHEST, false);
    CEventDamage event(m_pVehicle, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_RAMMEDBYCAR, PED_SPHERE_CHEST,
                       iPedHitDir, false, pPed->m_nPedFlags.bInVehicle);
    if (event.AffectsPed(pPed) == true)
        damageResponseCalculator.ComputeDamageResponse(pPed, event.GetDamageResponseData(), true);
    m_bWillKillPed = event.GetDamageResponseData().m_bKilled;
    if (m_bWillKillPed)
        pPed->GetPedIntelligence()->AddEvent(event, false);
    pPed->SetIsStanding(false);
    pPed->m_nPedFlags.bKnockedUpIntoAir = false;
    pPed->m_vecMoveSpeed = CVector(m_pVehicle->m_vecMoveSpeed.x * 0.75f, m_pVehicle->m_vecMoveSpeed.y * 0.75f, 0.0f);
    CVector vForce;
    vForce.FromSubtract(pPed->GetPosition(), m_pVehicle->GetPosition());
    vForce.Normalise();
    vForce *= MIN(1.0f, m_pVehicle->m_fMass / 1400.0f) * -60.0f;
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

    if (m_pVehicle)
    {
        CMatrix &mat = m_pVehicle->GetMatrix();
        CVector diff = m_VehiclePos - m_pVehicle->GetPosition();
        if (diff.MagnitudeSqr() <= ms_fVehiclePosChangedThresholdSq &&
            DotProduct(m_VehicleForwardsVec, mat.GetForward()) >= ms_fVehicleDotAngleChangedThreshold &&
            iNewSubTaskType == CTaskTypes::TASK_NONE &&
            DotProduct(m_VehicleRightVec, mat.GetRight()) >= ms_fVehicleDotAngleChangedThreshold)
            return m_pSubTask;
    }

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

float CTaskComplexWalkRoundCar::ComputeRoute(const CPed *pPed)
{
    if (m_pVehicle->m_nVehicleFlags.bIsBig)
    {
        ComputeRouteRoundBigCar(pPed);
        return 0.0f;
    }
    return ComputeRouteRoundSmallCar(pPed);
}

float CTaskComplexWalkRoundCar::ComputeRouteRoundBigCar(const CPed *pPed)
{
    const int iSide = CPedGeometryAnalyser::ComputeEntityHitSide(*pPed, *m_pVehicle);
    const int iTargetSide = CPedGeometryAnalyser::ComputeEntityHitSide(m_vTargetPos, *m_pVehicle);
    if (iSide == iTargetSide)
    {
        CVector v0, v1;
        const float f = CPedGeometryAnalyser::ms_fPedNominalRadius;
        CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(*pPed, *m_pVehicle, v0);
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pVehicle, v1);
        CPedGeometryAnalyser::ms_fPedNominalRadius = f;
        m_pPointRoute->Add(v0);
        m_pPointRoute->Add(v1);
    }
    else
    {
        CVector vTargetPos, v0;
        float f = CPedGeometryAnalyser::ms_fPedNominalRadius;
        CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(*pPed, *m_pVehicle, v0);
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pVehicle, vTargetPos);
        CPedGeometryAnalyser::ms_fPedNominalRadius = f;

        const CVector vPedPos = pPed->GetPosition();
        ((CPed *)pPed)->SetPosition(v0);
        CVector v1 = m_vTargetPos;
        m_vTargetPos = vTargetPos;
        ComputeRouteRoundSmallCar(pPed);
        m_vTargetPos = v1;
        ((CPed *)pPed)->SetPosition(vPedPos);

        CPointRoute route(*m_pPointRoute);
        m_pPointRoute->Clear();
        m_pPointRoute->Add(v0);
        for (int i = 0; i < route.GetSize(); i++)
            m_pPointRoute->Add(route.Get(i));

        f = CPedGeometryAnalyser::ms_fPedNominalRadius;
        CPedGeometryAnalyser::ms_fPedNominalRadius = 0.7f;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pVehicle, vTargetPos);
        CPedGeometryAnalyser::ms_fPedNominalRadius = f;
        m_pPointRoute->Add(vTargetPos);
    }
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
    CTask *pNextSubTask = NULL;
    if (m_bGivingUp)
    {
        pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
        return NULL;
    }
    switch (m_pSubTask->GetTaskType())
    {
    case CTaskTypes::TASK_SIMPLE_HIT_WALL:
    case CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD:
    case CTaskTypes::TASK_SIMPLE_GO_TO_POINT:
        if (m_bRouteComplete)
        {
            pNextSubTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING, pPed);
        }
        else
        {
            pNextSubTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_LOOK_ABOUT, pPed);
        }
        break;
    case CTaskTypes::TASK_SIMPLE_LOOK_ABOUT:
        if (m_bRouteComplete)
        {
            pNextSubTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING, pPed);
        }
        else
        {
            pNextSubTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_LOOK_ABOUT, pPed);
        }
        break;
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
        pNextSubTask = CreateSubTask(CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE, pPed);
        break;
    case CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE:
        pNextSubTask = NULL;
        break;
    case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
        break;
    default:
        pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
        break;
    }
    return pNextSubTask;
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
        m_vTarget.FromMultiply(m_TargetEntity->GetMatrix(), m_OffsetVector);
    }
    pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = true;
    CTask *pFirstSubTask = NULL;
    switch (m_iMoveState)
    {
    case PEDMOVE_WALK:
        pFirstSubTask = new CTaskSimpleScratchHead();
        break;
    case PEDMOVE_RUN:
    case PEDMOVE_SPRINT:
        pFirstSubTask = new CTaskSimpleHitWall();
        break;
    case PEDMOVE_STILL:
    case PEDMOVE_TURN_L:
    case PEDMOVE_TURN_R:
        pFirstSubTask = new CTaskSimpleScratchHead();
        break;
    default:
        pPed->m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
        break;
    }
    return pFirstSubTask;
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
    const CVector vHeightOffset(0.0f, 0.0f, 0.5f);
    CVector vMoveDir, n, v1, v1Prime, v2, v2Prime, vInitialMoveDir, vMoveDirNormalised;
    int iBlockedSides = 0;
    const int iMaxBlockedSides = m_bIsHeadOnCollision ? 2 : 1;

    m_pRoute->Clear();

    m_iAttempts++;

    if (m_iAttempts < ms_iMaxAttempts)
    {
        n.FromMultiply(m_vNormal, 2.0f);

        int i = 1;
        while (i >= -1)
        {
            ComputeMoveDir(ped, vInitialMoveDir);
            vMoveDir = vInitialMoveDir;
            const float fRandom = CGeneral::GetRandomNumberInRange(-0.2f, 0.2f) + m_iAttempts;
            vMoveDir *= fRandom;
            vMoveDir *= (float)i;
            AddNormalToMoveDir(vMoveDir);
            vMoveDirNormalised = vMoveDir;
            vMoveDirNormalised.Normalise();
            vMoveDirNormalised *= 0.7f;

            i = i - 3 + m_bIsHeadOnCollision;

            v1.FromAdd(vMoveDir, m_vPos);
            v1.z -= vHeightOffset.z;
            v2.FromSubtract(v1, vMoveDirNormalised);

            if (CWorld::GetIsLineOfSightClear(ped.GetPosition() - vHeightOffset, v1, true, false, false, false, false,
                                              false, false) == true)
            {
                if (CWorld::GetIsLineOfSightClear(v1, m_vTarget, true, false, false, false, false, false, false) ==
                    true)
                {
                    m_pRoute->Add(v1);
                    m_bRouteComplete = true;
                    return;
                }

                v1Prime.FromSubtract(v1, n);
                v2Prime.FromSubtract(v2, n);
                if (CWorld::GetIsLineOfSightClear(v1, v1Prime, true, false, false, false, false, false, false) ==
                        true &&
                    CWorld::GetIsLineOfSightClear(v2, v2Prime, true, false, false, false, false, false, false) == true)
                {
                    if (!m_bCrapRouteComplete)
                    {
                        m_pCrapRoute->Clear();
                        m_pCrapRoute->Add(v1);
                        m_pCrapRoute->Add(v1Prime);
                        m_bCrapRouteComplete = true;
                    }
                    if (CWorld::GetIsLineOfSightClear(v1Prime, m_vTarget, true, false, false, false, false, false,
                                                      false))
                    {
                        m_pRoute->Add(v1);
                        m_pRoute->Add(v1Prime);
                        m_bRouteComplete = true;
                    }
                }
            }
            else
            {
                iBlockedSides++;
            }
        }

        if (iBlockedSides == iMaxBlockedSides && m_iAttempts == 1)
            m_iAttempts = ms_iMaxAttempts;
    }
    else
    {
        if (false == m_bCrapRouteComplete)
            ComputeCrapRoute(ped);
        *m_pRoute = *m_pCrapRoute;
        m_bRouteComplete = true;
    }
}

void CTaskComplexWalkRoundBuildingAttempt::ComputeCrapRoute(const CPed &ped)
{
    float r1, r2;
    CVector v1, vTangent, vMoveDir;
    const CVector vHeightOffset(0.0f, 0.0f, 0.5f);

    const float crapRouteMag = 0.7f;
    const float crapRouteHalfMag = crapRouteMag * 0.5f;

    r1 = CGeneral::GetRandomNumberInRange(0.0f, 1.0f) + 1.0f;
    vMoveDir = m_vNormal * r1;
    vTangent = CrossProduct(m_vNormal, CVector(0.0f, 0.0f, 1.0f));
    r2 = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
    vTangent *= r2;
    vMoveDir += vTangent;

    CVector pedPos = ped.GetPosition() - vHeightOffset;
    v1.FromAdd(pedPos, vMoveDir);

    CColPoint cp;
    CEntity *hitEntity;
    bool los_clear =
        !CWorld::ProcessLineOfSight(pedPos, v1, cp, hitEntity, true, false, false, false, false, false, false, false);

    if (los_clear)
    {
        m_pCrapRoute->Add(v1);
        m_bCrapRouteComplete = true;
    }
    else
    {
        CVector vec = cp.GetPosition() - pedPos;
        float m = vec.NormaliseAndMag();
        if (m >= crapRouteHalfMag)
        {
            v1 = cp.GetPosition();
            v1 -= vec * crapRouteHalfMag;
            m_pCrapRoute->Add(v1);
            m_bCrapRouteComplete = true;
        }
    }
}

CTask *CTaskComplexWalkRoundBuildingAttempt::ControlSubTask(CPed *pPed)
{
    if (m_bGivingUp)
        return m_pSubTask;

    if (m_bTrackingEntity)
    {
        if (!m_TargetEntity)
        {
            m_bGivingUp = true;
            return CreateSubTask(CTaskTypes::TASK_SIMPLE_STAND_STILL, pPed);
        }
        else
        {
            CVector newtarget;
            newtarget.FromMultiply(m_TargetEntity->GetMatrix(), m_OffsetVector);
            const CVector diff = newtarget - m_vTarget;
            const float d2 = diff.MagnitudeSqr();
            if (d2 > ms_LargeMovedEpsSqr)
            {
                m_bGivingUp = true;
                return CreateSubTask(CTaskTypes::TASK_SIMPLE_STAND_STILL, pPed);
            }
        }
    }

    if (!m_bRouteComplete)
    {
        ComputeRoute(*pPed);
    }
    else if (!m_bRouteTaskHasBeenSet)
    {
        if (m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
        {
            m_bRouteTaskHasBeenSet = true;
            if (m_pRoute->GetSize())
            {
                return CreateSubTask(CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE, pPed);
            }
            else
            {
                m_bGivingUp = true;
                return CreateSubTask(CTaskTypes::TASK_SIMPLE_HIT_WALL, pPed);
            }
        }
    }

    CTask *pReturnTask = m_pSubTask;
    if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE)
    {
        if (pPed->GetPedIntelligence()->GetStaticCounter() > CPedIntelligence::ms_iStaticCounterStuckCount)
        {
            if (m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
            {
                m_bGivingUp = true;
                pReturnTask = CreateSubTask(CTaskTypes::TASK_SIMPLE_HIT_WALL, pPed);
            }
        }
    }
    return pReturnTask;
}

CTask *CTaskComplexWalkRoundBuildingAttempt::CreateSubTask(const int iSubTaskType, CPed *pPed) const
{
    CTask *pSubTask = NULL;
    switch (iSubTaskType)
    {
    case CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE:
        pSubTask =
            new CTaskComplexFollowPointRoute(m_iMoveState, *m_pRoute, 0, CTaskComplexFollowPointRoute::ms_fTargetRadius,
                                             CTaskComplexFollowPointRoute::ms_fTargetRadius, false, false, true);
        break;
    case CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD:
        pSubTask = new CTaskSimpleScratchHead();
        break;
    case CTaskTypes::TASK_SIMPLE_HIT_WALL:
        pSubTask = new CTaskSimpleHitWall();
        break;
    case CTaskTypes::TASK_SIMPLE_GO_TO_POINT:
        pSubTask = new CTaskSimpleGoToPoint(m_iMoveState, m_vTarget, CTaskSimpleGoTo::ms_fTargetRadius, false, false);
        break;
    case CTaskTypes::TASK_SIMPLE_LOOK_ABOUT:
        pSubTask = new CTaskSimpleLookAbout(1000);
        break;
    case CTaskTypes::TASK_SIMPLE_ACHIEVE_HEADING:
    {
        CVector vDir;
        vDir.FromSubtract(m_pRoute->Get(0), pPed->GetPosition());
        vDir.Normalise();
        float fDesiredHeading = CGeneral::GetRadianAngleBetweenPoints(vDir.x, vDir.y, 0.0f, 0.0f);
        fDesiredHeading = CGeneral::LimitRadianAngle(fDesiredHeading);
        pSubTask = new CTaskSimpleAchieveHeading(fDesiredHeading, 1.0f, 0.1f);
        break;
    }
    case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        pSubTask = new CTaskSimpleStandStill(1000, false, false, 8.0f);
        break;
    }
    return pSubTask;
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
            return CreateSubTask(CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE, pPed);
        CVector vClosestPoint;
        CPedGeometryAnalyser::ComputeClosestSurfacePoint(*pPed, *m_pObject, vClosestPoint);
        if (CPedGeometryAnalyser::ComputeEntityHitSide(vClosestPoint, *m_pObject) ==
            CPedGeometryAnalyser::ComputeEntityHitSide(m_vTargetPos, *m_pObject))
        {
            m_pPointRoute->Add(vClosestPoint);
            CPedGeometryAnalyser::ComputeClosestSurfacePoint(m_vTargetPos, *m_pObject, vClosestPoint);
            m_pPointRoute->Add(vClosestPoint);
            return CreateSubTask(CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE, pPed);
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
    CTaskTypes::eTaskType newTaskType = CTaskTypes::TASK_NONE;

    if (m_pObject == NULL)
        newTaskType = CTaskTypes::TASK_SIMPLE_STAND_STILL;
    else if (m_pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FOLLOW_POINT_ROUTE && m_timer.IsOutOfTime())
        newTaskType = CTaskTypes::TASK_SIMPLE_STAND_STILL;
    else if (pPed->GetPedIntelligence()->GetStaticCounter() > CPedIntelligence::ms_iStaticCounterStuckCount)
        newTaskType = CTaskTypes::TASK_SIMPLE_STAND_STILL;
    else if (m_pSubTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_STAND_STILL)
    {
        CMatrix &mat = m_pObject->GetMatrix();
        CVector diff = m_ObjectPos - m_pObject->GetPosition();
        if (diff.MagnitudeSqr() > ms_fObjectPosChangedThresholdSq ||
            DotProduct(m_ObjectForwardsVec, mat.GetForward()) < ms_fObjectDotAngleChangedThreshold ||
            DotProduct(m_ObjectRightVec, mat.GetRight()) < ms_fObjectDotAngleChangedThreshold)
            newTaskType = CTaskTypes::TASK_SIMPLE_STAND_STILL;
    }

    if (newTaskType != CTaskTypes::TASK_NONE && m_pSubTask->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL) == true)
        return CreateSubTask(newTaskType, pPed);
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
        const int iEntitySide = CPedGeometryAnalyser::ComputeEntityHitSide(*pPed, *pPed->m_pAttachToEntity);
        CVector dirs[4];
        CPedGeometryAnalyser::ComputeEntityDirs(*pPed->m_pAttachToEntity, dirs);
        m_vDiveDir = dirs[iEntitySide];
        if (pPed->m_pAttachToEntity->GetType() == ENTITY_TYPE_VEHICLE && (iEntitySide == 0 || iEntitySide == 2))
        {
            CVehicle *pVehicle = (CVehicle *)pPed->m_pAttachToEntity;
            if (DotProduct(pVehicle->m_vecMoveSpeed, m_vDiveDir) > 0.0f)
            {
                CVector normals[4];
                float ds[4];
                CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(pPed->GetPosition().z, *pVehicle, normals, ds);
                const float fDistLeft = ABS(DotProduct(normals[1], pPed->GetPosition()) + ds[1]);
                const float fDistRight = ABS(DotProduct(normals[3], pPed->GetPosition()) + ds[3]);
                if (fDistLeft < fDistRight)
                    m_vDiveDir = dirs[1];
                else
                    m_vDiveDir = dirs[3];
            }
        }
    }
    else
        m_vDiveDir = pPed->GetMatrix().GetForward();
    if (pPed->m_pAttachToEntity)
        pPed->m_fAttachHeadingLimit = TWOPI;
    return CTaskComplexEvasiveDiveAndGetUp::CreateFirstSubTask(pPed);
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
