// Work in progress (chunk #160). Not drafted yet (the "// --- ... go here ---" markers): ProcessControl,
// SetRealMoveAnim, ProcessWeaponSwitch, ProcessAnimGroups, FindWeaponLockOnTarget, DisplayTargettingDebug,
// FindNextWeaponLockOnTarget, HandleTapToTarget, Compute3rdPersonMouseTarget, DrawTriangleForMouseRecruitPed,
// ProcessGroupBehaviour, MakeThisPedJoinOurGroup. Drafted but not matching:
// - SetInitialState: the attach block's 64-bit flags read-modify-write and the 0x78c store order
// - CanPlayerStartMission: placement of the shared return-false block, r0/r1 for the intelligence pointer
// - ReApplyMoveAnims: moveAnims goes to the literal pool here, .rodata in the original (shared with
//   SetRealMoveAnim's table by constmerge?)
// - DoesPlayerWantNewWeapon (6 bytes short), AnnoyPlayerPed (cbz vs cmp #1 on bUsingVees)
// - UpdateCameraWeaponModes: literal pool order; MakeChangesForNewWeapon(int): only its tail-branch offset
// - ForceGroupToAlwaysFollow: the tail call's offset (the inlined TellGroupToStartFollowingPlayer?)
// - HandleSprintEnergy, ControlButtonSprint: clang tests fRate == 0 before DoesNotGetTired
// - HandlePlayerBreath: the cheat/bUnderwater test and the 2 * fRate add (vadd s16, s16)
// - FindSprayableBuilding: register choice for the zero arguments of FindObjectsInRange
#include "PlayerPed.h"
#include <float.h>
#include <string.h>
#include "PedGroup.h"
#include "PedIntelligence.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Core/Camera.h"
#include "../Core/Pad.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Control/gamelogic.h"
#include "../Core/Fire.h"
#include "../Renderer/mblur.h"
#include "../Task/TaskPlayer.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskTypes.h"
#include "../Event/EventTypes.h"
#include "../Vehicles/Vehicle.h"
#include "../Control/carctrl.h"
#include "../Task/TaskFlee.h"
#include "../Renderer/Sprite.h"
#include "../Core/Pools.h"
#include "copped.h"
#include "../Collision/Collision.h"
#include "../Control/cheat.h"
#include "../Weapons/Weapon.h"
#include "../Core/General.h"
#include "../Event/Events.h"
#include "../Control/tag.h"
#include "../Objects/Object.h"
#include "../FrontEnd/HID.h"
#include "../Collision/ColPoint.h"
#include "../Weapons/WeaponEffects.h"
#include "../Animation/AnimBlendAssociation.h"

float TargetAngleCone = 90.0f;
float WiderTargetAngleCone = 140.0f;
float ConeShift = 3.0f;

bool CPlayerPed::bDebugPlayerInvincible;
bool CPlayerPed::bDebugTargetting;
bool CPlayerPed::bDebugTapToTarget;
bool CPlayerPed::bSwipeTargetHeads;
bool CPlayerPed::bHasDisplayedPlayerQuitEnterCarHelpText;

CPlayerPed::CPlayerPed(int32 nPlayerInfoIndex, bool bForReplay)
    : CPed(PEDTYPE_PLAYER1)
{
    m_pPlayerData = &CWorld::Players[nPlayerInfoIndex].PlayerPedData;

    m_pPlayerData->AllocateData();

    SetModelIndex(0);
    SetInitialState(bForReplay);

    SetWeaponLockOnTarget(NULL);

    SetPedState(PED_IDLE);

    // makes sure the idle anims are in memory
    CAnimManager::GetAnimationBlockIndex("playidles");

    if (!bForReplay)
    {
        GetPlayerData()->m_PlayerGroup = CPedGroups::AddGroup();
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupIntelligence()->SetDefaultTaskAllocatorType(5);
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].SetGroupCreatedBy(1);
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->SetLeader(this);
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].Process();
        GetPlayerData()->m_GroupStuffDisabled = false;
        GetPlayerData()->m_GroupAlwaysFollow = false;
        GetPlayerData()->m_GroupNeverFollow = false;
    }

    m_nMaxHealth = m_nHealth = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_MAX_HEALTH);
    m_nExtraMeleeCombo = 15;
    m_nExtraMeleeComboFlags = 15;

    m_pMouseLockOnRecruitPed = NULL;
    m_iMouseLockOnRecruitTimer = 0;

    m_PedSpeechAudioEntity.Initialise(this);
    GetPedIntelligence()->SetInformRespectedFriends(30.0f, 2);
}

CPlayerPed::~CPlayerPed()
{
    if (GetPlayerData()->m_MeleeWeaponAnimReferenced)
    {
        CAnimBlock *pAnimBlock =
            CAnimManager::GetAnimBlendAssoc(GetPlayerData()->m_MeleeWeaponAnimReferenced)->GetAnimBlock();
        int32 blockIndex = pAnimBlock - CAnimManager::ms_aAnimBlocks;
        CAnimManager::RemoveAnimBlockRef(blockIndex);
        GetPlayerData()->m_MeleeWeaponAnimReferenced = ANIM_STD_PED;
    }
    if (GetPlayerData()->m_MeleeWeaponAnimReferencedExtra)
    {
        CAnimBlock *pAnimBlock =
            CAnimManager::GetAnimBlendAssoc(GetPlayerData()->m_MeleeWeaponAnimReferencedExtra)->GetAnimBlock();
        int32 blockIndex = pAnimBlock - CAnimManager::ms_aAnimBlocks;
        CAnimManager::RemoveAnimBlockRef(blockIndex);
        GetPlayerData()->m_MeleeWeaponAnimReferencedExtra = ANIM_STD_PED;
    }
    CPedGroups::RemoveGroup(GetPlayerData()->m_PlayerGroup);
}

void CPlayerPed::SetupPlayerPed(int32 nPlayerNum)
{
    CPlayerInfo *pPlayer = &CWorld::Players[nPlayerNum];
    pPlayer->pPed = new CPlayerPed(nPlayerNum, false);

    if (nPlayerNum == 1)
        pPlayer->pPed->SetPedType(PEDTYPE_PLAYER2);

    pPlayer->pPed->SetOrientation(0.0f, 0.0f, 0.0f);

    CWorld::Add(pPlayer->pPed);
    pPlayer->pPed->SetShootingAccuracy(100);
    CWorld::Players[nPlayerNum].PlayerState = 0;
}

void CPlayerPed::RemovePlayerPed(int32 nPlayerNum)
{
    CPed *pPed = CWorld::Players[nPlayerNum].pPed;

    if (pPed == NULL)
        return;

    if (pPed->m_pMyVehicle && pPed->m_pMyVehicle->pDriver == pPed)
    {
        pPed->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
        pPed->m_pMyVehicle->SetGasPedal(0.0f);
        pPed->m_pMyVehicle->SetBrakePedal(0.1f);
    }

    CWorld::Remove(CWorld::Players[nPlayerNum].pPed);
    delete CWorld::Players[nPlayerNum].pPed;
    CWorld::Players[nPlayerNum].pPed = NULL;
}

void CPlayerPed::DeactivatePlayerPed(int32 nPlayerNum)
{
    CWorld::Remove(CWorld::Players[nPlayerNum].pPed);
}

void CPlayerPed::ReactivatePlayerPed(int32 nPlayerNum)
{
    CWorld::Add(CWorld::Players[nPlayerNum].pPed);
}

void CPlayerPed::SetInitialState(bool bReplay)
{
    CMBlur::ClearDrunkBlur();
    CTimer::SetTimeScale(1.0f);

    SetUsesCollision(true);
    m_nPhysicalFlags.bDoGravity = true;

    ClearAimFlag();
    ClearLookFlag();

    m_nPedFlags.bRenderPedInCar = true;

    if (m_pFire)
        m_pFire->Extinguish();

    SetPedState(PED_IDLE);
    SetMoveState(PEDMOVE_STILL);

    m_nPedFlags.bIsDucking = false;
    m_nPedFlags.bDontRender = false;
    m_nPedFlags.bIsBeingArrested = false;
    m_nPedFlags.bCanExitCar = true;

    GetPedIntelligence()->FlushIntelligence();

    RpAnimBlendClumpRemoveAllAssociations((RpClump *)m_pRwObject);

    GetPedIntelligence()->AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);

    m_motionAnimGroup = ANIM_PLAYER_PED;
    m_nPedFlags.bIsPedDieAnimPlaying = false;
    if (GetPlayerData())
        GetPlayerData()->m_bAdrenaline = false;
    SetRealMoveAnim();
    m_pPedStats->m_nTemper = 50;

    if (m_pAttachToEntity)
    {
        SetUsesCollision(true);
        m_nOriginalWeaponAmmo = 0;
        m_pAttachToEntity = NULL;
    }

    GetPedIntelligence()->AddTaskSecondaryFacialComplex(new CTaskComplexFacial());

    if (!bReplay)
        TellGroupToStartFollowingPlayer(true, false, true);

    if (GetPlayerData())
        GetPlayerData()->SetInitialState();
}

CPad *CPlayerPed::GetPadFromPlayer()
{
    switch (m_nPedType)
    {
    case PEDTYPE_PLAYER1:
        return CPad::GetPad(0);
    case PEDTYPE_PLAYER2:
        return CPad::GetPad(1);
    default:
        return NULL;
    }
}

Bool8 CPlayerPed::CanPlayerStartMission()
{
    if (CGameLogic::GameState == 0 && !CGameLogic::IsCoopGameGoingOn())
    {
        if (IsPedInControl() || GetPedState() == PED_DRIVING)
        {
            if ((GetPedIntelligence()->GetNonTempTaskEventResponse() == NULL ||
                 (GetPedIntelligence()->GetTaskPrimary() &&
                  GetPedIntelligence()->GetTaskPrimary()->GetTaskType() == CTaskTypes::TASK_SIMPLE_CAR_DRIVE &&
                  GetPedIntelligence()->GetTaskSecondaryAttack() == NULL)) &&
                IsAlive() == true)
            {
                return GetPedIntelligence()->GetEventOfType(CEventTypes::EVENT_SCRIPT_COMMAND) == NULL;
            }
        }
    }
    return false;
}

bool CPlayerPed::IsHidden() const
{
    if (m_nPedFlags.bInVehicle)
        return false;
    return GetLightingTotal() <= 0.05f;
}

void CPlayerPed::ReApplyMoveAnims()
{
    const AnimationId moveAnims[] = {ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_IDLE, ANIM_STD_STARTWALK};

    for (int32 i = 0; i < 5; i++)
    {
        CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetAssociation((RpClump *)m_pRwObject, moveAnims[i]);
        if (pAnim)
        {
            CAnimBlendStaticAssociation *pNeededAnim =
                CAnimManager::GetAnimAssociation(m_motionAnimGroup, moveAnims[i]);
            if (pAnim->GetAnimHashKey() != pNeededAnim->GetAnimHashKey())
            {
                CAnimBlendAssociation *pNewAnim =
                    CAnimManager::AddAnimation((RpClump *)m_pRwObject, m_motionAnimGroup, moveAnims[i]);
                pNewAnim->SetBlendDelta(pAnim->GetBlendDelta());
                pNewAnim->SetBlendAmount(pAnim->GetBlendAmount());
                pAnim->SetBlendDelta(-1000.0f);
                pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
            }
        }
    }
}

bool CPlayerPed::DoesPlayerWantNewWeapon(eWeaponType newWeapon, bool bInCar)
{
    CPad *pPad = GetPadFromPlayer();
    int32 slot = CWeaponInfo::GetWeaponInfo(newWeapon, 1)->m_nWeaponSlot;
    eWeaponType playersWeapon = m_WeaponSlots[slot].m_eWeaponType;

    if ((playersWeapon == newWeapon) | (playersWeapon == WEAPONTYPE_UNARMED) || bInCar)
        return true;

    if (GetPedIntelligence()->GetTaskJetPack() && slot == m_nCurrentWeapon &&
        CWeaponInfo::GetWeaponInfo(playersWeapon, GetWeaponSkill(playersWeapon))->m_nFlags & WEAPONINFO_AIMWITHARM)
        return false;

    if (CWeaponInfo::GetWeaponInfo(playersWeapon, GetWeaponSkill(playersWeapon))->m_nFlags & WEAPONINFO_AIMWITHARM)
        return false;

    if ((GetPedState() == PED_AIMGUN || GetPedState() == PED_ATTACK) && slot == m_nCurrentWeapon)
        return false;

    return true;
}

int nTestPlayerWeaponAccuracy = 95;
float fTestPlayerWeaponReAimRate = 0.94f;

void CPlayerPed::ProcessPlayerWeapon(CPad *pPad)
{
}

void CPlayerPed::PickWeaponAllowedFor2Player()
{
    if (!m_WeaponSlots[GetPlayerData()->m_nChosenWeapon].CanBeUsedFor2Player())
        GetPlayerData()->m_nChosenWeapon = 0;
}

void CPlayerPed::UpdateCameraWeaponModes(CPad *pPad)
{
    switch (GetWeapon()->m_eWeaponType)
    {
    case WEAPONTYPE_CAMERA:
        TheCamera.SetNewPlayerWeaponMode(CCam::MODE_CAMERA, 0, 0);
        break;
    case WEAPONTYPE_M4:
        TheCamera.SetNewPlayerWeaponMode(CCam::MODE_M16_1STPERSON, 0, 0);
        break;
    case WEAPONTYPE_SNIPERRIFLE:
        TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SNIPER, 0, 0);
        break;
    case WEAPONTYPE_ROCKETLAUNCHER_HS:
        TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER_HS, 0, 0);
        break;
    case WEAPONTYPE_ROCKETLAUNCHER:
        TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER, 0, 0);
        break;
    default:
        TheCamera.ClearPlayerWeaponMode();
        break;
    }
}

void CPlayerPed::MakeChangesForNewWeapon(int weaponSlot)
{
    if (weaponSlot != -1)
        MakeChangesForNewWeapon(m_WeaponSlots[weaponSlot].m_eWeaponType);
}

void CPlayerPed::MakeChangesForNewWeapon(eWeaponType NewWeaponType)
{
    CWeapon *pCurrWeapon = GetWeapon();
    pCurrWeapon->StopWeaponEffect();

    if (GetPedState() == PED_SNIPER_MODE)
        TheCamera.ClearPlayerWeaponMode();

    SetCurrentWeapon(NewWeaponType);
    GetPlayerData()->m_nChosenWeapon = m_nCurrentWeapon;
    GetPlayerData()->m_fAttackButtonCounter = 0.0f;

    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType, GetWeaponSkill());
    GetWeapon()->m_nAmmoInClip = MIN(GetWeapon()->m_nAmmoTotal, (int32)pWeaponInfo->m_nAmmo);

    if (!(pWeaponInfo->m_nFlags & WEAPONINFO_CANAIM))
        ClearWeaponTarget();

    if (!(pWeaponInfo->m_nFlags & WEAPONINFO_ONLYFREEAIM))
        GetPlayerData()->m_bFreeAiming = false;

    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetAssociation((RpClump *)m_pRwObject, ANIM_WEAPON_ATTACK);
    if (pAnim)
        pAnim->SetFlag(ASSOC_FADEOUTWHENDONE | ASSOC_RUNNING);

    TheCamera.ClearPlayerWeaponMode();
}

void CPlayerPed::ClearWeaponTarget()
{
    if (m_nPedType == PEDTYPE_PLAYER1 || m_nPedType == PEDTYPE_PLAYER2)
    {
        SetWeaponLockOnTarget(NULL);
        TheCamera.ClearPlayerWeaponMode();
        CWeaponEffects::ClearCrossHair(m_nPedType);
    }
}

float CPlayerPed::GetWeaponRadiusOnScreen()
{
    eWeaponType weaponType = GetWeapon()->m_eWeaponType;
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(weaponType, GetWeaponSkill());
    float fScopeSizeMult = 0.5f / pWeaponInfo->m_fAccuracy;

    if (pWeaponInfo->m_eFireType == FIRETYPE_MELEE)
        return 0.0f;

    if (weaponType == WEAPONTYPE_SHOTGUN || weaponType == WEAPONTYPE_SAWNOFF_SHOTGUN ||
        weaponType == WEAPONTYPE_SPAS12_SHOTGUN)
    {
        const float SCOPE_SHOTGUN_MULT = 1.0f;
        fScopeSizeMult *= SCOPE_SHOTGUN_MULT;
    }
    else
    {
        const float SCOPE_RANGE_BASE = 15.0f;
        const float SCOPE_BUTTON_COUNTER_MULT = 0.5f;
        fScopeSizeMult *= MIN(SCOPE_RANGE_BASE / pWeaponInfo->m_fWeaponRange, 1.0f);
        fScopeSizeMult *= 1.0f + SCOPE_BUTTON_COUNTER_MULT * GetPlayerData()->m_fAttackButtonCounter;
        if (m_nPedFlags.bIsDucking)
            fScopeSizeMult *= 0.5f;
    }

    return MAX(fScopeSizeMult, 0.2f);
}

bool CPlayerPed::PedCanBeTargettedVehicleWise(CPed *pPed)
{
    return true;
}

bool LOSBlockedBetweenPeds(CEntity *pPed1, CEntity *pPed2)
{
    CVector VecPos1(0.0f, 0.0f, 0.0f);
    CVector VecPos2(0.0f, 0.0f, 0.0f);

    if (pPed1->GetIsTypePed())
    {
        ((CPed *)pPed1)->GetBonePosition(VecPos1, 4 /* BONETAG_NECK */, false);
        if (((CPed *)pPed1)->m_nPedFlags.bIsDucking)
            VecPos1.z += 0.35f;
    }
    else
    {
        VecPos1 = pPed1->GetPosition();
    }

    if (pPed2->GetIsTypePed())
        ((CPed *)pPed2)->GetBonePosition(VecPos2, 4 /* BONETAG_NECK */, false);
    else
        VecPos2 = pPed2->GetPosition();

    CColPoint colPoint;
    CEntity *pHitEntity = NULL;
    bool bResult = CWorld::ProcessLineOfSight(VecPos1, VecPos2, colPoint, pHitEntity, true, false, false, true, false,
                                              false, false, true);
    return bResult && pHitEntity != pPed2;
}

// --- ProcessControl, SetRealMoveAnim, ProcessWeaponSwitch, ProcessAnimGroups go here ---

CEntity *CPlayerPed::FindSprayableBuilding()
{
    float fRange = 8.0f;
    CVector vecSearchPos = GetPosition() + GetMatrix().GetForward() * fRange;
    int16 nNumBuildings = 0;
    CEntity *ppResults[16] = {NULL};

    CWorld::FindObjectsInRange(vecSearchPos, fRange, false, &nNumBuildings, 15, ppResults, true, false, false, false,
                               false);

    CEntity *pFoundEntity = NULL;
    float fBestAngle = TWOPI;

    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType, GetWeaponSkill());
    float fWeaponRange = pWeaponInfo->GetTargetRange();

    for (int32 i = 0; i < nNumBuildings; i++)
    {
        if (CTagManager::IsTag(ppResults[i]) == true && CTagManager::GetAlpha(ppResults[i]) != 255)
        {
            CVector vecTargetOffset = ppResults[i]->GetPosition() - GetPosition();
            if (vecTargetOffset.MagnitudeSqr() < fWeaponRange * fWeaponRange)
            {
                float fTestAngle = CMaths::ATan2(-vecTargetOffset.x, vecTargetOffset.y) - GetHeading();
                if (fTestAngle < -PI)
                    fTestAngle += TWOPI;
                else if (fTestAngle > PI)
                    fTestAngle -= TWOPI;

                if (fTestAngle < fBestAngle)
                {
                    fBestAngle = fTestAngle;
                    pFoundEntity = ppResults[i];
                }
            }
        }
    }

    if (pFoundEntity && LOSBlockedBetweenPeds(this, pFoundEntity) == true)
        pFoundEntity = NULL;

    return pFoundEntity;
}

// --- FindWeaponLockOnTarget, DisplayTargettingDebug go here ---

void CPlayerPed::RotatePlayerToTrackTarget()
{
}

bool CPlayerPed::MovementDisabledBecauseOfTargeting()
{
    return false;
}

// --- FindNextWeaponLockOnTarget goes here ---

float CPlayerPed::FindTargetPriority(CEntity *pTarget)
{
    float fPriority = 0.1f;

    switch (pTarget->GetType())
    {
    case ENTITY_TYPE_PED:
    {
        CPed *pPed = (CPed *)pTarget;
        if (pPed->GetCharCreatedBy() == MISSION_CHAR)
            fPriority = 0.25f;
        if (pPed->GetPedType() == PEDTYPE_GANG2)
            fPriority = 0.06f;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle && pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_TRAIN)
                fPriority = 0.01f;
            else
                fPriority = 0.03f;
        }
        if (CPedGroups::AreInSameGroup(this, pPed))
            fPriority = 0.0f;
        if (pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT) ||
            pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ARREST_PED))
            fPriority = 0.8f;
        if (pPed->m_nPedFlags.bThisPedIsATargetPriority)
            fPriority = 1.0f;
        break;
    }
    case ENTITY_TYPE_VEHICLE:
        fPriority = 0.03f;
        break;
    case ENTITY_TYPE_OBJECT:
    {
        CObject *pObject = (CObject *)pTarget;
        if (pObject->ObjectCreatedBy != MISSION_OBJECT && pObject->ObjectCreatedBy != 6)
            fPriority = 0.03f;
        break;
    }
    }
    return fPriority;
}

bool GetTouchDistance(bool bDebug, float fTapX, float fTapY, float fMinTouchDistance, CVector ScreenCoorsHead,
                      CVector ScreenCoorsFeet, float *pfDistanceOut)
{
    ScreenCoorsHead.x -= fMinTouchDistance * 0.5f;
    ScreenCoorsHead.y -= fMinTouchDistance * 0.5f;
    ScreenCoorsFeet.x += fMinTouchDistance * 0.5f;
    ScreenCoorsFeet.y += fMinTouchDistance * 0.5f;

    if (ScreenCoorsHead.x < fTapX && ScreenCoorsHead.y < fTapY && ScreenCoorsFeet.x > fTapX &&
        ScreenCoorsFeet.y > fTapY)
    {
        if (pfDistanceOut)
        {
            CVector vecMidpoint = (ScreenCoorsHead + ScreenCoorsFeet) / 2.0f;
            *pfDistanceOut = (vecMidpoint - CVector(fTapX, fTapY, 0.0f)).Magnitude();
            return true;
        }
    }
    return false;
}

// --- HandleTapToTarget goes here ---

void CPlayerPed::HandleMeleeTargeting()
{
    if (CPad::GetPad(0)->IsDisabled())
        return;

    bool bCarryingItem = GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HOLD_ENTITY) != NULL;
    if (bCarryingItem)
        return;

    eWeaponType weaponType = GetWeapon()->m_eWeaponType;
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(weaponType, GetWeaponSkill());
    eFireType Type = pWeaponInfo->GetWeaponFireType();

    if (weaponType != WEAPONTYPE_UNARMED)
    {
        if (weaponType == WEAPONTYPE_ROCKETLAUNCHER || weaponType == WEAPONTYPE_CAMERA || Type == FIRETYPE_INSTANT_HIT)
            return;
    }

    if (CPad::GetPad(0)->GetBlock())
        return;

    CPedPool &PedPool = CPools::GetPedPool();
    int32 nPoolSize = PedPool.GetSize();
    CEntity *pTargetEntity = NULL;
    float fClosestTarget = FLT_MAX;
    float fTargetRange = 10.0f;

    for (int ndx = 0; ndx < nPoolSize; ndx++)
    {
        CPed *pPed = PedPool.GetSlot(ndx);
        if (pPed && pPed != this && !pPed->m_nPedFlags.bNeverEverTargetThisPed && pPed->GetPedState() != PED_DRIVING &&
            pPed->GetPedState() != PED_PASSENGER && pPed->GetPedState() != PED_DIE && pPed->GetPedState() != PED_DEAD)
        {
            CVector2D vecPedToPlayer = pPed->GetPosition() - GetPosition();
            float fDistancePedToPlayer = vecPedToPlayer.Magnitude();
            if (fDistancePedToPlayer <= fTargetRange && fDistancePedToPlayer < fClosestTarget)
            {
                fClosestTarget = fDistancePedToPlayer;
                pTargetEntity = pPed;
            }
        }
    }

    if (pTargetEntity && pTargetEntity != GetWeaponLockOnTarget() && pTargetEntity != GetMagnetizeTarget())
    {
        GetPlayerData()->m_bDontAllowWeaponChange = true;
        SetWeaponLockOnTarget(pTargetEntity);
    }
}

void CPlayerPed::EvaluateTarget(CEntity *pTarget, CEntity **ppOldTarget, float *pOldTargetValue, float fWeaponRange,
                                float fLookOrientation, bool bTargetMustBeOnScreen)
{
    float fPedDistance = (pTarget->GetPosition() - GetPosition()).Magnitude();
    if (fPedDistance > fWeaponRange)
        return;

    CVector ScreenCoords(0.0f, 0.0f, 0.0f);
    if (bTargetMustBeOnScreen == false ||
        CSprite::CalcScreenCoors(pTarget->GetPosition(), &ScreenCoords, NULL, NULL, true, true) == true)
    {
        if (!DoesTargetHaveToBeBroken(pTarget, GetWeapon()))
        {
            float fOrientationToPed = CGeneral::GetATanOfXY(pTarget->GetPosition().x - GetPosition().x,
                                                            pTarget->GetPosition().y - GetPosition().y);
            fOrientationToPed = CGeneral::LimitRadianAngle(fOrientationToPed);

            float fOrientationDiff = ABS(fOrientationToPed - fLookOrientation);
            float fTestTargetValue = MAX(1.0f - fOrientationDiff * (PI / 4.0f), 0.0f);

            if (fPedDistance > 1.0f)
                fTestTargetValue = 1.0f / CMaths::Sqrt(CMaths::Sqrt(fPedDistance)) * fTestTargetValue;

            fTestTargetValue = fTestTargetValue * FindTargetPriority(pTarget);

            if (fTestTargetValue > *pOldTargetValue)
            {
                if (!LOSBlockedBetweenPeds(this, pTarget))
                {
                    *ppOldTarget = pTarget;
                    *pOldTargetValue = fTestTargetValue;
                }
            }
        }
    }
}

void CPlayerPed::EvaluateNeighbouringTarget(CEntity *pTarget, CEntity **ppOldTarget, float *pOldTargetValue,
                                            float fWeaponRange, float OrientationToTarget, bool bDirection)
{
    float fPedDistance, TestTargetValue;
    float OrientationToPed, OrientationDiff;

    fPedDistance = (pTarget->GetPosition() - GetPosition()).Magnitude();
    if (fPedDistance > fWeaponRange)
        return;
    if (DoesTargetHaveToBeBroken(pTarget, GetWeapon()))
        return;

    OrientationToPed = CGeneral::GetATanOfXY(pTarget->GetPosition().x - TheCamera.GetPosition().x,
                                             pTarget->GetPosition().y - TheCamera.GetPosition().y);
    OrientationDiff = OrientationToPed - OrientationToTarget;
    while (OrientationDiff > PI)
        OrientationDiff -= TWOPI;
    while (OrientationDiff < -PI)
        OrientationDiff += TWOPI;

    if (CMaths::Abs(OrientationDiff) < 50.0f * PI / 180.0f)
    {
        if (bDirection == true)
        {
            if (OrientationDiff > 0.0f)
                TestTargetValue = -CMaths::Abs(OrientationDiff);
            else
                TestTargetValue = -100000.0f;
        }
        else
        {
            if (OrientationDiff < 0.0f)
                TestTargetValue = -CMaths::Abs(OrientationDiff);
            else
                TestTargetValue = -100000.0f;
        }

        if (TestTargetValue > *pOldTargetValue)
        {
            *ppOldTarget = pTarget;
            *pOldTargetValue = TestTargetValue;
        }
    }
}

void CPlayerPed::Clear3rdPersonMouseTarget()
{
    if (m_pMouseLockOnRecruitPed)
    {
        m_pMouseLockOnRecruitPed->CleanUpOldReference((CEntity **)&m_pMouseLockOnRecruitPed);
        m_pMouseLockOnRecruitPed = NULL;
    }
}

// --- Compute3rdPersonMouseTarget, DrawTriangleForMouseRecruitPed go here ---

void CPlayerPed::Busted()
{
    GetPlayerWanted()->m_nWantedLevel = 0;
}

void CPlayerPed::SetWantedLevel(Int32 NewLevel)
{
    GetPlayerWanted()->SetWantedLevel(NewLevel);
}

void CPlayerPed::SetWantedLevelNoDrop(Int32 NewLevel)
{
    GetPlayerWanted()->SetWantedLevelNoDrop(NewLevel);
}

void CPlayerPed::CheatWantedLevel(Int32 NewLevel)
{
    GetPlayerWanted()->CheatWantedLevel(NewLevel);
}

bool CPlayerPed::DoesTargetHaveToBeBroken(CEntity *pTargetEnt, CWeapon *pWeapon)
{
    if (!pTargetEnt->GetIsVisible())
        return true;

    float fRangeMult = CWeapon::TargetWeaponRangeMultiplier(pTargetEnt, this);
    float fLength = (pTargetEnt->GetPosition() - GetPosition()).Magnitude();
    if (fLength >
        fRangeMult * CWeaponInfo::GetWeaponInfo(pWeapon->m_eWeaponType, GetWeaponSkill(pWeapon->m_eWeaponType))
                         ->GetTargetRange())
        return true;

    if (pWeapon->m_eWeaponType == WEAPONTYPE_SPRAYCAN && pTargetEnt->GetIsTypeBuilding() &&
        CTagManager::IsTag(pTargetEnt) == true && CTagManager::GetAlpha(pTargetEnt) == 255)
        return true;

    if (!CanIKReachThisTarget(pTargetEnt->GetPosition(), pWeapon, false))
        return true;

    return false;
}

bool CPlayerPed::CanIKReachThisTarget(CVector Target, CWeapon *pWeapon, bool bTestYaw)
{
    if (!(CWeaponInfo::GetWeaponInfo(pWeapon->m_eWeaponType, GetWeaponSkill(pWeapon->m_eWeaponType))->m_nFlags &
          WEAPONINFO_AIMWITHARM))
    {
        float FlatDist = CVector2D(Target - GetMatrix().GetTranslate()).Magnitude();
        if (GetMatrix().GetTranslate().z - Target.z > FlatDist)
            return false;
    }
    return true;
}

void CPlayerPed::KeepAreaAroundPlayerClear()
{
    CEntity **ppNearbyPeds = GetPedIntelligence()->GetNearbyPeds();
    const int N = 16;
    int i;

    for (i = 0; i < N; i++)
    {
        CEntity *pNearbyEntity = ppNearbyPeds[i];
        if (pNearbyEntity)
        {
            CPed *pNearbyPed = (CPed *)pNearbyEntity;
            if (pNearbyPed->GetCharCreatedBy() == RANDOM_CHAR && !pNearbyPed->m_nPedFlags.bInVehicle &&
                pNearbyPed->IsAlive() == true && !CPedGroups::ms_groups[0].GetGroupMembership()->IsMember(pNearbyPed))
            {
                if (pNearbyPed->GetIsOnScreen() == true && !pNearbyPed->m_nPedFlags.bKeepTasksAfterCleanUp)
                {
                    bool bHasAddedEvent = false;

                    CTask *pTask =
                        pNearbyPed->GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY);
                    if (pTask)
                    {
                        CTaskComplexSmartFleeEntity *pTaskFlee = (CTaskComplexSmartFleeEntity *)pTask;
                        if (pTaskFlee->GetFleeEntity() == this)
                            bHasAddedEvent = true;
                    }

                    if (!bHasAddedEvent)
                    {
                        CEvent *pEvent =
                            pNearbyPed->GetPedIntelligence()->GetEventOfType(CEventTypes::EVENT_SCRIPT_COMMAND);
                        if (pEvent)
                        {
                            CEventScriptCommand *pEventScriptCommand = (CEventScriptCommand *)pEvent;
                            if (pEventScriptCommand->GetTask() && pEventScriptCommand->GetTask()->GetTaskType() ==
                                                                      CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY)
                                bHasAddedEvent = true;
                        }
                    }

                    if (!bHasAddedEvent)
                    {
                        const float fSafeDistance = 1000.0f;
                        const int iFleeTime = 100000;
                        CTaskComplexSmartFleeEntity *pTask =
                            new CTaskComplexSmartFleeEntity(this, false, fSafeDistance, iFleeTime,
                                                            CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                                                            CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
                        pTask->SetMoveState(PEDMOVE_WALK);
                        CEventScriptCommand event(TASK_PRIMARY_PRIMARY, pTask, false);
                        pNearbyPed->GetPedIntelligence()->AddEvent(event, false);
                    }
                }
                else
                {
                    pNearbyPed->FlagToDestroyWhenNextProcessed();
                }
            }
        }
    }

    CEntity *ppResults[8];
    CVehicle *pVehicle;
    int16 Num;
    CVector vecDistance, vecPosition;

    if (m_nPedFlags.bInVehicle && m_pMyVehicle)
        vecPosition = m_pMyVehicle->GetPosition();
    else
        vecPosition = GetPosition();

    // the original copies the position into a temporary
    CWorld::FindObjectsInRange(CVector(GetPosition()), 15.0f, true, &Num, 6, ppResults, false, true, false, false,
                               false);

    for (i = 0; i < Num; i++)
    {
        pVehicle = (CVehicle *)ppResults[i];
        if (pVehicle->GetVehicleCreatedBy() != 2 && pVehicle->GetStatus() != STATUS_PLAYER &&
            pVehicle->GetStatus() != 9)  // STATUS_PLAYER_DISABLED in the DWARF
        {
            vecDistance = pVehicle->GetPosition() - vecPosition;
            if (vecDistance.MagnitudeSqr() > 25.0f)
            {
                // TEMPACT_WAIT (an enum the DWARF names, not in our headers yet)
                pVehicle->AutoPilot.TempAction = 1;
                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 5000;
            }
            else if ((vecPosition.x - pVehicle->GetPosition().x) * pVehicle->GetMatrix().GetForward().x +
                         (vecPosition.y - pVehicle->GetPosition().y) * pVehicle->GetMatrix().GetForward().y >
                     0.0f)
            {
                // TEMPACT_REVERSE
                pVehicle->AutoPilot.TempAction = 3;
                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2000;
            }
            else
            {
                // TEMPACT_GOFORWARD
                pVehicle->AutoPilot.TempAction = 9;
                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2000;
            }
            CCarCtrl::PossiblyRemoveVehicle(pVehicle);
        }
    }
}

CPlayerInfo *CPlayerPed::GetPlayerInfoForThisPlayerPed()
{
    for (Int32 Loop = 0; Loop < 2; Loop++)
    {
        if (CWorld::Players[Loop].pPed == this)
            return &CWorld::Players[Loop];
    }
    return NULL;
}

void CPlayerPed::DoStuffToGoOnFire()
{
    if (GetPedState() == PED_SNIPER_MODE)
        TheCamera.ClearPlayerWeaponMode();
}

void CPlayerPed::AnnoyPlayerPed(bool bUsingVees)
{
    if (m_pPedStats->m_nTemper < 52)
        m_pPedStats->m_nTemper++;
    else if (m_pPedStats->m_nTemper < 55 && bUsingVees == true)
        m_pPedStats->m_nTemper++;
    else if (bUsingVees == true)
        m_pPedStats->m_nTemper = 46;
}

void CPlayerPed::ClearAdrenaline()
{
    if (GetPlayerData()->m_bAdrenaline && GetPlayerData()->m_AdrenalineEndTime != 0)
    {
        GetPlayerData()->m_AdrenalineEndTime = 0;
        CTimer::SetTimeScale(1.0f);
    }
}

void CPlayerPed::SetPlayerMoveBlendRatio(CVector *pvecTarget)
{
    if (pvecTarget)
    {
        CVector2D vec2DDiff = *pvecTarget - GetPosition();
        GetPlayerData()->m_moveBlendRatio = vec2DDiff.Magnitude() * 2.0f;
        if (GetPlayerData()->m_moveBlendRatio > 2.0f)
            GetPlayerData()->m_moveBlendRatio = 2.0f;
    }
    else
    {
        switch (GetMoveState())
        {
        case PEDMOVE_WALK:
            GetPlayerData()->m_moveBlendRatio = 1.0f;
            break;
        case PEDMOVE_RUN:
            GetPlayerData()->m_moveBlendRatio = 1.8f;
            break;
        case PEDMOVE_SPRINT:
            GetPlayerData()->m_moveBlendRatio = 2.5f;
            break;
        default:
            GetPlayerData()->m_moveBlendRatio = 0.0f;
            break;
        }
    }
    SetRealMoveAnim();
}

CPed *CPlayerPed::FindPedToAttack()
{
    CPedPool &pool = CPools::GetPedPool();
    CPed *pTargetPed = NULL;
    float TargetDist = 99999.9f;
    int32 i = pool.GetSize();
    CVector CoorsPoint;
    CVector Point1 = FindPlayerCoors(-1);
    CVector Point2 = Point1 + TheCamera.m_cameraMatrix.GetForward() * 100.0f;
    Point1.z = 0.0f;
    Point2.z = 0.0f;

    while (i--)
    {
        CPed *pPed = pool.GetSlot(i);
        if (pPed && !pPed->IsPlayer() && pPed->IsAlive() == true &&
            !CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->IsMember(pPed) &&
            pPed->GetPedType() != PEDTYPE_GANG2)
        {
            CoorsPoint = pPed->GetPosition();
            CoorsPoint.z = 0.0f;

            float Dist = CCollision::DistToLine(&Point1, &Point2, &CoorsPoint);
            float RealDist = (CoorsPoint - Point1).Magnitude2D();
            if (RealDist > 20.0f)
                Dist += (RealDist - 20.0f) * 0.2f;

            if (pPed->GetPedType() >= PEDTYPE_GANG1 && pPed->GetPedType() <= PEDTYPE_GANG10)
                Dist = MAX(Dist * 0.5f - 2.0f, 0.0f);

            if (Dist < TargetDist)
            {
                TargetDist = Dist;
                pTargetPed = pPed;
            }
        }
    }
    return pTargetPed;
}

// --- ProcessGroupBehaviour goes here ---

void CPlayerPed::ForceGroupToAlwaysFollow(bool bOn)
{
    if (bOn == true)
    {
        GetPlayerData()->m_GroupAlwaysFollow = true;
        TellGroupToStartFollowingPlayer(true, false, true);
    }
    else
    {
        GetPlayerData()->m_GroupAlwaysFollow = false;
    }
}

void CPlayerPed::ForceGroupToNeverFollow(bool bOn)
{
    if (bOn == true)
    {
        GetPlayerData()->m_GroupNeverFollow = true;
        TellGroupToStartFollowingPlayer(false, false, true);
    }
    else
    {
        GetPlayerData()->m_GroupNeverFollow = false;
    }
}

void CPlayerPed::DisbandPlayerGroup()
{
    int NumMembers =
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader();

    if (NumMembers > 0)
    {
        if (NumMembers == 1)
            Say(150, 0, 1.0f, false, false, false);
        else
            Say(149, 0, 1.0f, false, false, false);
    }

    CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->RemoveAllFollowers(true);
}

// --- MakeThisPedJoinOurGroup goes here ---

void CPlayerPed::PlayerHasJustAttackedSomeone()
{
    PlayerWantsToAttack();
}

void CPlayerPed::PlayerWantsToAttack()
{
    if (CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader() > 0 &&
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].m_followLeader)
    {
        CEntity *pTargetEnt;
        CPed *pTargetPed;
        CPedGroupIntelligence *pGroupIntelligence =
            CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupIntelligence();

        pGroupIntelligence->ReportAllBarScriptTasksFinished();

        pTargetEnt = m_pEntLockOnTarget;
        if (CHID::GetInputType() == 2 && pTargetEnt == NULL)
            pTargetEnt = m_pMouseLockOnRecruitPed;

        if (pTargetEnt)
        {
            if (!pTargetEnt->GetIsTypePed())
            {
                if (CTagManager::IsTag(pTargetEnt))
                    return;
                if (pTargetEnt->GetIsTypeObject() && ((CObject *)pTargetEnt)->CanBeTargetted())
                    return;
                pTargetPed = FindPedToAttack();
            }
            else
            {
                pTargetPed = (CPed *)pTargetEnt;
            }
        }
        else
        {
            pTargetPed = FindPedToAttack();
        }

        if (pTargetPed)
            CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].PlayerGaveCommand_Attack(this, pTargetPed);
    }
}

void CPlayerPed::MakeGroupRespondToPlayerTakingDamage(const CEventDamage &eventDamage)
{
    CPed *pCulprit = (CPed *)eventDamage.GetInflictor();
    if (pCulprit &&
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader() > 0 &&
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].m_followLeader)
    {
        CPedGroupIntelligence *pGroupIntelligence =
            CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupIntelligence();
        CEventGroupEvent groupEvent(this, eventDamage.Clone());
        pGroupIntelligence->AddEvent(groupEvent);
    }
}

void CPlayerPed::TellGroupToStartFollowingPlayer(bool bFollow, bool bPlaySound, bool bChangeFollowEvenWhenEmpty)
{
    if (GetPlayerData()->m_GroupAlwaysFollow && bFollow != true)
        return;
    if (GetPlayerData()->m_GroupNeverFollow && bFollow)
        return;

    if (!bChangeFollowEvenWhenEmpty &&
        CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader() == 0)
        return;

    CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].m_followLeader = bFollow;
    CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupIntelligence()->SetDefaultTaskAllocatorType(5);

    if (bFollow == true)
    {
        CEventPlayerCommandToGroupAttack event(NULL);
        event.ComputeResponseTaskType(&CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup]);
        if (event.WillRespond() == true)
        {
            CEventPlayerCommandToGroupGather *pEvent = new CEventPlayerCommandToGroupGather(NULL);
            pEvent->SetResponseTaskType(event.GetResponseTaskType());
            CEventGroupEvent eventGroupEvent(this, pEvent);
            CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupIntelligence()->AddEvent(eventGroupEvent);
        }
    }

    if (bPlaySound == true)
    {
        int NumInGroup =
            CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader();
        if (NumInGroup > 0)
        {
            float FurthestDistance =
                CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].FindDistanceToFurthestMember();
            if (bFollow == true)
            {
                if (NumInGroup == 1)
                {
                    if (FurthestDistance < 3.0f)
                        Say(156, 0, 1.0f, false, false, false);
                    else if (FurthestDistance < 10.0f)
                        Say(154, 0, 1.0f, false, false, false);
                    else
                        Say(152, 0, 1.0f, false, false, false);
                }
                else
                {
                    if (FurthestDistance < 3.0f)
                        Say(155, 0, 1.0f, false, false, false);
                    else if (FurthestDistance < 10.0f)
                        Say(153, 0, 1.0f, false, false, false);
                    else
                        Say(151, 0, 1.0f, false, false, false);
                }
            }
            else
            {
                if (NumInGroup == 1)
                    Say(160, 0, 1.0f, false, false, false);
                else
                    Say(159, 0, 1.0f, false, false, false);
            }
        }
    }
}

bool abTempNeverLeavesGroup[8];

void CPlayerPed::MakePlayerGroupDisappear()
{
    for (Int32 Member = 0; Member < 7; Member++)
    {
        CPed *pPed = CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->GetMember(Member);
        if (pPed && pPed->GetCharCreatedBy() != MISSION_CHAR)
        {
            pPed->SetIsVisible(false);
            pPed->SetUsesCollision(false);
            abTempNeverLeavesGroup[Member] = pPed->m_nPedFlags.bNeverLeavesGroup;
            pPed->m_nPedFlags.bNeverLeavesGroup = true;
        }
    }
}

void CPlayerPed::MakePlayerGroupReappear()
{
    for (Int32 Member = 0; Member < 7; Member++)
    {
        CPed *pPed = CPedGroups::ms_groups[GetPlayerData()->m_PlayerGroup].GetGroupMembership()->GetMember(Member);
        if (pPed && pPed->GetCharCreatedBy() != MISSION_CHAR)
        {
            pPed->SetIsVisible(true);
            if (!pPed->m_nPedFlags.bInVehicle)
                pPed->SetUsesCollision(true);
            pPed->m_nPedFlags.bNeverLeavesGroup = abTempNeverLeavesGroup[Member];
        }
    }
}

void CPlayerPed::ResetSprintEnergy()
{
    GetPlayerData()->m_fSprintEnergy = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_SPRINT_ENERGY);
}

bool CPlayerPed::HandleSprintEnergy(bool bSprint, float fRate)
{
    if (bSprint == true)
    {
        if (CWorld::Players[CWorld::PlayerInFocus].DoesNotGetTired)
            return true;
        if (fRate != 0.0f && !GetPlayerData()->m_bAdrenaline)
        {
            if (GetPlayerData()->m_fSprintEnergy > -150.0f)
            {
                float ts = CTimer::GetTimeStep() * fRate;
                GetPlayerData()->m_fSprintEnergy = CMaths::Max(GetPlayerData()->m_fSprintEnergy - ts, -150.0f);
            }
            else
                return false;
        }
        return true;
    }
    else if (GetPlayerData()->m_fSprintEnergy < CStats::GetFatAndMuscleModifier(STAT_MODIFIER_SPRINT_ENERGY))
    {
        GetPlayerData()->m_fSprintEnergy += CTimer::GetTimeStep() * fRate * 0.5f;
    }
    return false;
}

float PLAYER_SPRINT_TAPADD = 4.0f;
float PLAYER_SPRINT_HOLDSUB = 0.7f;
float PLAYER_SPRINT_RELEASESUB = 0.2f;
float PLAYER_SPRINT_THRESHOLD = 5.0f;

struct SprintControlData
{
    float fTapAdd;
    float fHoldSub;
    float fReleaseSub;
    float fThreshhold;
    float fMaxLimit;

    float fEnergyRateStd;
    float fEnergyRateBashing;

    float fResultMult;
};

SprintControlData PLAYER_SPRINT_SET[4] = {
    {4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 1.0f, 0.5f, 0.3f},
    {4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 0.0f, 0.4f, 1.0f},
    {4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 1.0f, 0.3f, 0.3f},
    {4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 0.0f, 0.0f, 1.0f},
};

float CPlayerPed::ControlButtonSprint(eSprintType nSprintType)
{
    if (GetPlayerData() == NULL)
        return 0.0f;

    CPad *pPad = GetPadFromPlayer();
    bool bCanSprint = true;

    if (GetPlayerData()->m_bPlayerSprintDisabled ||
        (GetPlayerData()->m_fSprintControlCounter <= 0.0f && GetPlayerData()->m_fSprintEnergy <= 0.0f))
        bCanSprint = false;

    if (bCanSprint && pPad->SprintJustDown() == true)
    {
        GetPlayerData()->m_fSprintControlCounter =
            CMaths::Min(GetPlayerData()->m_fSprintControlCounter + PLAYER_SPRINT_SET[nSprintType].fTapAdd,
                        PLAYER_SPRINT_SET[nSprintType].fMaxLimit);
    }
    else if (bCanSprint && pPad->GetSprint(nSprintType) == true)
    {
        GetPlayerData()->m_fSprintControlCounter = CMaths::Max(
            GetPlayerData()->m_fSprintControlCounter - CTimer::GetTimeStep() * PLAYER_SPRINT_SET[nSprintType].fHoldSub,
            1.0f);
    }
    else if (GetPlayerData()->m_fSprintControlCounter > 0.0f)
    {
        GetPlayerData()->m_fSprintControlCounter =
            CMaths::Max(GetPlayerData()->m_fSprintControlCounter -
                            CTimer::GetTimeStep() * PLAYER_SPRINT_SET[nSprintType].fReleaseSub,
                        0.0f);
    }

    float fSprintMult = 0.0f;
    float fUseEnergyMult = 1.0f;

    if (GetPlayerData()->m_fSprintControlCounter > PLAYER_SPRINT_SET[nSprintType].fThreshhold)
    {
        fSprintMult = GetPlayerData()->m_fSprintControlCounter / PLAYER_SPRINT_SET[nSprintType].fThreshhold;
        fUseEnergyMult = PLAYER_SPRINT_SET[nSprintType].fEnergyRateBashing;
    }
    else if (GetPlayerData()->m_fSprintControlCounter > 0.0f && bCanSprint)
    {
        fSprintMult = 1.0f;
        fUseEnergyMult = PLAYER_SPRINT_SET[nSprintType].fEnergyRateStd;
    }

    if (FindPlayerVehicle(-1, false) || pPad->GetPedWalkLeftRight() || pPad->GetPedWalkUpDown())
    {
        if (fSprintMult > 0.0f)
        {
            if (HandleSprintEnergy(true, fUseEnergyMult))
                return 1.0f + CMaths::Max(fSprintMult - 1.0f, 0.0f) * PLAYER_SPRINT_SET[nSprintType].fResultMult;
            GetPlayerData()->m_fSprintControlCounter = 0.0f;
        }
    }
    return 0.0f;
}

float CPlayerPed::GetButtonSprintResults(eSprintType nSprintType)
{
    if (GetPlayerData()->m_fSprintControlCounter > PLAYER_SPRINT_THRESHOLD)
        return 1.0f + CMaths::Max(GetPlayerData()->m_fSprintControlCounter / PLAYER_SPRINT_THRESHOLD - 1.0f, 0.0f) *
                          PLAYER_SPRINT_SET[nSprintType].fResultMult;
    else if (GetPlayerData()->m_fSprintControlCounter > 0.0f)
        return 1.0f;
    return 0.0f;
}

void CPlayerPed::ResetPlayerBreath()
{
    GetPlayerData()->m_fBreath = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER);
    GetPlayerData()->m_bRequireHandleBreath = false;
}

void CPlayerPed::HandlePlayerBreath(bool bUnderwater, float fRate)
{
    if (!CCheat::IsCheatActive(70) && bUnderwater == true)
    {
        float ts = CTimer::GetTimeStep() * fRate;
        if (GetPlayerData()->m_fBreath > 0.0f && m_nPedFlags.bDrownsInWater)
            GetPlayerData()->m_fBreath = CMaths::Max(GetPlayerData()->m_fBreath - ts, 0.0f);
        else
            CWeapon::GenerateDamageEvent(this, this, WEAPONTYPE_DROWNING, (int32)(ts * 3.0f), PED_SPHERE_CHEST, 0);
    }
    else if (IsAlive() == true)
    {
        if (GetPlayerData()->m_fBreath < CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER))
            GetPlayerData()->m_fBreath += CTimer::GetTimeStep() * 2.0f * fRate;
    }
    GetPlayerData()->m_bRequireHandleBreath = false;
}
