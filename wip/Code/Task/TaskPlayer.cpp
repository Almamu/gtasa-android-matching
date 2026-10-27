// Work in progress: 25 of the 30 functions in the compiled draft match (C1/C2, D0/D1/D2 and header inlines counted
// separately); 8 of the unit's functions aren't drafted.
// Not matching yet:
// - CTaskSimpleSwim::CTaskSimpleSwim (C1/C2): the original's size; the original stores m_fStopTimer/m_nSwimTimer
//   (line 1644) before the bools/state word (line 1636), ours after. Clone, which inlines it, matches.
// - CTaskSimplePlayerOnFoot::ProcessPed: the original's size; the original loads the move state once (kept in r4
//   across the fighting-task calls) and computes bWasMoving with an orr of (state > 3) and (move == 4); every shape
//   tried (||, |, |=, if) branches or reloads.
// - PlayerControlDucked: the original's size; only the stick magnitude's operands are swapped (x*x first).
// - PlayerControlZeldaWeapon: 632 bytes against 652; the stick read under the first-person-weapon test differs
//   (the original only reads the pad when the weapon isn't first-person or two-player controls are on, and divides
//   by 128 again when Using1stPersonWeaponMode).
// Not drafted: ProcessPlayerWeapon (5364 bytes), PlayerControlFighter (with FIGHTER_STICK_* in use),
// PlayerControlZelda, CTaskSimpleSwim::ProcessControlInput, ProcessSwimAnims, ProcessSwimmingResistance and
// ProcessEffects (which inlines CreateFxSystem; until it's drafted CreateFxSystem isn't emitted).
#include "TaskPlayer.h"
#include "TaskAttack.h"
#include "TaskManager.h"
#include "TaskJumpFall.h"
#include "TaskSecondary.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Control/gamelogic.h"
#include "../Core/Camera.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Stats.h"
#include "../Core/World.h"
#include "../Renderer/Streaming.h"
#include "../Core/Timer.h"
#include "../Effects/fxManager.h"
#include "../Effects/fxSystem.h"
#include "../Event/EventGroup.h"
#include "../Event/EventTypes.h"
#include "../Event/Events.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Core/player.h"
#include "../Weapons/WeaponEffects.h"
#include "../Weapons/WeaponInfo.h"

float CTaskSimplePlayerOnFoot::FIGHTER_HEADING_CHANGE_RATE = -0.05f;
float CTaskSimplePlayerOnFoot::DUCK_HEADING_CHANGE_RATE = 0.05f;
float CTaskSimplePlayerOnFoot::SPRINT_THRESHOLD = 5.0f;
float CTaskSimplePlayerOnFoot::SPRINT_MAX = 11.0f;
float CTaskSimplePlayerOnFoot::SPRINT_TAPADD = 4.0f;
float CTaskSimplePlayerOnFoot::SPRINT_HOLDSUB = 0.7f;
float CTaskSimplePlayerOnFoot::SPRINT_RELEASESUB = 0.2f;

CTaskSimplePlayerOnFoot::CTaskSimplePlayerOnFoot()
    : CTaskSimple()
{
    m_nPlayerIdlesAnimBlock = CAnimManager::GetAnimationBlockIndex("playidles");
    m_nLastFrameProcessed = CTimer::m_FrameCounter;
    m_nFightIdleMoveCount = 0;
    m_fControlSprint = 0.0f;
    m_lastLookAtEntity = NULL;
}

CTaskSimplePlayerOnFoot::~CTaskSimplePlayerOnFoot()
{
}

bool CTaskSimplePlayerOnFoot::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    bool bReturn;
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        pPed->GetPlayerData()->m_moveBlendRatio = 0.0f;
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, pPed->m_motionAnimGroup, ANIM_STD_IDLE, 1000.0f);
    }
    else if (iPriority == ABORT_PRIORITY_URGENT)
    {
        if (pPed->GetPedIntelligence()->GetTaskSecondaryAttack())
        {
            if (pEvent && pEvent->GetEventPriority() < 61)
                return false;
            if (pEvent && pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE)
            {
                if (pPed->GetPedIntelligence()->GetTaskSecondaryAttack()->GetTaskType() ==
                        CTaskTypes::TASK_SIMPLE_THROW ||
                    ((CEventDamage *)pEvent)->GetFallDown())
                    pPed->GetPedIntelligence()->GetTaskSecondaryAttack()->MakeAbortable(pPed, ABORT_PRIORITY_URGENT,
                                                                                        pEvent);
            }
            else if (pPed->GetPedIntelligence()->GetTaskSecondaryAttack())
            {
                bReturn = pPed->GetPedIntelligence()->GetTaskSecondaryAttack()->MakeAbortable(
                    pPed, ABORT_PRIORITY_URGENT, pEvent);
                if (bReturn != true)
                    return false;
            }
        }
    }
    else
        return false;

    if (pPed->GetWeaponLockOnTarget() || pPed->GetPlayerData()->m_bFreeAiming || TheCamera.Using1stPersonWeaponMode())
    {
        if (pEvent && (pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE ||
                       pEvent->GetEventType() == CEventTypes::EVENT_IN_WATER))
        {
            CEventDamage *pDamageEvent = (CEventDamage *)pEvent;
            if (pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE &&
                !(pDamageEvent->HasKilledPed() && pDamageEvent->m_bWitnessedFirstHand))
            {
                if (pPed->m_pAttachToEntity)
                    return true;
                if (!pDamageEvent->GetFallDown() && (pDamageEvent->GetWeaponUsed() < WEAPONTYPE_ARMOUR ||
                                                     pDamageEvent->GetWeaponUsed() == WEAPONTYPE_UZI_DRIVEBY))
                    return true;
            }
            TheCamera.ClearPlayerWeaponMode();
            CWeaponEffects::ClearCrossHair(pPed->GetPedType());
            pPed->SetWeaponLockOnTarget(NULL);
        }
    }
    return true;
}

void CheckForTargetToPutHandsUp(CPlayerPed *pPlayerPed, CPed *pTargetPed)
{
    if (CWeaponInfo::GetWeaponInfo(pPlayerPed->GetWeapon()->GetWeaponType(), 1)->GetWeaponFireType() ==
            FIRETYPE_INSTANT_HIT &&
        pTargetPed && pTargetPed->GetPedIntelligence()->IsInSeeingRange(pPlayerPed->GetPosition()) == true)
    {
        CTask *task = pTargetPed->GetPedIntelligence()->GetTaskEventResponse();
        if (!task || task->GetTaskType() != CTaskTypes::TASK_COMPLEX_REACT_TO_GUN_AIMED_AT)
        {
            if (pPlayerPed->GetWeapon()->GetWeaponType() != WEAPONTYPE_PISTOL_SILENCED)
                pPlayerPed->Say(176, 0, 1.0f, 0, 0, 0);
            CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(pTargetPed);
            if (pPedGroup)
            {
                if (!CPedGroups::AreInSameGroup(pTargetPed, pPlayerPed))
                {
                    CEventGroupEvent groupEvent(pTargetPed, new CEventGunAimedAt(pPlayerPed));
                    pPedGroup->GetGroupIntelligence()->AddEvent(groupEvent);
                }
            }
            else
            {
                CEventGunAimedAt event(pPlayerPed);
                pTargetPed->GetPedIntelligence()->AddEvent(event, false);
            }
        }
    }
}

void CTaskSimplePlayerOnFoot::PlayIdleAnimations(CPlayerPed *pPlayerPed)
{
    CAnimBlendAssociation *pAnim;
    CPad *pPad = pPlayerPed->GetPadFromPlayer();

    if (CWorld::Players[0].pPed && CWorld::Players[1].pPed)
        return;

    if (TheCamera.m_WideScreenOn || pPlayerPed->m_nPedFlags.bIsDucking || pPlayerPed->m_nPedFlags.bUsingMobilePhone ||
        pPlayerPed->GetPedIntelligence()->GetTaskHold(false) || pPad->IsDisabled() ||
        pPlayerPed->GetMoveState() > PEDMOVE_STILL ||
        (pPlayerPed->m_motionAnimGroup != ANIM_PLAYER_PED && pPlayerPed->m_motionAnimGroup != ANIM_PLAYER_FAT_PED &&
         pPlayerPed->m_motionAnimGroup != ANIM_PLAYER_MUSCLE_PED))
        pPad->SetInputOccured();

    static const int32 aIdleAnims[4][2] = {{ANIM_PLAYER_IDLE1, ANIM_PLAYER_IDLES_PED},
                                           {ANIM_PLAYER_IDLE2, ANIM_PLAYER_IDLES_PED},
                                           {ANIM_PLAYER_IDLE3, ANIM_PLAYER_IDLES_PED},
                                           {ANIM_PLAYER_IDLE4, ANIM_PLAYER_IDLES_PED}};
    static int32 timeLastIdlePlayed = 0;
    static int32 lastIdlePlayed = -1;
    CAnimBlock *pAnimBlock = &CAnimManager::ms_aAnimBlocks[m_nPlayerIdlesAnimBlock];
    bool bFoundAnim;
    int32 howLongAgo = pPad->InputHowLongAgo();

    if (howLongAgo > 10000)
    {
        CStreaming::RequestAnimations(m_nPlayerIdlesAnimBlock, STREAMING_GAME_REQUIRED);
        if (pAnimBlock->m_loaded)
        {
            bFoundAnim = false;
            for (pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)pPlayerPed->GetRwObject()); pAnim;
                 pAnim = RpAnimBlendGetNextAssociation(pAnim))
            {
                CAnimBlendHierarchy *pHier = pAnim->GetAnimHierarchy();
                int32 index = pHier - CAnimManager::ms_aAnimations;
                if (index >= pAnimBlock->m_animIndex && index < pAnimBlock->m_animIndex + pAnimBlock->m_numAnims)
                {
                    bFoundAnim = true;
                    break;
                }
            }
            if (!bFoundAnim && !pPlayerPed->m_nPedFlags.bIsLooking && !pPlayerPed->m_nPedFlags.bIsRestoringLook &&
                howLongAgo - timeLastIdlePlayed > 20000)
            {
                int32 anim;
                do
                {
                    anim = CGeneral::GetRandomNumberInRange(0, 4);
                } while (anim == lastIdlePlayed);
                pAnim = CAnimManager::BlendAnimation((RpClump *)pPlayerPed->GetRwObject(),
                                                     (AssocGroupId)aIdleAnims[anim][1],
                                                     (AnimationId)aIdleAnims[anim][0], 8.0f);
                pAnim->SetFlag(ASSOC_IDLE);
                timeLastIdlePlayed = howLongAgo;
                lastIdlePlayed = anim;
                if (CStats::GetStatValue(303) != 0.0f && CTimer::GetTimeInMilliseconds() > 1200000)
                    pPlayerPed->Say(336, 0, 0.2f, 0, 0, 0);
            }
        }
    }
    else
    {
        if (pAnimBlock->m_loaded)
        {
            CStreaming::SetAnimationsAreDeletable(m_nPlayerIdlesAnimBlock);
            for (pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)pPlayerPed->GetRwObject()); pAnim;
                 pAnim = RpAnimBlendGetNextAssociation(pAnim))
            {
                if (pAnim->IsFlagSet(ASSOC_IDLE))
                    pAnim->SetBlendDelta(-8.0f);
            }
        }
        timeLastIdlePlayed = 0;
    }
}

float FIGHTER_STICK_BACKWARD_LIMIT = 0.75f;
float FIGHTER_STICK_TURNONSPOT_LIMIT = 0.4f;

void CTaskSimplePlayerOnFoot::PlayerControlZeldaWeapon(CPlayerPed *pPlayerPed)
{
    CTaskSimpleUseGun *pGunTask = pPlayerPed->GetPedIntelligence()->GetTaskUseGun();
    if (pGunTask == NULL)
        return;
    if (pPlayerPed->m_pAttachToEntity)
        return;

    CPad *pPad = pPlayerPed->GetPadFromPlayer();
    CVector2D vec2dStickVector(0.0f, 0.0f);
    if (!pGunTask->GetWeaponInfo()->IsWeaponFlagSet(WEAPONINFO_FIRSTPERSON) ||
        CGameLogic::IsPlayerUse2PlayerControls(pPlayerPed) || TheCamera.Using1stPersonWeaponMode())
    {
        vec2dStickVector = CVector2D(pPad->GetPedWalkLeftRight(), pPad->GetPedWalkUpDown());
        vec2dStickVector /= 128.0f;
    }

    if (CGameLogic::IsPlayerUse2PlayerControls(pPlayerPed) == true)
    {
        float moveBlendRatio = vec2dStickVector.Magnitude();
        if (moveBlendRatio > 0.0f)
        {
            float fStickAngle =
                CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -vec2dStickVector.x, vec2dStickVector.y) -
                TheCamera.Orientation;
            fStickAngle = CGeneral::LimitRadianAngle(fStickAngle);
            CVector vecDesiredDirection(-CMaths::Sin(fStickAngle), CMaths::Cos(fStickAngle), 0.0f);
            if (pPlayerPed->GetWeaponLockOnTarget())
            {
                if (!CGameLogic::IsPlayerAllowedToGoInThisDirection(pPlayerPed, vecDesiredDirection, 0.0f))
                    moveBlendRatio = 0.0f;
                vec2dStickVector.x =
                    moveBlendRatio * DotProduct(vecDesiredDirection, pPlayerPed->GetMatrix().GetRight());
                vec2dStickVector.y =
                    -(moveBlendRatio * DotProduct(vecDesiredDirection, pPlayerPed->GetMatrix().GetForward()));
            }
            else
            {
                pPlayerPed->m_fDesiredHeading = fStickAngle;
                if (!CGameLogic::IsPlayerAllowedToGoInThisDirection(pPlayerPed, vecDesiredDirection, 0.0f))
                    moveBlendRatio = 0.0f;
                vec2dStickVector.x = 0.0f;
                vec2dStickVector.y = -moveBlendRatio;
            }
        }
        if (pPlayerPed->GetWeaponLockOnTarget())
        {
            CVector vecToTarget = pPlayerPed->GetWeaponLockOnTarget()->GetPosition() - pPlayerPed->GetPosition();
            pPlayerPed->m_fDesiredHeading = CMaths::ATan2(-vecToTarget.x, vecToTarget.y);
        }
    }

    float fTempMag = vec2dStickVector.Magnitude();
    if (fTempMag > 1.0f)
        vec2dStickVector /= fTempMag;
    pGunTask->ControlGunMove(&vec2dStickVector);

    if (CTaskSimpleDuck::CanPedDuck(pPlayerPed) == true && pPad->DuckJustDown(pPlayerPed) == true)
        pPlayerPed->GetPedIntelligence()->SetTaskDuckSecondary(0);
}

void CTaskSimplePlayerOnFoot::PlayerControlDucked(CPlayerPed *pPlayerPed)
{
    CTaskSimpleDuck *pDuckTask = (CTaskSimpleDuck *)pPlayerPed->GetPedIntelligence()->GetTaskSecondaryDuck();
    if (pDuckTask == NULL)
        return;

    CPad *pPad = pPlayerPed->GetPadFromPlayer();
    float moveBlendRatio;
    CVector2D vec2dStickVector(pPad->GetPedWalkLeftRight() / 128.0f, pPad->GetPedWalkUpDown() / 128.0f);
    if (pPlayerPed->m_pAttachToEntity)
        moveBlendRatio = 0.0f;
    else
    {
        moveBlendRatio = vec2dStickVector.Magnitude();
        if (moveBlendRatio > 1.0f)
            moveBlendRatio = 1.0f;
    }

    if (pDuckTask->GetIsFinished() || pDuckTask->GetIsAborting())
        return;

    if (pPad->DuckJustDown(pPlayerPed) || pPad->JumpJustDown() ||
        pPad->ExitVehicleJustDown(false, NULL, true, CVector(0.0f, 0.0f, 0.0f)) == true ||
        !CTaskSimpleDuck::CanPedDuck(pPlayerPed))
    {
        pPlayerPed->GetPedIntelligence()->ClearTaskDuckSecondary();
        if (pPlayerPed->GetPedIntelligence()->GetTaskUseGun() &&
            !pPlayerPed->GetPedIntelligence()->GetTaskUseGun()->GetWeaponInfo()->IsWeaponFlagSet(WEAPONINFO_AIMWITHARM))
        {
            if (moveBlendRatio > 0.5f)
            {
                CAnimBlendAssociation *pAnim = CAnimManager::BlendAnimation((RpClump *)pPlayerPed->m_pRwObject,
                                                                            ANIM_STD_PED, ANIM_STD_WEAPON_FWD, 4.0f);
                pAnim->SetFlag(ASSOC_RUNNING);
                pPlayerPed->GetPlayerData()->m_moveBlendRatio = 1.0f;
                CVector2D vecTempGunMove(1.0f, 0.0f);
                pPlayerPed->GetPedIntelligence()->GetTaskUseGun()->ControlGunMove(&vecTempGunMove);
            }
        }
        else
        {
            const float TEST_PLAYER_BLEND_RUN_FROM_DUCK_SPEED = 1.5f;
            if (pPad->GetSprint(0) == true && moveBlendRatio > 0.5f)
            {
                CAnimBlendAssociation *pAnim = CAnimManager::BlendAnimation(
                    (RpClump *)pPlayerPed->m_pRwObject, pPlayerPed->m_motionAnimGroup, ANIM_STD_RUN, 4.0f);
                pAnim->SetFlag(ASSOC_RUNNING);
                pPlayerPed->GetPlayerData()->m_moveBlendRatio = TEST_PLAYER_BLEND_RUN_FROM_DUCK_SPEED;
                pPlayerPed->m_eMoveStateAnim = PEDMOVE_RUN;
                pPlayerPed->SetMoveState(PEDMOVE_RUN);
            }
            else if (moveBlendRatio > 0.5f)
            {
                CAnimBlendAssociation *pAnim = CAnimManager::BlendAnimation(
                    (RpClump *)pPlayerPed->m_pRwObject, pPlayerPed->m_motionAnimGroup, ANIM_STD_WALK, 4.0f);
                pAnim->SetFlag(ASSOC_RUNNING);
                pPlayerPed->GetPlayerData()->m_moveBlendRatio = TEST_PLAYER_BLEND_RUN_FROM_DUCK_SPEED;
                pPlayerPed->m_eMoveStateAnim = PEDMOVE_WALK;
                pPlayerPed->SetMoveState(PEDMOVE_WALK);
            }
        }
    }
    else if ((pPlayerPed->GetWeaponLockOnTarget() || pPad->GetTarget(false) ||
              pPlayerPed->GetPlayerData()->m_bFreeAiming || pPad->GetSprint(0) == true) &&
             !pPlayerPed->GetWeapon()->IsTypeMelee())
    {
        if (CGameLogic::IsPlayerUse2PlayerControls(pPlayerPed) == true)
        {
            float fStickAngle =
                CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -vec2dStickVector.x, vec2dStickVector.y) -
                TheCamera.Orientation;
            fStickAngle = CGeneral::LimitRadianAngle(fStickAngle);
            CVector vecDesiredDirection(-CMaths::Sin(fStickAngle), CMaths::Cos(fStickAngle), 0.0f);
            if (!CGameLogic::IsPlayerAllowedToGoInThisDirection(pPlayerPed, vecDesiredDirection, 0.0f))
                moveBlendRatio = 0.0f;
            vec2dStickVector.x = moveBlendRatio * DotProduct(vecDesiredDirection, pPlayerPed->GetMatrix().GetRight());
            vec2dStickVector.y =
                -(moveBlendRatio * DotProduct(vecDesiredDirection, pPlayerPed->GetMatrix().GetForward()));
            if (pPlayerPed->GetWeaponLockOnTarget())
            {
                CVector vecToTarget = pPlayerPed->GetWeaponLockOnTarget()->GetPosition() - pPlayerPed->GetPosition();
                pPlayerPed->m_fDesiredHeading = CMaths::ATan2(-vecToTarget.x, vecToTarget.y);
            }
            else
                pPlayerPed->m_fDesiredHeading = fStickAngle;
        }
        pDuckTask->ControlDuckMove(vec2dStickVector);
        pPlayerPed->GetPlayerData()->m_moveBlendRatio = 0.0f;
    }
    else
    {
        if (moveBlendRatio > 0.0f)
        {
            float fStickAngle =
                CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -vec2dStickVector.x, vec2dStickVector.y) -
                TheCamera.Orientation;
            fStickAngle = CGeneral::LimitRadianAngle(fStickAngle);
            pPlayerPed->m_fDesiredHeading = fStickAngle;
            if (!CGameLogic::IsPlayerAllowedToGoInThisDirection(
                    pPlayerPed, CVector(-CMaths::Sin(fStickAngle), CMaths::Cos(fStickAngle), 0.0f), 0.0f))
                moveBlendRatio = 0.0f;
        }
        pPlayerPed->GetPlayerData()->m_moveBlendRatio = moveBlendRatio;
        pDuckTask->ControlDuckMove(CVector2D(0.0f, -moveBlendRatio));
    }
}

bool CTaskSimplePlayerOnFoot::ProcessPed(CPed *pPed)
{
    CPlayerPed *pPlayerPed = (CPlayerPed *)pPed;
    if (pPlayerPed->GetPadFromPlayer())
    {
        bool bWasMoving = pPlayerPed->GetMoveState() >= PEDMOVE_WALK;
        if (pPlayerPed->GetWeapon()->GetWeaponType() == WEAPONTYPE_CHAINSAW &&
            pPlayerPed->GetPedIntelligence()->GetTaskFighting())
            bWasMoving = pPlayerPed->GetMoveState() >= PEDMOVE_WALK ||
                         pPlayerPed->GetPedIntelligence()->GetTaskFighting()->GetCurrentMove() == 4;

        pPlayerPed->SetMoveState(PEDMOVE_STILL);

        if (pPlayerPed->m_nPedFlags.bIsDucking)
            PlayerControlDucked(pPlayerPed);
        else if (pPlayerPed->GetPedIntelligence()->GetTaskFighting() && !bWasMoving)
            PlayerControlFighter(pPlayerPed);
        else if (pPlayerPed->GetPedIntelligence()->GetTaskUseGun() &&
                 pPlayerPed->GetPedIntelligence()->GetTaskUseGun()->GetWeaponInfo() &&
                 !pPlayerPed->GetPedIntelligence()->GetTaskUseGun()->GetWeaponInfo()->IsWeaponFlagSet(
                     WEAPONINFO_AIMWITHARM))
            PlayerControlZeldaWeapon(pPlayerPed);
        else
            PlayerControlZelda(pPlayerPed, false);

        ProcessPlayerWeapon(pPlayerPed);
    }
    m_nLastFrameProcessed = CTimer::m_FrameCounter;
    return false;
}

float CTaskSimpleSwim::SWIM_BREAST_FORCE = 0.1f;
float CTaskSimpleSwim::SWIM_CRAWL_FORCE = 0.3f;
float CTaskSimpleSwim::SWIM_STOP_TIME = 15.0f;
float CTaskSimpleSwim::SWIM_DIVE_UNDER_ANGLE = -35.0f;
float CTaskSimpleSwim::SWIM_CRAWL_THRESHOLD = 5.0f;
float CTaskSimpleSwim::SWIM_CRAWL_TAPADD = 4.0f;
float CTaskSimpleSwim::SWIM_CRAWL_HOLDSUB = 0.7f;
float CTaskSimpleSwim::SWIM_CRAWL_RELEASESUB = 0.2f;
float CTaskSimpleSwim::SWIM_UWATER_THRESHOLD = 1.0f;
float CTaskSimpleSwim::SWIM_UWATER_TAPADD = 4.0f;
float CTaskSimpleSwim::SWIM_UWATER_HOLDSUB = 0.5f;
float CTaskSimpleSwim::SWIM_UWATER_RELEASESUB = 0.5f;

CTaskSimpleSwim::CTaskSimpleSwim(const CVector *pTargetPos, CPed *pTargetPed)
    : CTaskSimple(),
      m_bAddedIdleAnim(false),
      m_bAnimsReferenced(false),
      m_nSwimState(SWIM_IDLE),
      m_fControlSpeed(-1.0f),
      m_vecTargetPos(0.0f, 0.0f, 0.0f),
      m_pTargetPed(pTargetPed),
      m_fDiveAngle(0.0f),
      m_fRollAngle(0.0f),
      m_fPitchTorso(0.0f),
      m_fRollTorso(0.0f),
      m_fDiveSurfaceSpeed(0.0f),
      m_nLastParticleTime(0),
      m_pClimbEnt(NULL),
      m_fStopTimer(0.0f),
      m_nSwimTimer(0)
{
    m_nSwimAnim = ANIM_STD_NUM;
    if (pTargetPos)
        m_vecTargetPos = *pTargetPos;
    if (m_pTargetPed)
        m_pTargetPed->RegisterReference((CEntity **)&m_pTargetPed);
    m_pFxSys = NULL;
    m_playedDiveSplash = false;
    fDistanceOffset = 0.0f;
}

CTaskSimpleSwim::~CTaskSimpleSwim()
{
    if (m_bAnimsReferenced)
    {
        int blockIndex = CAnimManager::GetAnimBlendAssoc(ANIM_SWIM_PED)->GetAnimBlock() - CAnimManager::ms_aAnimBlocks;
        CAnimManager::RemoveAnimBlockRef(blockIndex);
    }
    if (m_pClimbEnt)
        m_pClimbEnt->CleanUpOldReference(&m_pClimbEnt);
    if (m_pTargetPed)
        m_pTargetPed->CleanUpOldReference((CEntity **)&m_pTargetPed);
}

bool CTaskSimpleSwim::MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
{
    if (iPriority == ABORT_PRIORITY_IMMEDIATE)
    {
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, pPed->m_motionAnimGroup, ANIM_STD_IDLE, 1000.0f);
        pPed->SetMoveState(PEDMOVE_STILL);
        pPed->m_eMoveStateAnim = PEDMOVE_STILL;
        if (m_nSwimAnim != ANIM_STD_NUM)
        {
            CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_nSwimAnim);
            if (pAnim)
                pAnim->SetBlendDelta(-1000.0f);
        }
        pPed->RestoreHeadingRate();
    }
    else if (pEvent)
    {
        if (pEvent->GetEventPriority() > 70 ||
            (pEvent->GetEventType() == CEventTypes::EVENT_DAMAGE && ((CEventDamage *)pEvent)->HasKilledPed() &&
             ((CEventDamage *)pEvent)->m_bWitnessedFirstHand))
        {
            DestroyFxSystem();
            return true;
        }
        return false;
    }
    else
        return false;
    DestroyFxSystem();
    return true;
}

bool CTaskSimpleSwim::ProcessPed(CPed *pPed)
{
    if (m_pClimbEnt)
    {
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, pPed->m_motionAnimGroup, ANIM_STD_IDLE, 8.0f);
        pPed->SetMoveState(PEDMOVE_STILL);
        pPed->m_eMoveStateAnim = PEDMOVE_STILL;
        DestroyFxSystem();
        return true;
    }

    if (m_fStopTimer > SWIM_STOP_TIME || pPed->m_nPedFlags.bInVehicle)
    {
        CAnimBlendAssociation *pAnim = NULL;
        if (m_nSwimAnim != ANIM_STD_NUM)
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, m_nSwimAnim);
        pPed->m_eMoveStateAnim = PEDMOVE_STILL;
        pPed->SetMoveState(PEDMOVE_STILL);
        AnimationId nAddAnimId = ANIM_STD_IDLE;
        if (pAnim)
        {
            if (pAnim->GetAnimId() == ANIM_STD_CLIMB_GRAB)
                pAnim->SetFlag(ASSOC_FADEOUTWHENDONE);
            else
                pAnim->SetBlendDelta(-4.0f);

            if (m_nSwimAnim == ANIM_SWIM_BREAST)
            {
                pPed->m_eMoveStateAnim = PEDMOVE_WALK;
                pPed->SetMoveState(PEDMOVE_WALK);
                nAddAnimId = ANIM_STD_WALK;
            }
            else if (m_nSwimAnim == ANIM_SWIM_CRAWL)
            {
                pPed->m_eMoveStateAnim = PEDMOVE_RUN;
                pPed->SetMoveState(PEDMOVE_RUN);
                nAddAnimId = ANIM_STD_RUN;
            }
        }
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, pPed->m_motionAnimGroup, nAddAnimId, 4.0f);
        pPed->RestoreHeadingRate();
        DestroyFxSystem();
        return true;
    }

    pPed->m_nPedFlags.bIsInTheAir = false;

    if (pPed->IsPlayer() == true)
    {
        if (m_nSwimTimer && m_nSwimState != SWIM_UNDERWATER)
        {
            ProcessControlAI(pPed);
            if (m_nSwimTimer > CTimer::GetTimeElapsedInMilliseconds())
                m_nSwimTimer -= CTimer::GetTimeElapsedInMilliseconds();
            else
                m_nSwimTimer = 0;
            pPed->GetPlayerData()->m_moveBlendRatio = (m_vecTargetPos - pPed->GetPosition()).Magnitude2D();
            if (pPed->GetPlayerData()->m_moveBlendRatio < 0.5f)
            {
                pPed->GetPlayerData()->m_moveBlendRatio = 0.0f;
                CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, pPed->m_motionAnimGroup, ANIM_STD_IDLE,
                                             4.0f);
                pPed->RestoreHeadingRate();
                DestroyFxSystem();
                return true;
            }
            if (pPed->GetPlayerData()->m_moveBlendRatio > 1.0f)
                pPed->GetPlayerData()->m_moveBlendRatio = 1.0f;
        }
        else
        {
            ProcessControlInput((CPlayerPed *)pPed);
            m_nSwimTimer = 0;
        }

        bool bUnderWater = false;
        float fUseBreathRate = 1.0f;
        if (m_nSwimState == SWIM_UNDERWATER)
        {
            bUnderWater = true;
            CAnimBlendAssociation *pAnim =
                RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_SWIM_UWATER);
            if (pAnim)
                fUseBreathRate = 1.0f + pAnim->GetSpeed() * pAnim->GetBlendAmount();
        }
        ((CPlayerPed *)pPed)->HandlePlayerBreath(bUnderWater, fUseBreathRate);

        if (m_bAddedIdleAnim && m_nSwimState != SWIM_UNDERWATER &&
            pPed->GetPlayerData()->m_fBreath < CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER) * 0.5f)
            pPed->Say(356, 0, 1.0f, 0, 0, 0);

        pPed->SetMoveState(PEDMOVE_NONE);
    }
    else
    {
        ProcessControlAI(pPed);
        if (m_nSwimState == SWIM_UNDERWATER)
        {
            CPedDamageResponseCalculator damageResponseCalculator(NULL, CTimer::GetTimeStep(), WEAPONTYPE_DROWNING,
                                                                  PED_SPHERE_CHEST, false);
            CEventDamage event(NULL, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_DROWNING, PED_SPHERE_CHEST, 0, false,
                               pPed->m_nPedFlags.bInVehicle);
            if (event.AffectsPed(pPed) == true)
                damageResponseCalculator.ComputeDamageResponse(pPed, event.GetDamageResponseData(), true);
            else
                event.GetDamageResponseData().SetDamageCalculated();
            pPed->GetPedIntelligence()->AddEvent(event, false);
        }
    }

    ProcessSwimAnims(pPed);
    ProcessSwimmingResistance(pPed);
    ProcessEffects(pPed);
    return false;
}

void CTaskSimpleSwim::ProcessControlAI(CPed *pPed)
{
    m_nSwimState = SWIM_IDLE;
    if (m_pTargetPed)
    {
        CVector vecDirn = m_pTargetPed->GetPosition() - pPed->GetPosition();
        vecDirn.Normalise();
        if (fDistanceOffset == 0.0f)
            fDistanceOffset = (CGeneral::GetRandomNumber() & 3) * 0.5f + 1.5f;
        m_vecTargetPos = m_pTargetPed->GetPosition() - fDistanceOffset * vecDirn;
    }

    bool bFollowingPlayer = false;
    if (m_vecTargetPos.x != 0.0f || m_vecTargetPos.y != 0.0f || m_vecTargetPos.z != 0.0f)
    {
        pPed->m_fDesiredHeading =
            CMaths::ATan2(-(m_vecTargetPos.x - pPed->GetPosition().x), m_vecTargetPos.y - pPed->GetPosition().y);
        float fTargetRange = pPed->IsPlayer() ? 0.5f : 1.0f;
        if ((m_vecTargetPos - pPed->GetPosition()).Magnitude2D() > fTargetRange)
        {
            m_nSwimState = SWIM_BREAST;
            if (m_pTargetPed && CPedGroups::GetPedsGroup(pPed) &&
                CPedGroups::GetPedsGroup(pPed)->GetGroupMembership()->GetLeader() == m_pTargetPed)
            {
                if (m_pTargetPed->GetPedIntelligence()->GetTaskSwim() &&
                    m_pTargetPed->GetPedIntelligence()->GetTaskSwim()->m_nSwimState == SWIM_CRAWL &&
                    (m_vecTargetPos - pPed->GetPosition()).Magnitude2D() > 5.0f)
                    m_nSwimState = SWIM_CRAWL;
                bFollowingPlayer = true;
            }
            else if (m_fControlSpeed > 1.0f && (m_vecTargetPos - pPed->GetPosition()).Magnitude2D() > 2.0f)
                m_nSwimState = SWIM_CRAWL;
        }
    }

    if (m_pTargetPed && m_pTargetPed->m_nPedFlags.bIsStanding && !m_pTargetPed->m_nPhysicalFlags.bIsInWater)
    {
        if (((CTimer::m_FrameCounter + pPed->RandomSeed + 124) & 127) == 0 &&
            CTaskSimpleClimb::TestForClimb(pPed, m_vecEdge, m_fEdgeHeading, m_nEdgeSurfaceType, true))
            m_nSwimState = SWIM_JUMP;
    }
    else if (pPed->m_nPedFlags.bCanClimbOntoBoat && !m_pTargetPed->m_nPhysicalFlags.bIsInWater &&
             (m_vecTargetPos - pPed->GetPosition()).Magnitude2D() < 1.0f)
    {
        if (((CTimer::m_FrameCounter + pPed->RandomSeed + 124) & 127) == 0 &&
            CTaskSimpleClimb::TestForClimb(pPed, m_vecEdge, m_fEdgeHeading, m_nEdgeSurfaceType, true))
            m_nSwimState = SWIM_JUMP;
    }

    m_fPitchTorso = 0.0f;
    m_fRollTorso = 0.0f;
    if (!bFollowingPlayer && !pPed->IsPlayer() && m_fControlSpeed < 0.0f)
    {
        const float SWIM_AI_PED_MOVESPEED_MULT = 0.5f;
        pPed->m_extractedVelocity.x *= SWIM_AI_PED_MOVESPEED_MULT;
        pPed->m_extractedVelocity.y *= SWIM_AI_PED_MOVESPEED_MULT;
    }
}

void CTaskSimpleSwim::ApplyRollAndPitch(CPed *pPed)
{
    LimbOrientation torso;
    torso.yaw = m_fRollTorso;
    torso.pitch = m_fPitchTorso;
    pPed->m_ik.RotateTorso(pPed->m_aPedFrames[1], torso, false);

    CMatrix bodyMat(pPed->GetRwMatrix(), false);
    CMatrix rotMat;
    rotMat.SetTranslate(0.0f, 0.0f, 0.0f);
    rotMat.RotateY(m_fRollAngle);
    rotMat.RotateX(m_fDiveAngle);
    bodyMat *= rotMat;
    bodyMat.UpdateRW();
    pPed->UpdateRwFrame();
}

inline void CTaskSimpleSwim::CreateFxSystem(CPed *pPed, RwMatrix *pMat)
{
    CVector offset(0.0f, 0.0f, 0.0f);
    m_pFxSys = g_fxMan.CreateFxSystem("water_ripples", &offset, pMat, false);
    if (m_pFxSys)
    {
        m_pFxSys->CopyParentMatrix();
        m_pFxSys->Play();
    }
}

inline void CTaskSimpleSwim::DestroyFxSystem()
{
    if (m_pFxSys)
    {
        m_pFxSys->Kill();
        m_pFxSys = NULL;
    }
}
