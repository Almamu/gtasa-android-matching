// Draft of Code/Peds/Ped.cpp (chunk #154). Not drafted yet: the constructor (its flag bits are set one by one), the
// static initializer (aTempPedColPts, vecTestTemp, aStdBonePosisions), PositionPedOutOfCollision,
// PositionAnyPedOutOfCollision, SetMoveAnim, CalculateNewVelocity, UpdatePosition, ProcessBuoyancy, ProcessControl,
// ProcessEntityCollision, the static particleProduceFootSplash/particleProduceFootDust, DoFootLanded, PlayFootSteps,
// ShoulderBoneRotation, PreRenderAfterTest, Render, SetPedPositionInCar and PositionAttachedPed.
// Drafted but not matching: SetMoveAnimSpeed (the original folds a clamp of the slope into per-case constants; the
// clamp's form isn't found), SetModelIndex (literal pool one entry longer), SetCharCreatedBy (the inlined
// SetPedDefaultDecisionMaker's select comes out with the other polarity), GiveWeapon (register allocation),
// OurPedCanSeeThisEntity, SetCurrentWeapon(int), PutOnGoggles/TakeOffGoggles, AddWeaponModel, GiveDelayedWeapon,
// GetBikeRidingSkill, RemoveWeaponWhenEnteringVehicle (both bike drive-by slots load slot 2, as the original does),
// ReplaceWeaponWhenExitingVehicle, WorkOutHeadingForMovingFirstPerson, Teleport, GetHeadAndFootPositions,
// SpecialEntityPreCollisionStuff, SpecialEntityCalcCollisionSteps. Several others (ClearWeapons, PreRender, ClearLook,
// SetCurrentWeapon(eWeaponType), ...) only differ in branches to functions of this unit, which line up once the whole
// unit is laid out as the original.
#include "Ped.h"
#include "PedGroup.h"
#include "PedIntelligence.h"
#include "PlayerPed.h"
#include "PedType.h"
#include "PopCycle.h"
#include "copped.h"
#include "population.h"
#include "../Animation/AnimManager.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendClumpData.h"
#include "../Animation/RpAnimBlend.h"
#include "../Collision/ColPoint.h"
#include "../Control/cheat.h"
#include "../Control/conversations.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/Fire.h"
#include "../Core/General.h"
#include "../Effects/fxManager.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/player.h"
#include "../Core/World.h"
#include "../FrontEnd/Radar.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/Object.h"
#include "../Objects/ObjectData.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/Streaming.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../RwStuff/handy.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskCarUtils.h"
#include "../Task/cover.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/WeaponInfo.h"

// unconfirmed: none of these names is in the DWARF; the values are the ones the original uses (as in PedIK.cpp)
enum
{
    BONE_R_HAND = 24,
};

int32 CPed::nCloseBlockedLosWaitTime = 1500;
int32 CPed::nFarBlockedLosWaitTime = 3000;
uint16 CPed::m_sGunFlashBlendStart = 10000;
uint16 CPed::m_sGunFlashBlendOutRate = 10;

static CVector vecVehicleSeatPosOffset;
static CColPoint aTempPedColPts[32];

CVector vecTestTemp;

float fTempBikeY = 0.7f;
float fTempBikeZ = 0.65f;

CVector aStdBonePosisions[303];

CPed::~CPed()
{
    if (m_nPedFlags.bWaitingForScriptBrainToLoad)
    {
        CStreaming::SetMissionDoesntRequireScript(
            CTheScripts::ScriptsForBrains.ScriptBrainArray[StreamedScriptBrainToLoad].StreamedScriptIndex);
        m_nPedFlags.bWaitingForScriptBrainToLoad = false;
        CTheScripts::RemoveFromWaitingForScriptBrainArray(this, StreamedScriptBrainToLoad);
        StreamedScriptBrainToLoad = -1;
    }

    CWorld::Remove(this);

    CRadar::ClearBlipForEntity(BLIPTYPE_CHAR, CPools::GetPedPool().GetIndex(this));

    CConversations::RemoveConversationForPed(this);

    if (m_pMyVehicle)
        m_pMyVehicle->CleanUpOldReference((CEntity **)&m_pMyVehicle);
    m_pMyVehicle = NULL;

    if (m_pFire)
        m_pFire->Extinguish();

    ReleaseCoverPoint();

    ClearWeapons();

    if (m_nPedFlags.bMiamiViceCop)
        CPopulation::NumMiamiViceCops--;

    CPopulation::UpdatePedCount(this, true);

    m_PedSpeechAudioEntity.Terminate();
    m_PedWeaponAudioEntity.Terminate();
    m_PedAudioEntity.Terminate();

    if (m_pPedIntelligence)
        delete m_pPedIntelligence;

    if (m_pEntLookEntity)
        m_pEntLookEntity->CleanUpOldReference(&m_pEntLookEntity);
}

void *CPed::operator new(size_t nSize)
{
    return CPools::GetPedPool().New();
}

void *CPed::operator new(size_t nSize, int32 index)
{
    return CPools::GetPedPool().New(index);
}

void CPed::operator delete(void *pVoid)
{
    CPools::GetPedPool().Delete((CPed *)pVoid);
}

void CPed::operator delete(void *pVoid, int32 index)
{
    CPools::GetPedPool().Delete((CPed *)pVoid);
}

void CPed::Initialise()
{
    CPedType::Initialise();
    CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle();
}

void CPed::SetCharCreatedBy(const UInt8 a)
{
    CharCreatedBy = a;
    SetPedDefaultDecisionMaker();
    if (CharCreatedBy == MISSION_CHAR)
    {
        GetPedIntelligence()->SetSeeingRange(CPedIntelligence::ms_fSenseRangeOfMissionPeds);
        GetPedIntelligence()->SetHearingRange(CPedIntelligence::ms_fSenseRangeOfMissionPeds);
        if (!IsPlayer())
            GetPedIntelligence()->SetInformRespectedFriends(0.0f, 0);
    }
}

void CPed::SetModelIndex(uint32 index)
{
    m_nFlags.bIsVisible = true;

    CEntity::SetModelIndex(index);

    RpAnimBlendClumpInit((RpClump *)m_pRwObject);

    RpAnimBlendClumpFillFrameArray((RpClump *)m_pRwObject, m_aPedFrames);

    CPedModelInfo *pModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(m_nModelIndex);
    SetPedStats(pModelInfo->GetDefaultPedStats());
    m_fHeadingChangeRate = m_pPedStats->m_fMaxHeadingChange;

    SetPedDefaultDecisionMaker();

    if (CPopCycle::IsPedInGroup(GetModelIndex(), 1) || CPopCycle::IsPedInGroup(GetModelIndex(), 6))
        m_MoneyCarried = CGeneral::GetRandomNumber() % 50 + 20;
    else
        m_MoneyCarried = CGeneral::GetRandomNumber() % 25;

    if (CGeneral::GetRandomNumberInRange(0, 100) < 3)
        m_MoneyCarried = 400;

    m_motionAnimGroup = pModelInfo->GetMotionAnimGroup();
    CAnimManager::AddAnimation((RpClump *)m_pRwObject, m_motionAnimGroup, ANIM_STD_IDLE);

    if (CanUseTorsoWhenLooking())
        m_ik.SetFlag(2);

    (*RPANIMBLENDCLUMPDATA(m_pRwObject))->SetVelocityPtr(&m_extractedVelocity.x);

    if (pModelInfo->GetHitColModel() == NULL)
        pModelInfo->CreateHitColModelSkinned((RpClump *)m_pRwObject);

    UpdateRpHAnim();
}

void CPed::SetPedStats(ePedStats nIndex)
{
    m_pPedStats = CPedStats::GetPedStatInfo(nIndex);
}

void CPed::SetPedDefaultDecisionMaker()
{
    if (IsPlayer())
        GetPedIntelligence()->SetPedDecisionMakerType(-2);
    else if (CharCreatedBy == MISSION_CHAR)
        GetPedIntelligence()->SetPedDecisionMakerType(-1);
    else
        GetPedIntelligence()->SetPedDecisionMakerType(m_pPedStats->m_iDefaultDecisionMaker);
}

void CPed::Update()
{
}

void CPed::DeleteRwObject()
{
    CEntity::DeleteRwObject();
}

bool CPed::CanSeeEntity(CEntity *pEntity, float viewAngle)
{
    float fViewAngle, fHeadingAngle, AngleDiff;

    fViewAngle = CGeneral::GetAngleBetweenPoints(pEntity->GetPosition().x, pEntity->GetPosition().y, GetPosition().x,
                                                 GetPosition().y) *
                 PI / 180.0f;
    if (fViewAngle > TWOPI)
    {
        fViewAngle -= TWOPI;
    }
    else if (fViewAngle < 0.0f)
    {
        fViewAngle += TWOPI;
    }

    fHeadingAngle = m_fCurrentHeading;
    if (fHeadingAngle > TWOPI)
    {
        fHeadingAngle -= TWOPI;
    }
    else if (fHeadingAngle < 0.0f)
    {
        fHeadingAngle += TWOPI;
    }

    AngleDiff = fabsf(fViewAngle - fHeadingAngle);

    return AngleDiff < viewAngle || AngleDiff > TWOPI - viewAngle;
}

bool CPed::OurPedCanSeeThisEntity(CEntity *pEntity, bool bForTargetingPurposes)
{
    float fDotProduct;
    CVector2D vec2DTargetEntity;
    CVector vecMyPos, vecTargetPos;

    vec2DTargetEntity.x = pEntity->GetPosition().x - GetPosition().x;
    vec2DTargetEntity.y = pEntity->GetPosition().y - GetPosition().y;

    fDotProduct = vec2DTargetEntity.x * m_pMat->GetForward().x + vec2DTargetEntity.y * m_pMat->GetForward().y;

    if (!bForTargetingPurposes && (fDotProduct < 0.0f || vec2DTargetEntity.Magnitude() >= 40.0f))
        return false;

    {
        CColPoint colPoint;
        CEntity *pHitEntity;

        vecMyPos = GetPosition();
        vecMyPos.z += 1.0f;

        vecTargetPos = pEntity->GetPosition();
        if (pEntity->GetType() == ENTITY_TYPE_PED)
        {
            vecTargetPos.z += 1.0f;
        }

        if (bForTargetingPurposes == true)
        {
            if (CWorld::ProcessLineOfSight(vecMyPos, vecTargetPos, colPoint, pHitEntity, true, false, false, true,
                                           false, false, false, true))
            {
                return false;
            }
        }
        else
        {
            if (CWorld::ProcessLineOfSight(vecMyPos, vecTargetPos, colPoint, pHitEntity, true, false, false, false,
                                           false, false, false, false))
            {
                return false;
            }
        }
    }

    return true;
}

void CPed::SortPeds(CPed **apPeds, int32 nStartIndex, int32 nEndIndex)
{
    if (nStartIndex < nEndIndex)
    {
        int32 i = nStartIndex;
        int32 j = nEndIndex;

        float fDistance = (GetPosition() - apPeds[(nStartIndex + nEndIndex) / 2]->GetPosition()).Magnitude();

        do
        {
            while ((GetPosition() - apPeds[i]->GetPosition()).Magnitude() < fDistance)
                i++;

            while (fDistance < (GetPosition() - apPeds[j]->GetPosition()).Magnitude())
                j--;

            if (i <= j)
            {
                CPed *pTempPed = apPeds[i];
                apPeds[i] = apPeds[j];
                apPeds[j] = pTempPed;
                i++;
                j--;
            }
        } while (i <= j);

        SortPeds(apPeds, nStartIndex, j);
        SortPeds(apPeds, i, nEndIndex);
    }
}

void CPed::SetMoveState(eMoveState MoveState)
{
    m_eMoveState = MoveState;
}

void CPed::SetMoveAnimSpeed(CAnimBlendAssociation *pAnim)
{
    float fSlope = m_ik.GetSlopeAngle();
    if (fSlope > 0.3f)
        fSlope = 0.3f;
    else if (fSlope < -0.3f)
        fSlope = -0.3f;

    if (CharCreatedBy == MISSION_CHAR)
    {
        pAnim->SetSpeed(1.0f + fSlope);
    }
    else
    {
        pAnim->SetSpeed(1.2f + fSlope - 0.4f * RandomSeed / 65535.0f);
    }
}

void CPed::StopNonPartialAnims()
{
    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)m_pRwObject);
    while (pAnim)
    {
        if (!pAnim->IsFlagSet(0x10))
            pAnim->ClearFlag(1);
        pAnim = RpAnimBlendGetNextAssociation(pAnim);
    }
}

void CPed::RestartNonPartialAnims()
{
    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)m_pRwObject);
    while (pAnim)
    {
        if (!pAnim->IsFlagSet(0x10))
            pAnim->SetFlag(1);
        pAnim = RpAnimBlendGetNextAssociation(pAnim);
    }
}

bool CPed::CanUseTorsoWhenLooking()
{
    if (m_nPedState == PED_DRIVING || m_nPedState == PED_DRAGGED_FROM_CAR || m_nPedFlags.bIsDucking)
        return false;
    return true;
}

void CPed::SetLookFlag(float fLookHeading, bool isPersistant, bool bOverride)
{
    if (m_nLookTimer < CTimer::GetTimeInMilliseconds() || bOverride == true)
    {
        m_nPedFlags.bIsLooking = true;
        m_nPedFlags.bIsRestoringLook = false;
        m_fLookHeading = fLookHeading;
        if (m_pEntLookEntity)
            m_pEntLookEntity->CleanUpOldReference(&m_pEntLookEntity);
        m_pEntLookEntity = NULL;
        m_nLookTimer = 0;

        if (CanUseTorsoWhenLooking())
            m_ik.ClearFlag(2);
    }
}

void CPed::SetLookFlag(CEntity *pLookEntity, bool bIsPersistant, bool bOverride)
{
    if (m_nLookTimer < CTimer::GetTimeInMilliseconds() || bOverride == true)
    {
        m_nPedFlags.bIsLooking = true;
        m_nPedFlags.bIsRestoringLook = false;
        if (m_pEntLookEntity)
            m_pEntLookEntity->CleanUpOldReference(&m_pEntLookEntity);
        m_pEntLookEntity = pLookEntity;
        m_pEntLookEntity->RegisterReference(&m_pEntLookEntity);
        m_fLookHeading = 999999.0f;
        m_nLookTimer = 0;

        if (CanUseTorsoWhenLooking())
            m_ik.ClearFlag(2);
    }
}

void CPed::ClearLookFlag()
{
    if (m_nPedFlags.bIsLooking)
    {
        m_nPedFlags.bIsLooking = false;
        m_nPedFlags.bIsRestoringLook = true;
        m_nPedFlags.bShakeFist = false;

        if (CanUseTorsoWhenLooking())
            m_ik.ClearFlag(2);

        if (IsPlayer())
            m_nLookTimer = CTimer::GetTimeInMilliseconds() + 2000;
        else
            m_nLookTimer = CTimer::GetTimeInMilliseconds() + 4000;

        if (m_nPedState == PED_LOOK_ENTITY || m_nPedState == PED_LOOK_HEADING)
            ClearLook();
    }
}

void CPed::SetAimFlag(float fLookHeading)
{
    m_nPedFlags.bIsAimingGun = true;
    m_nPedFlags.bIsRestoringGun = false;
    m_fLookHeading = fLookHeading;
    m_nLookTimer = 0;
    if (m_pEntLookEntity)
        m_pEntLookEntity->CleanUpOldReference(&m_pEntLookEntity);
    m_pEntLookEntity = NULL;

    if (m_nPedFlags.bIsDucking)
        m_ik.ClearFlag(4);

    if (CWeaponInfo::GetWeaponInfo(GetWeapon()->GetWeaponType(), GetWeaponSkill())
            ->IsWeaponFlagSet(WEAPONINFO_AIMWITHARM))
        m_ik.SetFlag(4);
    else
        m_ik.ClearFlag(4);
}

void CPed::SetAimFlag(CEntity *pLookEntity)
{
    m_nPedFlags.bIsAimingGun = true;
    m_nPedFlags.bIsRestoringGun = false;
    if (m_pEntLookEntity)
        m_pEntLookEntity->CleanUpOldReference(&m_pEntLookEntity);
    m_pEntLookEntity = pLookEntity;
    m_pEntLookEntity->RegisterReference(&m_pEntLookEntity);
    m_nLookTimer = 0;
}

void CPed::ClearAimFlag()
{
    if (m_nPedFlags.bIsAimingGun)
    {
        m_nPedFlags.bIsAimingGun = false;
        m_nPedFlags.bIsRestoringGun = true;
        m_ik.ClearFlag(4);
        m_nLookTimer = 0;
    }

    if (GetPlayerData())
        GetPlayerData()->m_fLookPitch = 0.0f;
}

bool CPed::CanWeRunAndFireWithWeapon()
{
    if (CWeaponInfo::GetWeaponInfo(GetWeapon()->GetWeaponType(), GetWeaponSkill())
            ->IsWeaponFlagSet(WEAPONINFO_AIMWITHARM))
        return true;

    return false;
}

float CPed::WorkOutHeadingForMovingFirstPerson(float CurrentHeading)
{
    bool WalkingForwards;
    bool WalkingBackWards;

    if (IsPlayer() && GetPlayerData())
    {
        CPlayerPed *pPlayerPed = (CPlayerPed *)this;

        float fStickX, fStickY;
        fStickX = CPad::GetPad(0)->GetPedWalkLeftRight();
        fStickY = CPad::GetPad(0)->GetPedWalkUpDown();

        if (fStickY != 0.0f)
        {
            GetPlayerData()->m_fFPSMoveHeading = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -fStickX, fStickY);
        }
        else if (fStickX > 0.0f)
        {
            GetPlayerData()->m_fFPSMoveHeading = -HALFPI;
        }
        else if (fStickX < 0.0f)
        {
            GetPlayerData()->m_fFPSMoveHeading = HALFPI;
        }

        return CGeneral::LimitRadianAngle(GetPlayerData()->m_fFPSMoveHeading + CurrentHeading);
    }

    return 0.0f;
}

void CPed::CalculateNewOrientation()
{
    if (!IsPedInControl())
        return;

    SetOrientation(0.0f, 0.0f, m_fCurrentHeading);
}

void CPed::ClearAll()
{
    if (!IsPedInControl() && m_nPedState != PED_DEAD)
        return;

    SetPedState(PED_NONE);
    m_eMoveState = PEDMOVE_NONE;
    m_nPedFlags.bKnockedUpIntoAir = false;
    m_nPedFlags.bKnockedOffBike = false;
    m_nPedFlags.bRenderPedInCar = true;
    m_pNOCollisionVehicle = NULL;
}

int32 CPed::GetLocalDirection(const CVector2D &dir)
{
    float theta, angle;
    int32 quadrant;

    theta = CMaths::ATan2(-dir.x, dir.y);

    angle = theta - m_fCurrentHeading;

    angle += PI / 4.0f;

    while (angle < 0.0f)
        angle += TWOPI;

    quadrant = angle / HALFPI;

    while (quadrant > 3)
        quadrant -= 4;

    return quadrant;
}

bool CPed::IsPedInControl()
{
    if (m_nPedFlags.bIsInTheAir || m_nPedFlags.bIsLanding)
        return false;

    if (!IsAlive() || m_nPedState == PED_ARRESTED)
        return false;

    return true;
}

bool CPed::IsPedShootable()
{
    return m_nPedState <= PED_STATES_CAN_SHOOT;
}

bool CPed::UseGroundColModel()
{
    return m_nPedState == PED_FALL || m_nPedState == PED_EVADE_DIVE || m_nPedState == PED_DIE ||
           m_nPedState == PED_DEAD;
}

bool CPed::CanSetPedState()
{
    return m_nPedState != PED_DIE && m_nPedState != PED_DEAD && m_nPedState != PED_ARRESTED &&
           m_nPedState != PED_ENTER_CAR && m_nPedState != PED_CARJACK && m_nPedState != PED_STEAL_CAR;
}

bool CPed::CanBeArrested()
{
    return m_nPedState != PED_DIE && m_nPedState != PED_DEAD && m_nPedState != PED_ARRESTED &&
           m_nPedState != PED_ENTER_CAR && m_nPedState != PED_EXIT_CAR;
}

bool CPed::CanStrafeOrMouseControl()
{
    return m_nPedState == PED_NONE || m_nPedState == PED_IDLE || m_nPedState == PED_FLEE_POSITION ||
           m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_ATTACK || m_nPedState == PED_FIGHT ||
           m_nPedState == PED_AIMGUN || m_nPedState == PED_ANSWER_MOBILE || m_nPedState == PED_JUMP;
}

RwObject *SetAtomicVisibilityCB(RwObject *pObject, void *data)
{
    if (CVisibilityPlugins::GetAtomicId((RpAtomic *)pObject) == (int32)data)
        RpAtomicSetFlags((RpAtomic *)pObject, rpATOMICRENDER);
    else
        RpAtomicSetFlags((RpAtomic *)pObject, 0);

    return pObject;
}

Bool8 CPed::CanBeDeleted()
{
    if (m_nPedFlags.bInVehicle)
        return false;

    if (CPedGroups::ms_groups[FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup].GetGroupMembership()->IsFollower(this))
        return false;

    switch (CharCreatedBy)
    {
    case RANDOM_CHAR:
        return true;
    case MISSION_CHAR:
        return false;
    case UNKNOWN_CHAR:
        return false;
    default:
        return true;
    }
}

Bool8 CPed::CanBeDeletedEvenInVehicle()
{
    switch (CharCreatedBy)
    {
    case RANDOM_CHAR:
        return true;
    case MISSION_CHAR:
        return false;
    case UNKNOWN_CHAR:
        return false;
    default:
        return true;
    }
}

void CPed::AddWeaponModel(int32 weaponId)
{
    if (weaponId == -1)
        return;

    if (GetWeapon()->m_bDontPlaceInHand)
        return;

    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(weaponId);

    if (m_pWeaponClump)
        RemoveWeaponModel(-1);

    m_pWeaponClump = (RpClump *)pModelInfo->CreateInstance();

    if (m_pWeaponClump)
        m_pWeaponFlashFrame = CClumpModelInfo::GetFrameFromName(m_pWeaponClump, "gunflash");
    else
        m_pWeaponFlashFrame = NULL;

    pModelInfo->AddRef();

    WeaponModelInHand = weaponId;

    if (IsPlayer())
    {
        CWeapon *pWeapon = GetWeapon();
        // 344: the molotov's model (no model ids in the DWARF)
        if (weaponId == 344 && pWeapon->GetWeaponType() == WEAPONTYPE_MOLOTOV && pWeapon->m_pWeaponFxSys == NULL)
        {
            RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)GetRwObject());
            int32 boneId = RpHAnimIDGetIndex(pHierarchy, BONE_R_HAND);
            RwMatrix *pPedHandMat = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[boneId];

            CVector offsetPos(0.0f, 0.0f, 0.0f);

            pWeapon->m_pWeaponFxSys = g_fxMan.CreateFxSystem("molotov_flame", &offsetPos, pPedHandMat, false);

            if (pWeapon->m_pWeaponFxSys)
            {
                pWeapon->m_pWeaponFxSys->SetLocalParticles(true);
                pWeapon->m_pWeaponFxSys->CopyParentMatrix();
                pWeapon->m_pWeaponFxSys->Play();
            }
        }
    }
}

void CPed::RemoveWeaponModel(int32 weaponId)
{
    if (IsPlayer())
    {
        CWeapon *pWeapon = GetWeapon();
        if (pWeapon->m_pWeaponFxSys)
        {
            g_fxMan.DestroyFxSystem(pWeapon->m_pWeaponFxSys);
            pWeapon->m_pWeaponFxSys = NULL;
        }
    }

    if (m_pWeaponClump)
    {
        if (weaponId == -1 ||
            CVisibilityPlugins::GetClumpModelInfo(m_pWeaponClump) == CModelInfo::GetModelInfo(weaponId))
        {
            CClumpModelInfo *pModelInfo = CVisibilityPlugins::GetClumpModelInfo(m_pWeaponClump);
            pModelInfo->RemoveRef();

            if (IsClumpSkinned(m_pWeaponClump))
                RpClumpForAllAtomics(m_pWeaponClump, AtomicRemoveAnimFromSkinCB, NULL);

            RpClumpDestroy(m_pWeaponClump);
            m_pWeaponClump = NULL;
            m_pWeaponFlashFrame = NULL;
        }
    }

    WeaponModelInHand = -1;
    m_nGunFlashBlendAmount = 0;
    m_nGunFlashBlendAmount2 = 0;
}

void CPed::AddGogglesModel(int32 weaponId, bool *pbEffectFlag)
{
    if (weaponId != -1)
    {
        CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(weaponId);

        if (m_pGogglesClump)
            RemoveGogglesModel();

        m_pGogglesClump = (RpClump *)pModelInfo->CreateInstance();
        pModelInfo->AddRef();

        m_pbGogglesEffect = pbEffectFlag;
        *pbEffectFlag = true;
    }
}

void CPed::RemoveGogglesModel()
{
    if (m_pGogglesClump)
    {
        CClumpModelInfo *pModelInfo = CVisibilityPlugins::GetClumpModelInfo(m_pGogglesClump);
        pModelInfo->RemoveRef();

        if (IsClumpSkinned(m_pGogglesClump))
            RpClumpForAllAtomics(m_pGogglesClump, AtomicRemoveAnimFromSkinCB, NULL);

        RpClumpDestroy(m_pGogglesClump);
        m_pGogglesClump = NULL;

        if (m_pbGogglesEffect)
        {
            *m_pbGogglesEffect = false;
            m_pbGogglesEffect = NULL;
        }
    }
}

void CPed::PutOnGoggles()
{
    CWeapon *pWeapon;
    CWeaponInfo *pWepInfo = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_INFRARED, 1);
    int32 modelId;

    pWeapon = &m_WeaponSlots[pWepInfo->m_nWeaponSlot];

    if (pWeapon->GetWeaponType() == WEAPONTYPE_NIGHTVISION || pWeapon->GetWeaponType() == WEAPONTYPE_INFRARED)
    {
        modelId = CWeaponInfo::GetWeaponInfo(pWeapon->GetWeaponType(), 1)->GetModelId();

        if (pWeapon->GetWeaponType() == WEAPONTYPE_INFRARED)
            AddGogglesModel(modelId, &CPostEffects::m_bInfraredVision);
        else
            AddGogglesModel(modelId, &CPostEffects::m_bNightVision);

        pWeapon->m_bDontPlaceInHand = true;

        if (pWepInfo->m_nWeaponSlot == m_nCurrentWeapon)
            RemoveWeaponModel(modelId);
    }
}

void CPed::TakeOffGoggles()
{
    CWeapon *pWeapon;
    CWeaponInfo *pWepInfo = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_INFRARED, 1);
    int32 modelId;

    pWeapon = &m_WeaponSlots[pWepInfo->m_nWeaponSlot];

    if (pWeapon->GetWeaponType() == WEAPONTYPE_NIGHTVISION || pWeapon->GetWeaponType() == WEAPONTYPE_INFRARED)
    {
        modelId = CWeaponInfo::GetWeaponInfo(pWeapon->GetWeaponType(), 1)->GetModelId();

        RemoveGogglesModel();

        pWeapon->m_bDontPlaceInHand = false;

        if (pWepInfo->m_nWeaponSlot == m_nCurrentWeapon)
            AddWeaponModel(modelId);
    }
}

void CPed::RequestDelayedWeapon()
{
    if (m_eDelayedWeapon != WEAPONTYPE_UNIDENTIFIED)
    {
        int32 id = CWeaponInfo::GetWeaponInfo(m_eDelayedWeapon, 1)->GetModelId();
        int32 id2 = CWeaponInfo::GetWeaponInfo(m_eDelayedWeapon, 1)->GetModelId2();

        if (id != -1)
            CStreaming::RequestModel(id, STREAMING_KEEP_IN_MEMORY);
        if (id2 != -1)
            CStreaming::RequestModel(id2, STREAMING_KEEP_IN_MEMORY);

        if ((id == -1 || CStreaming::HasModelLoaded(id)) && (id2 == -1 || CStreaming::HasModelLoaded(id2)))
        {
            GiveWeapon(m_eDelayedWeapon, m_delayedAmmo, false);
            m_eDelayedWeapon = WEAPONTYPE_UNIDENTIFIED;
        }
    }
}

void CPed::GiveDelayedWeapon(eWeaponType weaponType, UInt32 ammo)
{
    if (!IsPlayer())
    {
        CTaskSimpleHoldEntity *pTask = GetPedIntelligence()->GetTaskHold(false);

        if (pTask && pTask->GetEntityBeingHeld() && pTask->GetBoneId() == 6)
        {
            DropEntityThatThisPedIsHolding(true);
        }
    }

    if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED)
    {
        m_eDelayedWeapon = weaponType;
        m_delayedAmmo = ammo;
        RequestDelayedWeapon();
    }
}

int32 CPed::GiveWeapon(eWeaponType weaponType, UInt32 ammoQuantity, bool GenerateOldWeaponPickup)
{
    int32 nSlot = GetWeaponSlot(weaponType);

    if (nSlot == -1)
        return 0;

    if (m_WeaponSlots[nSlot].m_eWeaponType == weaponType)
    {
        if (nSlot == 10)
            return 10;

        m_WeaponSlots[nSlot].m_nAmmoTotal += ammoQuantity;
        if (m_WeaponSlots[nSlot].m_nAmmoTotal > 99999)
            m_WeaponSlots[nSlot].m_nAmmoTotal = 99999;
        m_WeaponSlots[nSlot].Reload(this);

        if (m_WeaponSlots[nSlot].m_eState == WEAPONSTATE_OUT_OF_AMMO && m_WeaponSlots[nSlot].m_nAmmoTotal > 0)
            m_WeaponSlots[nSlot].m_eState = WEAPONSTATE_READY;
    }
    else
    {
        if (m_WeaponSlots[nSlot].m_eWeaponType != WEAPONTYPE_UNARMED)
        {
            if (CWeapon::WeaponGroupSharesAmmo(nSlot))
                ammoQuantity += m_WeaponSlots[nSlot].m_nAmmoTotal;

            RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(m_WeaponSlots[nSlot].m_eWeaponType, 1)->GetModelId());

            if (GetWeaponSlot(weaponType) == GetWeaponSlot(WEAPONTYPE_INFRARED))
                RemoveGogglesModel();

            m_WeaponSlots[nSlot].Shutdown();
        }

        m_WeaponSlots[nSlot].Initialise(weaponType, ammoQuantity, this);

        if (nSlot == m_nCurrentWeapon && !m_nPedFlags.bInVehicle)
            AddWeaponModel(CWeaponInfo::GetWeaponInfo(m_WeaponSlots[nSlot].GetWeaponType(), 1)->GetModelId());
    }

    if (m_WeaponSlots[nSlot].m_eState != WEAPONSTATE_OUT_OF_AMMO)
        m_WeaponSlots[nSlot].m_eState = WEAPONSTATE_READY;

    return nSlot;
}

int32 CPed::GetWeaponSlot(eWeaponType weaponType)
{
    return CWeaponInfo::GetWeaponInfo(weaponType, 1)->m_nWeaponSlot;
}

void CPed::SetCurrentWeapon(int weaponSlot)
{
    if (weaponSlot == -1)
        return;

    if (m_nCurrentWeapon != 0 && GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
        RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UNARMED, 1)->GetModelId());

    if (m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType != WEAPONTYPE_UNARMED)
        RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType, 1)->GetModelId());

    m_nCurrentWeapon = weaponSlot;

    if (GetPlayerData())
        GetPlayerData()->m_nChosenWeapon = weaponSlot;

    if (m_WeaponSlots[weaponSlot].m_eWeaponType != WEAPONTYPE_UNARMED)
        AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->GetWeaponType(), 1)->GetModelId());
}

void CPed::SetCurrentWeapon(eWeaponType weaponType)
{
    int32 weaponSlot = GetWeaponSlot(weaponType);
    SetCurrentWeapon(weaponSlot);
}

void CPed::GrantAmmo(eWeaponType weaponType, UInt32 ammoQuantity)
{
    int32 slot = GetWeaponSlot(weaponType);

    if (slot != -1)
    {
        m_WeaponSlots[slot].m_nAmmoTotal += ammoQuantity;
        if (m_WeaponSlots[slot].m_nAmmoTotal > 99999)
            m_WeaponSlots[slot].m_nAmmoTotal = 99999;

        if (m_WeaponSlots[slot].m_eState == WEAPONSTATE_OUT_OF_AMMO && m_WeaponSlots[slot].m_nAmmoTotal > 0)
            m_WeaponSlots[slot].m_eState = WEAPONSTATE_READY;
    }
}

void CPed::SetAmmo(eWeaponType weaponType, UInt32 ammoQuantity)
{
    int32 slot = GetWeaponSlot(weaponType);

    if (slot != -1)
    {
        m_WeaponSlots[slot].m_nAmmoTotal = ammoQuantity;
        if (m_WeaponSlots[slot].m_nAmmoTotal > 99999)
            m_WeaponSlots[slot].m_nAmmoTotal = 99999;

        if (m_WeaponSlots[slot].m_nAmmoInClip > m_WeaponSlots[slot].m_nAmmoTotal)
            m_WeaponSlots[slot].m_nAmmoInClip = m_WeaponSlots[slot].m_nAmmoTotal;

        if (m_WeaponSlots[slot].m_eState == WEAPONSTATE_OUT_OF_AMMO && m_WeaponSlots[slot].m_nAmmoTotal > 0)
            m_WeaponSlots[slot].m_eState = WEAPONSTATE_READY;
    }
}

void CPed::ClearWeapon(eWeaponType weaponType)
{
    int32 slot = GetWeaponSlot(weaponType);

    if (slot != -1)
    {
        if (m_WeaponSlots[slot].GetWeaponType() == weaponType)
        {
            if (slot == m_nCurrentWeapon)
                SetCurrentWeapon(WEAPONTYPE_UNARMED);

            m_WeaponSlots[slot].Shutdown();

            if (weaponType == WEAPONTYPE_NIGHTVISION || weaponType == WEAPONTYPE_INFRARED)
                RemoveGogglesModel();
        }
    }
}

void CPed::ClearWeapons()
{
    Int16 i;

    RemoveWeaponModel(-1);
    RemoveGogglesModel();

    for (i = 0; i < 13; i++)
        m_WeaponSlots[i].Shutdown();

    SetCurrentWeapon(WEAPONTYPE_UNARMED);
}

bool CPed::DoWeHaveWeaponAvailable(eWeaponType weaponType)
{
    int32 slot = GetWeaponSlot(weaponType);

    if (slot != -1 && m_WeaponSlots[slot].GetWeaponType() == weaponType)
        return true;

    return false;
}

void CPed::RemoveWeaponWhenEnteringVehicle(int32 nVehicleType)
{
    if (GetPlayerData())
        GetPlayerData()->m_bInVehicleDontAllowWeaponChange = true;

    if (m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED)
        return;

    int32 nDoDrivebySlot = -1;

    if (IsPlayer())
    {
        CPlayerInfo *pPlayer = ((CPlayerPed *)this)->GetPlayerInfoForThisPlayerPed();

        if (pPlayer->bCanDoDriveBy)
        {
            if ((m_WeaponSlots[4].m_eWeaponType == WEAPONTYPE_MICRO_UZI ||
                 m_WeaponSlots[4].m_eWeaponType == WEAPONTYPE_TEC9 ||
                 (nVehicleType != 1 && m_WeaponSlots[4].m_eWeaponType == WEAPONTYPE_MP5)) &&
                m_WeaponSlots[4].m_nAmmoTotal > 0)
            {
                nDoDrivebySlot = 4;
            }
            else if (nVehicleType == 1)
            {
                if (m_WeaponSlots[3].m_eWeaponType == WEAPONTYPE_SAWNOFF_SHOTGUN && m_WeaponSlots[3].m_nAmmoTotal > 0)
                    nDoDrivebySlot = 2;
                else if (m_WeaponSlots[2].m_eWeaponType == WEAPONTYPE_PISTOL && m_WeaponSlots[2].m_nAmmoTotal > 0)
                    nDoDrivebySlot = 2;
            }
        }
    }

    if (nDoDrivebySlot != -1)
    {
        if (m_eStoredWeapon == WEAPONTYPE_UNIDENTIFIED)
            m_eStoredWeapon = GetWeapon()->GetWeaponType();

        SetCurrentWeapon(m_WeaponSlots[nDoDrivebySlot].m_eWeaponType);
    }
    else
    {
        RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->GetWeaponType(), 1)->GetModelId());
    }
}

void CPed::ReplaceWeaponWhenExitingVehicle()
{
    if (GetPlayerData())
        GetPlayerData()->m_bInVehicleDontAllowWeaponChange = false;

    if (IsPlayer() && m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED)
    {
        SetCurrentWeapon(m_eStoredWeapon);
        m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
    }
    else
    {
        AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->GetWeaponType(), 1)->GetModelId());
    }
}

void CPed::RemoveWeaponForScriptedCutscene()
{
    m_eStoredWeapon = GetWeapon()->GetWeaponType();
    SetCurrentWeapon(0);
}

void CPed::ReplaceWeaponForScriptedCutscene()
{
    if (m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED)
    {
        SetCurrentWeapon(m_eStoredWeapon);
        m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
    }
}

bool CPed::DoGunFlash(int32 nDuration, bool bLHand)
{
    if (!m_pWeaponClump || !m_pWeaponFlashFrame)
        return false;

    if (bLHand)
    {
        m_nGunFlashBlendAmount2 = m_sGunFlashBlendStart;
        m_nGunFlashBlendOutRate2 = m_sGunFlashBlendStart / nDuration;
    }
    else
    {
        m_nGunFlashBlendAmount = m_sGunFlashBlendStart;
        m_nGunFlashBlendOutRate = m_sGunFlashBlendStart / nDuration;
    }

    {
        float fAngle = CGeneral::GetRandomNumberInRange(-360.0f, 360.0f);
        RwMatrix *pFlashMatrix = RwFrameGetMatrix(m_pWeaponFlashFrame);
        RwV3d vPos;

        RwMatrixRotate(pFlashMatrix, &CPedIK::XaxisIK, fAngle, rwCOMBINEPRECONCAT);
    }

    return true;
}

void CPed::SetGunFlashAlpha(bool bLHand)
{
    int16 nBlend = bLHand ? m_nGunFlashBlendAmount2 : m_nGunFlashBlendAmount;

    if (m_pWeaponFlashFrame && (m_nGunFlashBlendAmount > -1 || m_nGunFlashBlendAmount2 > -1))
    {
        RpAtomic *pFlashAtomic = (RpAtomic *)GetFirstObject(m_pWeaponFlashFrame);
        if (pFlashAtomic)
        {
            const int32 FLASH_BLEND_MULT = 350;
            int32 nAlpha = CMaths::Min(nBlend * FLASH_BLEND_MULT / m_sGunFlashBlendStart, 255.0f);

            if (nBlend < 1)
                nAlpha = 0;

            CVehicle::SetComponentAtomicAlpha(pFlashAtomic, nAlpha);

            RpAtomicSetFlags(pFlashAtomic, rpATOMICRENDER);
        }

        if (!bLHand && m_nGunFlashBlendAmount == 0)
            m_nGunFlashBlendAmount = -1;
        else if (bLHand && m_nGunFlashBlendAmount2 == 0)
            m_nGunFlashBlendAmount2 = -1;
    }
}

void CPed::ResetGunFlashAlpha()
{
    if (m_pWeaponFlashFrame)
    {
        RpAtomic *pFlashAtomic = (RpAtomic *)GetFirstObject(m_pWeaponFlashFrame);
        if (pFlashAtomic)
        {
            RpAtomicSetFlags(pFlashAtomic, 0);
            CVehicle::SetComponentAtomicAlpha(pFlashAtomic, 0);
        }
    }
}

int8 CPed::GetWeaponSkill()
{
    return GetWeaponSkill(GetWeapon()->GetWeaponType());
}

int8 CPed::GetWeaponSkill(eWeaponType weaponType)
{
    if (weaponType >= WEAPONTYPE_PISTOL && weaponType <= WEAPONTYPE_TEC9)
    {
        if (IsPlayer())
        {
            int32 nWeaponStatIndex = CWeaponInfo::GetSkillStatIndex(weaponType);

            if (CStats::GetStatValue(nWeaponStatIndex) >=
                CWeaponInfo::GetRequiredSkillStat(weaponType, WEAPONSKILL_PRO))
                return WEAPONSKILL_PRO;
            else if (CStats::GetStatValue(nWeaponStatIndex) >=
                     CWeaponInfo::GetRequiredSkillStat(weaponType, WEAPONSKILL_STD))
                return WEAPONSKILL_STD;
            else
                return WEAPONSKILL_POOR;
        }
        else if (weaponType == WEAPONTYPE_PISTOL && m_nPedType == PEDTYPE_COP)
        {
            return WEAPONSKILL_SPECIAL;
        }
        else
        {
            return m_nWeaponSkill;
        }
    }

    return WEAPONSKILL_STD;
}

void CPed::SetWeaponSkill(eWeaponType weaponType, int8 weaponSkill)
{
    if (!IsPlayer())
        m_nWeaponSkill = weaponSkill;
}

float CPed::GetBikeRidingSkill()
{
    if (GetPlayerData())
        return CMaths::Min(CStats::GetStatValue(229) / 1000.0f, 1.0f);
    else if (CharCreatedBy == MISSION_CHAR)
        return 1.0f;
    else
        return 0.0f;
}

void CPed::PreRender()
{
    if (!DoesRenderAndPreRenderThroughVehicle())
        PreRenderAfterTest();
}

void CPed::SpecialEntityPreCollisionStuff(CPhysical *pPhysical, bool bDoingShift, bool &bSkipTestEntirely,
                                          bool &bSkipCol, bool &bForceBuildingCol, bool &bForceSoftCol)
{
    if (pPhysical->GetIsTypeVehicle() && m_nPedFlags.bKnockedOffBike && m_pMyVehicle == pPhysical)
    {
        bSkipTestEntirely = true;
    }
    else if (m_pNOCollisionVehicle == pPhysical || pPhysical->m_pNOCollisionVehicle == this)
    {
        bSkipCol = true;
        if (!m_nPedFlags.bKnockedUpIntoAir || m_nPedFlags.bKnockedOffBike)
            m_nPhysicalFlags.bSkipLineCol = true;
    }
    else if (m_pAttachToEntity == pPhysical || pPhysical->m_pAttachToEntity == this)
    {
        bSkipTestEntirely = true;
    }
    else if (m_pAttachToEntity && pPhysical->m_pAttachToEntity)
    {
        bSkipTestEntirely = true;
    }
    else if (pPhysical->m_nPhysicalFlags.bDoorPhysics)
    {
        if (pPhysical->m_nPhysicalFlags.bInfiniteMass || pPhysical->m_nPhysicalFlags.bDoorHitEndStop)
            bForceBuildingCol = true;
        else if (bDoingShift)
            bSkipTestEntirely = true;
        else if (GetIsStuck() || pPhysical->GetIsStuck())
            bForceSoftCol = true;

        m_nPhysicalFlags.bSkipLineCol = true;
    }
    else if (pPhysical->m_nPhysicalFlags.bHangingPhysics || pPhysical->m_nPhysicalFlags.bPoolBallPhysics)
    {
        if (bDoingShift)
            bSkipCol = true;
        else if (GetIsStuck() || pPhysical->GetIsStuck())
            bForceSoftCol = true;

        m_nPhysicalFlags.bSkipLineCol = true;
    }
    else if (pPhysical->GetIsTypeObject())
    {
        CObject *pObject = (CObject *)pPhysical;

        if (pObject->m_nObjectFlags.bLampPostCollision && pObject->GetMatrix().GetUp().z < 0.66f)
        {
            bSkipCol = true;
        }
        // 342: a model index (no model ids in the DWARF)
        else if (pObject->GetModelIndex() == 342 &&
                 pObject->GetMatrix().GetTranslate().z < GetMatrix().GetTranslate().z)
        {
            bSkipCol = true;
        }
        else if ((pObject->m_pObjectInfo->m_fUprootLimit > 0.0f || pPhysical->m_nPhysicalFlags.bInfiniteMass) &&
                 CMaths::Abs(pPhysical->m_vecMoveSpeed.x) < 0.001f &&
                 CMaths::Abs(pPhysical->m_vecMoveSpeed.y) < 0.001f && CMaths::Abs(pPhysical->m_vecMoveSpeed.z) < 0.001f)
        {
            bForceBuildingCol = true;
        }
        else if (pPhysical->GetIsStuck())
        {
            bForceBuildingCol = true;
        }
    }
    // 441, 594, 564: model indices (no model ids in the DWARF)
    else if (pPhysical->GetModelIndex() == 441 || pPhysical->GetModelIndex() == 594 ||
             pPhysical->GetModelIndex() == 564)
    {
        bSkipCol = true;
    }
    else if (pPhysical->GetIsStuck())
    {
        bForceBuildingCol = true;
    }

    if (IsPlayer() && GetPedIntelligence()->GetTaskClimb())
        m_nPhysicalFlags.bSkipLineCol = true;
}

uint8 CPed::SpecialEntityCalcCollisionSteps(bool &bDoPreCheckAtFullSpeed, bool &bDoPreCheckAtHalfSpeed)
{
    uint8 nNumChecks;

    if (m_pAttachToEntity ||
        (!GetPlayerData() &&
         m_vecMoveSpeed.MagnitudeSqr() * CTimer::GetTimeStep() * CTimer::ms_fTimeStep < 0.3f * 0.3f))
        return 1;

    {
        float fStepDist = CTimer::ms_fTimeStep * m_vecMoveSpeed.Magnitude();

        if (GetPlayerData())
        {
            if (m_pGroundPhysical)
                nNumChecks =
                    CMaths::Ceil(2.0f * fStepDist / 0.3f) < 4.0f ? 4.0f : CMaths::Ceil(2.0f * fStepDist / 0.3f);
            else
                nNumChecks = CMaths::Ceil(fStepDist / 0.3f) < 2.0f ? 2.0f : CMaths::Ceil(fStepDist / 0.3f);
        }
        else
        {
            nNumChecks = CMaths::Ceil(1.5f * fStepDist / 0.3f);
            m_fElasticity *= 2.0f;
        }
    }

    return nNumChecks;
}

void CPed::SetIdle()
{
    switch (m_nPedState)
    {
    case PED_IDLE:
    case PED_FLEE_ENTITY:
    case PED_MUG:
        return;
    case PED_AIMGUN:
        SetPedState(PED_IDLE);
        break;
    default:
        break;
    }

    SetMoveState(PEDMOVE_STILL);
}

void CPed::SetLook(float fLookHeading)
{
    if (IsPedInControl())
    {
        SetPedState(PED_LOOK_HEADING);
        SetLookFlag(fLookHeading, false, false);
    }
}

void CPed::SetLook(CEntity *pLookEntity)
{
    if (IsPedInControl())
    {
        SetPedState(PED_LOOK_ENTITY);
        SetLookFlag(pLookEntity, false, false);
    }
}

void CPed::SetLookTimer(uint32 nTime)
{
    if (CTimer::GetTimeInMilliseconds() > m_nLookTimer)
        m_nLookTimer = CTimer::GetTimeInMilliseconds() + nTime;
}

void CPed::ClearLook()
{
    ClearLookFlag();
}

void CPed::Look()
{
    TurnBody();
}

bool CPed::TurnBody()
{
    float fDesiredHeading, fCurrentHeadingDegrees;
    bool rt = true;

    if (m_pEntLookEntity)
    {
        m_fLookHeading = CGeneral::GetRadianAngleBetweenPoints(
            m_pEntLookEntity->GetPosition().x, m_pEntLookEntity->GetPosition().y, GetPosition().x, GetPosition().y);
    }

    fDesiredHeading = CGeneral::LimitRadianAngle(m_fLookHeading);
    fCurrentHeadingDegrees = m_fCurrentHeading;

    if (fCurrentHeadingDegrees + PI < fDesiredHeading)
    {
        fDesiredHeading -= TWOPI;
    }
    else if (fCurrentHeadingDegrees - PI > fDesiredHeading)
    {
        fDesiredHeading += TWOPI;
    }

    float fHeadingChange = fCurrentHeadingDegrees - fDesiredHeading;
    m_fDesiredHeading = fDesiredHeading;

    if (fabsf(fHeadingChange) > 0.05f)
    {
        fCurrentHeadingDegrees += fHeadingChange / -5.0f;
        rt = false;
    }

    m_fCurrentHeading = fCurrentHeadingDegrees;
    m_fLookHeading = fDesiredHeading;

    return rt;
}

void CPed::Teleport(CVector NewCoors, Bool8 bClearOrientation)
{
    if (IsPlayer() || GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR))
    {
        GetPedIntelligence()->FlushImmediately(true);
    }

    CWorld::Remove(this);
    SetPosition(NewCoors);
    SetIsStanding(false);
    if (m_pDamageEntity)
        m_pDamageEntity->CleanUpOldReference(&m_pDamageEntity);
    m_pDamageEntity = NULL;
    CWorld::Add(this);

    SetMoveSpeed(0.0f, 0.0f, 0.0f);
    SetTurnSpeed(0.0f, 0.0f, 0.0f);
}

bool CPed::IsPlayer() const
{
    if (GetPedType() == PEDTYPE_PLAYER1 || GetPedType() == PEDTYPE_PLAYER2)
        return true;
    return false;
}

// defined in Entity.cpp and Vehicle.cpp; which headers declare them isn't in the DWARF
bool IsEntityPointerValid(CEntity *pEntity);
bool IsVehiclePointerValid(CVehicle *pVeh);

bool IsPedPointerValid(CPed *pPed)
{
    if (!IsPedPointerValid_NotInWorld(pPed))
        return false;

    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        return IsEntityPointerValid(pPed->m_pMyVehicle);

    return pPed->m_listEntryInfo.GetHeadPtr() || pPed == FindPlayerPed(-1);
}

bool IsPedPointerValid_NotInWorld(CPed *pPed)
{
    return CPools::GetPedPool().IsValidPtr(pPed);
}

bool CPed::IsPointerValid()
{
    int32 Index = CPools::GetPedPool().GetIndex(this) >> 8;

    if (Index >= 0 && Index < 140)
    {
        if (m_listEntryInfo.GetHeadPtr() || this == FindPlayerPed(-1))
            return true;
    }

    return false;
}

void RemoveAnimsFromAnimationBlock(RpClump *pClump, const char *pAnimBlock)
{
    CAnimBlock *pBlock = CAnimManager::GetAnimationBlock(pAnimBlock);

    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation(pClump);
    while (pAnim)
    {
        CAnimBlendHierarchy *pHier = pAnim->GetAnimHierarchy();
        int32 index = pHier - CAnimManager::ms_aAnimations;
        if (index >= pBlock->m_animIndex && index < pBlock->m_animIndex + pBlock->m_numAnims)
            pAnim->SetBlendDelta(-1000.0f);
        pAnim = RpAnimBlendGetNextAssociation(pAnim);
    }
}

void PlayRandomAnimationsFromAnimBlock(CPed *pPed, AssocGroupId grpId, uint32 animId, int32 numAnims)
{
}

void CPed::RestoreHeadingRate()
{
    m_fHeadingChangeRate = m_pPedStats->m_fMaxHeadingChange;
}

void CPed::RestoreHeadingRateCB(CAnimBlendAssociation *pAnim, void *pData)
{
    ((CPed *)pData)->m_fHeadingChangeRate = ((CPed *)pData)->m_pPedStats->m_fMaxHeadingChange;
}

void CPed::FlagToDestroyWhenNextProcessed()
{
    m_nFlags.bRemoveFromWorld = true;

    if (m_nPedFlags.bInVehicle && m_pMyVehicle)
    {
        if (m_pMyVehicle->pDriver == this)
        {
            CleanUpOldReference((CEntity **)&m_pMyVehicle->pDriver);
            m_pMyVehicle->pDriver = NULL;

            if (IsPlayer() && m_pMyVehicle->GetStatus() != STATUS_WRECKED)
                m_pMyVehicle->SetStatus(STATUS_ABANDONED);
        }
        else
        {
            m_pMyVehicle->RemovePassenger(this);
        }

        m_nPedFlags.bInVehicle = false;

        if (IsVehiclePointerValid(m_pMyVehicle) == true)
        {
            if (m_pMyVehicle)
                m_pMyVehicle->CleanUpOldReference((CEntity **)&m_pMyVehicle);
        }
        m_pMyVehicle = NULL;

        if (CharCreatedBy == MISSION_CHAR)
            SetPedState(PED_DEAD);
        else
            SetPedState(PED_NONE);
    }
}

void CPed::SetRadioStation()
{
    CPedModelInfo *pModelInfo;

    if (!IsPlayer() && m_pMyVehicle && m_pMyVehicle->pDriver == this)
    {
        pModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());

        if (CGeneral::GetRandomTrueFalse())
            m_pMyVehicle->m_VehicleAudioEntity.m_VehicleAudioSetting.RadioStation = pModelInfo->GetFirstRadioStation();
        else
            m_pMyVehicle->m_VehicleAudioEntity.m_VehicleAudioSetting.RadioStation = pModelInfo->GetSecondRadioStation();
    }
}

CEntity *CPed::AttachPedToEntity(CEntity *pEnt, CVector vecPos, uint16 nHeading, float fHeadingLimit,
                                 eWeaponType nWeaponType)
{
    if (!pEnt)
        return NULL;

    if (m_nPedFlags.bInVehicle)
        return NULL;

    m_pAttachToEntity = pEnt;
    m_pAttachToEntity->RegisterReference(&m_pAttachToEntity);

    m_vecAttachOffset = vecPos;
    m_nAttachLookDirn = nHeading;
    m_fAttachHeadingLimit = fHeadingLimit;

    if (IsPlayer())
        m_nFlags.bUsesCollision = false;
    else if (pEnt->GetIsTypeVehicle())
        m_pNOCollisionVehicle = pEnt;

    if (m_eStoredWeapon == WEAPONTYPE_UNIDENTIFIED)
    {
        m_eStoredWeapon = GetWeapon()->GetWeaponType();
        m_nOriginalWeaponAmmo = GetWeapon()->GetWeaponAmmoTotal();

        if (CTheScripts::pActiveScripts && strcmp(CTheScripts::pActiveScripts->ScriptName, "heist5") == 0)
        {
            m_eStoredWeapon = WEAPONTYPE_MINIGUN;
            m_nOriginalWeaponAmmo = 400;
        }
    }

    if (IsPlayer())
    {
        if (nWeaponType != WEAPONTYPE_UNARMED)
        {
            GiveWeapon(nWeaponType, 30000, false);
            GetPlayerData()->m_nChosenWeapon = nWeaponType;
            ((CPlayerPed *)this)->MakeChangesForNewWeapon(nWeaponType);

            if (nWeaponType == WEAPONTYPE_CAMERA)
            {
                TheCamera.SetNewPlayerWeaponMode(CCam::MODE_CAMERA, 0, 0);
            }
            // 338: a model index (no model ids in the DWARF)
            else if (pEnt->GetModelIndex() == 338 &&
                     !CWeaponInfo::GetWeaponInfo(nWeaponType, 1)->IsWeaponFlagSet(WEAPONINFO_FIRSTPERSON))
            {
                TheCamera.SetNewPlayerWeaponMode(CCam::MODE_AIMWEAPON_ATTACHED, 0, 0);
                GetPlayerData()->m_bFreeAiming = true;
            }
            else
            {
                TheCamera.SetNewPlayerWeaponMode(CCam::MODE_HELICANNON_1STPERSON, 0, 0);
            }
        }
    }
    else
    {
        GiveWeapon(nWeaponType, 30000, false);
        SetCurrentWeapon(nWeaponType);
    }

    SetPedState(PED_SNIPER_MODE);
    PositionAttachedPed();

    return pEnt;
}

CEntity *CPed::AttachPedToBike(CEntity *pEnt, CVector vecPos, uint16 nHeading, float fHeadingLimit,
                               float fVerticalLimit, eWeaponType nWeaponType)
{
    if (!AttachPedToEntity(pEnt, vecPos, nHeading, fHeadingLimit, nWeaponType))
        return NULL;

    m_fAttachVerticalLimit = fVerticalLimit;

    return pEnt;
}

void CPed::DettachPedFromEntity()
{
    CEntity *pTempEnt = m_pAttachToEntity;
    m_pAttachToEntity = NULL;

    if (GetPedState() == PED_DEAD)
    {
        return;
    }
    else if (GetPedState() == PED_DIE)
    {
        m_pNOCollisionVehicle = pTempEnt;
        ApplyMoveForce(-4.0f * pTempEnt->GetMatrix().GetForward() + CVector(0.0f, 0.0f, 4.0f));
        SetIsStanding(false);
    }
    else
    {
        CAnimManager::BlendAnimation((RpClump *)m_pRwObject, m_motionAnimGroup, ANIM_STD_IDLE, 1000.0f);

        m_nFlags.bUsesCollision = true;

        if (m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED)
        {
            GetWeapon()->SetWeaponAmmoInClip(0);
            GetWeapon()->SetWeaponAmmoTotal(0);
            SetCurrentWeapon(m_eStoredWeapon);
            GetWeapon()->SetWeaponAmmoTotal(m_nOriginalWeaponAmmo);
            m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
        }

        if (IsPlayer())
            ((CPlayerPed *)this)->ClearWeaponTarget();
    }
}

void CPed::Undress(char *ModelFilename)
{
    int32 modelId = GetModelIndex();

    DeleteRwObject();

    if (IsPlayer())
        modelId = 0;

    CStreaming::RequestSpecialModel(modelId, ModelFilename, STREAMING_MISSION_REQUIRED | STREAMING_KEEP_IN_MEMORY);

    CWorld::Remove(this);
}

void CPed::Dress()
{
    int32 modelId;

    modelId = GetModelIndex();
    m_nModelIndex = -1;
    SetModelIndex(modelId);

    if (m_nPedState != PED_DRIVING)
        SetPedState(PED_IDLE);

    CWorld::Add(this);

    RestoreHeadingRate();
}

bool CPed::IsAlive() const
{
    return m_nPedState != PED_DIE && m_nPedState != PED_DEAD;
}

void CPed::UpdateStatEnteringVehicle()
{
}

void CPed::UpdateStatLeavingVehicle()
{
}

void CPed::GetBonePosition(RwV3d &posn, uint32 boneTag, bool bCalledFromCamera)
{
    RpHAnimHierarchy *pHierarchy;
    int32 bone;
    RwMatrix *pMatrix;

    if (bCalledFromCamera)
    {
        if (!m_nPedFlags.bCalledPreRender)
        {
            UpdateRpHAnim();
            m_nPedFlags.bCalledPreRender = true;
        }
    }
    else if (!m_nPedFlags.bCalledPreRender)
    {
        *(CVector *)&posn = GetMatrix() * aStdBonePosisions[boneTag];
        return;
    }

    pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)GetRwObject());
    if (pHierarchy == NULL)
    {
        *(CVector *)&posn = GetPosition();
        return;
    }

    bone = RpHAnimIDGetIndex(pHierarchy, boneTag);

    pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[bone];

    posn = *RwMatrixGetPos(pMatrix);
}

void CPed::GetTransformedBonePosition(RwV3d &posn, uint32 boneTag, bool bCalledFromCamera)
{
    RpHAnimHierarchy *pHierarchy;
    int32 bone;
    RwMatrix *pMatrix;

    if (bCalledFromCamera)
    {
        if (!m_nPedFlags.bCalledPreRender)
        {
            UpdateRpHAnim();
            m_nPedFlags.bCalledPreRender = true;
        }
    }
    else if (!m_nPedFlags.bCalledPreRender)
    {
        *(CVector *)&posn = GetMatrix() * aStdBonePosisions[boneTag];
        return;
    }

    pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)GetRwObject());

    bone = RpHAnimIDGetIndex(pHierarchy, boneTag);

    pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[bone];

    RwV3dTransformPoints(&posn, &posn, 1, pMatrix);
}

void CPed::ReleaseCoverPoint()
{
    if (m_pCoverPoint)
    {
        m_pCoverPoint->ReleaseCoverPointForPed(this);
        m_pCoverPoint = NULL;
    }
}

CTaskSimpleHoldEntity *CPed::GetHoldingTask()
{
    CTaskSimpleHoldEntity *pTask =
        (CTaskSimpleHoldEntity *)GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HOLD_ENTITY);
    if (pTask == NULL)
    {
        pTask =
            (CTaskSimpleHoldEntity *)GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_PICKUP_ENTITY);
        if (pTask == NULL)
            pTask = (CTaskSimpleHoldEntity *)GetPedIntelligence()->FindTaskActiveByType(
                CTaskTypes::TASK_SIMPLE_PUTDOWN_ENTITY);
    }
    return pTask;
}

CEntity *CPed::GetEntityThatThisPedIsHolding()
{
    CTask *pTask;
    CEntity *pEntityBeingHeld = NULL;

    pTask = GetHoldingTask();
    if (pTask)
    {
        pEntityBeingHeld = ((CTaskSimpleHoldEntity *)pTask)->GetEntityBeingHeld();
    }
    else
    {
        pTask = GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_GO_PICKUP_ENTITY);
        if (pTask)
            pEntityBeingHeld = ((CTaskComplexGoPickUpEntity *)pTask)->GetEntityBeingHeld();
    }

    return pEntityBeingHeld;
}

void CPed::DropEntityThatThisPedIsHolding(bool8 deleteObj)
{
    CTaskSimpleHoldEntity *pTaskHold = GetHoldingTask();
    CEntity *pEntityBeingHeld;

    if (pTaskHold)
    {
        pEntityBeingHeld = pTaskHold->GetEntityBeingHeld();
        pTaskHold->DropEntity(this, true);

        if (deleteObj && pEntityBeingHeld)
        {
            if (!(pEntityBeingHeld->GetIsTypeObject() &&
                  ((CObject *)pEntityBeingHeld)->ObjectCreatedBy == MISSION_OBJECT))
            {
                pEntityBeingHeld->DeleteRwObject();
                CWorld::Remove(pEntityBeingHeld);
                delete pEntityBeingHeld;
            }
        }
    }
}

bool8 CPed::CanThrowEntityThatThisPedIsHolding()
{
    CTaskSimpleHoldEntity *pTask = GetHoldingTask();

    if (pTask)
        return pTask->CanThrowEntity();

    return false;
}

CEntity *CPed::GiveObjectToPedToHold(int32 modelIndex, bool8 dropCurrentObj)
{
    CTaskSimpleHoldEntity *pTask =
        (CTaskSimpleHoldEntity *)GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HOLD_ENTITY);
    bool8 giveObject = true;

    if (GetEntityThatThisPedIsHolding() && dropCurrentObj)
    {
        DropEntityThatThisPedIsHolding(true);
    }
    else if (pTask)
    {
        giveObject = false;
    }

    if (giveObject)
    {
        CEntity *pEntity = new CObject(modelIndex, false);
        pEntity->SetPosition(GetPosition());
        CWorld::Add(pEntity);

        CVector offset(0.0f, 0.0f, 0.0f);
        GetPedIntelligence()->AddTaskSecondary(
            new CTaskSimpleHoldEntity(pEntity, &offset, 6, 16, ANIM_STD_NUM, ANIM_STD_PED, true),
            TASK_SECONDARY_PARTIAL_ANIM);

        return pEntity;
    }

    return NULL;
}

void CPed::GiveWeaponAtStartOfFight()
{
    if (GetCharCreatedBy() == MISSION_CHAR)
        return;

    if (GetWeapon()->GetWeaponType() != WEAPONTYPE_UNARMED)
        return;

    switch (GetPedType())
    {
    case PEDTYPE_DEALER:
    case PEDTYPE_CRIMINAL:
    case PEDTYPE_PROSTITUTE:
        if ((RandomSeed & 1023) < 200)
        {
            if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED)
            {
                GiveDelayedWeapon(WEAPONTYPE_KNIFE, 50);
                SetCurrentWeapon(WEAPONTYPE_KNIFE);
            }
        }
        if ((RandomSeed & 1023) < 400)
        {
            if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED)
            {
                GiveDelayedWeapon(WEAPONTYPE_PISTOL, 50);
                SetCurrentWeapon(WEAPONTYPE_PISTOL);
            }
        }
        break;
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG2:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
    case PEDTYPE_GANG10:
        if ((RandomSeed & 1023) < 400)
        {
            if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED)
            {
                GiveDelayedWeapon(WEAPONTYPE_PISTOL, 50);
                SetCurrentWeapon(WEAPONTYPE_PISTOL);
            }
        }
        break;
    default:
        break;
    }
}

void CPed::GiveWeaponWhenJoiningGang()
{
    if (GetWeapon()->GetWeaponType() == WEAPONTYPE_UNARMED && m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED)
    {
        if (CCheat::IsCheatActive(CCheat::RECRUITME_AK47_CHEAT))
        {
            GiveDelayedWeapon(WEAPONTYPE_AK47, 200);
            SetCurrentWeapon(WEAPONTYPE_AK47);
        }
        else if (CCheat::IsCheatActive(CCheat::RECRUITME_ROCKET_CHEAT))
        {
            GiveDelayedWeapon(WEAPONTYPE_ROCKETLAUNCHER, 200);
            SetCurrentWeapon(WEAPONTYPE_ROCKETLAUNCHER);
        }
        else
        {
            GiveDelayedWeapon(WEAPONTYPE_PISTOL, 200);
            SetCurrentWeapon(WEAPONTYPE_PISTOL);
        }
    }
}

bool8 CPed::IsPlayingHandSignal()
{
    CTaskComplexPlayHandSignalAnim *pTask =
        (CTaskComplexPlayHandSignalAnim *)GetPedIntelligence()->FindTaskActiveByType(
            CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM);
    if (pTask)
        return true;

    return false;
}

void CPed::StopPlayingHandSignal()
{
    CTaskComplexPlayHandSignalAnim *pTask =
        (CTaskComplexPlayHandSignalAnim *)GetPedIntelligence()->FindTaskActiveByType(
            CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM);
    if (pTask)
        pTask->MakeAbortable(this, ABORT_PRIORITY_URGENT, NULL);
}

void CPed::SetPedState(const ePedState pedState)
{
    if (pedState == PED_DEAD || pedState == PED_DIE)
    {
        ReleaseCoverPoint();

        if (m_nPedFlags.bClearRadarBlipOnDeath)
            CRadar::ClearBlipForEntity(BLIPTYPE_CHAR, CPools::GetPedPool().GetIndex(this));
    }

    m_nPedState = pedState;
}

float CPed::GetWalkAnimSpeed()
{
    CAnimBlendStaticAssociation *pAnim = CAnimManager::GetAnimAssociation(m_motionAnimGroup, ANIM_STD_WALK);
    CAnimBlendHierarchy *pAnimBlendHierarchy = pAnim->GetAnimHierarchy();
    CAnimBlendSequence *pAnimBlendSequence = pAnimBlendHierarchy->GetAnimSequence(0);
    CAnimBlendKeyFrame *pKF;

    CAnimManager::UncompressAnimation(pAnimBlendHierarchy);

    if (pAnimBlendSequence->GetNumKeyFrames() > 0)
    {
        float dist, time;

        pKF = &pAnimBlendSequence->GetKeyFrame(pAnimBlendSequence->GetNumKeyFrames() - 1);
        dist = pKF->m_vecTranslation.y;

        pKF = (CAnimBlendKeyFrame *)pAnimBlendSequence->m_pKeyFrames;
        dist -= pKF->m_vecTranslation.y;

        time = pAnimBlendHierarchy->GetTotalTime();

        return dist / time;
    }

    return 0.0f;
}

bool CPed::UseFreeAimMagnetize()
{
    return false;
}

void CPed::SetWeaponLockOnTarget(CEntity *pEntLockOnTarget)
{
    CPlayerPed::bSwipeTargetHeads = m_pEntLockOnTarget && rand() % 10 == 0;

    if (m_pEntLockOnTarget)
        m_pEntLockOnTarget->CleanUpOldReference(&m_pEntLockOnTarget);
    m_pEntLockOnTarget = NULL;

    if (m_pEntMagnetizeTarget)
        m_pEntMagnetizeTarget->CleanUpOldReference(&m_pEntMagnetizeTarget);
    m_pEntMagnetizeTarget = NULL;

    if (pEntLockOnTarget == NULL || GetPedIntelligence()->IsInACarOrEnteringOne())
        return;

    m_pEntLockOnTarget = pEntLockOnTarget;
    m_pEntLockOnTarget->RegisterReference(&m_pEntLockOnTarget);
}

void CPed::GetHeadAndFootPositions(CVector &vecPedHead, CVector &vecPedFeet, bool bOffset)
{
    RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)m_pRwObject);

    int32 nHeadBoneID = RpHAnimIDGetIndex(pHierarchy, m_aPedFrames[2]->boneTag);
    RwMatrix *pMatHead = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nHeadBoneID];
    vecPedHead = *(CVector *)RwMatrixGetPos(pMatHead);

    int32 nLeftFootBoneID = RpHAnimIDGetIndex(pHierarchy, m_aPedFrames[9]->boneTag);
    RwMatrix *pMatLeftFoot = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nLeftFootBoneID];
    int32 nRightFootBoneID = RpHAnimIDGetIndex(pHierarchy, m_aPedFrames[10]->boneTag);
    RwMatrix *pMatRightFoot = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nRightFootBoneID];

    vecPedFeet.x = (RwMatrixGetPos(pMatLeftFoot)->x + RwMatrixGetPos(pMatRightFoot)->x) * 0.5f;
    vecPedFeet.y = (RwMatrixGetPos(pMatLeftFoot)->y + RwMatrixGetPos(pMatRightFoot)->y) * 0.5f;
    vecPedFeet.z = (RwMatrixGetPos(pMatLeftFoot)->z + RwMatrixGetPos(pMatRightFoot)->z) * 0.5f;

    if (bOffset)
    {
        CVector vecOffsetHead(0.5f, 0.0f, 0.2f);
        CVector vecOffsetFeet(-0.5f, 0.0f, -0.2f);

        CVector tempVectorHead(0.0f, 0.0f, 0.0f);
        CVector tempVectorFeet(0.0f, 0.0f, 0.0f);

        RwV3dTransformVectors((RwV3d *)&tempVectorHead, (RwV3d *)&vecOffsetHead, 1,
                              (RwMatrix *)&TheCamera.m_cameraMatrix);
        RwV3dTransformVectors((RwV3d *)&tempVectorFeet, (RwV3d *)&vecOffsetFeet, 1,
                              (RwMatrix *)&TheCamera.m_cameraMatrix);

        vecPedHead += tempVectorHead;
        vecPedFeet += tempVectorFeet;
    }
}

const char *CPed::GetPedStateString()
{
    switch (m_nPedState)
    {
    case PED_NONE:
        return "PED_NONE";
    case PED_IDLE:
        return "PED_IDLE";
    case PED_LOOK_ENTITY:
        return "PED_LOOK_ENTITY";
    case PED_LOOK_HEADING:
        return "PED_LOOK_HEADING";
    case PED_WANDER_RANGE:
        return "PED_WANDER_RANGE";
    case PED_WANDER_PATH:
        return "PED_WANDER_PATH";
    case PED_SEEK_POSITION:
        return "PED_SEEK_POSITION";
    case PED_SEEK_ENTITY:
        return "PED_SEEK_ENTITY";
    case PED_FLEE_POSITION:
        return "PED_FLEE_POSITION";
    case PED_FLEE_ENTITY:
        return "PED_FLEE_ENTITY";
    case PED_PURSUE:
        return "PED_PURSUE";
    case PED_FOLLOW_PATH:
        return "PED_FOLLOW_PATH";
    case PED_SNIPER_MODE:
        return "PED_SNIPER_MODE";
    case PED_ROCKETLAUNCHER_MODE:
        return "PED_ROCKETLAUNCHER_MODE";
    case PED_DUMMY:
        return "PED_DUMMY";
    case PED_PAUSE:
        return "PED_PAUSE";
    case PED_ATTACK:
        return "PED_ATTACK";
    case PED_FIGHT:
        return "PED_FIGHT";
    case PED_FACE_PHONE:
        return "PED_FACE_PHONE";
    case PED_MAKE_PHONECALL:
        return "PED_MAKE_PHONECALL";
    case PED_CHAT:
        return "PED_CHAT";
    case PED_MUG:
        return "PED_MUG";
    case PED_AIMGUN:
        return "PED_AIMGUN";
    case PED_AI_CONTROL:
        return "PED_AI_CONTROL";
    case PED_SEEK_CAR:
        return "PED_SEEK_CAR";
    case PED_SEEK_BOAT_POSITION:
        return "PED_SEEK_BOAT_POSITION:";
    case PED_FOLLOW_ROUTE:
        return "PED_FOLLOW_ROUTE";
    case PED_CPR:
        return "PED_CPR";
    case PED_SOLICIT:
        return "PED_SOLICIT";
    case PED_BUY_ICE_CREAM:
        return "PED_BUY_ICE_CREAM";
    case PED_INVESTIGATE_EVENT:
        return "PED_INVESTIGATE_EVENT";
    case PED_EVADE_STEP:
        return "PED_EVADE_STEP";
    case PED_ON_FIRE:
        return "PED_ON_FIRE";
    case PED_SUNBATHE:
        return "PED_SUNBATHE";
    case PED_FLASH:
        return "PED_FLASH";
    case PED_JOG:
        return "PED_JOG";
    case PED_ANSWER_MOBILE:
        return "PED_ANSWER_MOBILE";
    case PED_HANG_OUT:
        return "PED_HANG_OUT";
    case PED_STATES_NO_AI:
        return "PED_STATES_NO_AI";
    case PED_ABSEIL_FROM_HELI:
        return "PED_ABSEIL_FROM_HELI";
    case PED_SIT:
        return "PED_SIT";
    case PED_JUMP:
        return "PED_JUMP";
    case PED_FALL:
        return "PED_FALL";
    case PED_GETUP:
        return "PED_GETUP";
    case PED_STAGGER:
        return "PED_STAGGER";
    case PED_EVADE_DIVE:
        return "PED_EVADE_DIVE";
    case PED_STATES_CAN_SHOOT:
        return "PED_STATES_CAN_SHOOT";
    case PED_ENTER_TRAIN:
        return "PED_ENTER_TRAIN";
    case PED_EXIT_TRAIN:
        return "PED_EXIT_TRAIN";
    case PED_ARREST_PLAYER:
        return "PED_ARREST_PLAYER";
    case PED_DRIVING:
        return "PED_DRIVING";
    case PED_PASSENGER:
        return "PED_PASSENGER";
    case PED_TAXI_PASSENGER:
        return "PED_TAXI_PASSENGER";
    case PED_OPEN_DOOR:
        return "PED_OPEN_DOOR";
    case PED_DIE:
        return "PED_DIE";
    case PED_DEAD:
        return "PED_DEAD";
    case PED_DIE_BY_STEALTH:
        return "PED_DIE_BY_STEALTH";
    case PED_CARJACK:
        return "PED_CARJACK";
    case PED_DRAGGED_FROM_CAR:
        return "PED_DRAGGED_FROM_CAR";
    case PED_ENTER_CAR:
        return "PED_ENTER_CAR";
    case PED_STEAL_CAR:
        return "PED_STEAL_CAR";
    case PED_EXIT_CAR:
        return "PED_EXIT_CAR";
    case PED_HANDS_UP:
        return "PED_HANDS_UP";
    case PED_ARRESTED:
        return "PED_ARRESTED";
    case PED_DEPLOY_STINGER:
        return "PED_DEPLOY_STINGER";
    default:
        return "UNKNOWN STATE";
    }
}
