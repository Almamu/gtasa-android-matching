// Draft of Code/Peds/Ped.cpp (chunk #154). Not drafted yet: PositionPedOutOfCollision, ProcessBuoyancy, ProcessControl,
// ProcessEntityCollision, the static particleProduceFootSplash/particleProduceFootDust (inlined only), DoFootLanded,
// PlayFootSteps and PreRenderAfterTest.
// Drafted but not matching: the constructor (CAEWeaponAudioEntity's inlined constructor stores m_bMiniGunSpinActive
// alone and merges the next two bytes; ours merges the first two, whatever the order of its statements),
// SetMoveAnimSpeed and SetMoveAnim (the original folds a clamp of the slope into per-case constants; the clamp's form
// isn't found), CalculateNewVelocity, UpdatePosition, PositionAnyPedOutOfCollision, Render (bRenderWeapon isn't kept
// as a 0/1 value), GiveWeapon (register allocation), OurPedCanSeeThisEntity (the two line-of-sight calls merge now;
// the result is `eor r0, #1` where the original selects 1 over a 0 it shares with the early `return false`),
// IsPointerValid (same code, but the original places the `return false` block right after the range check),
// AddWeaponModel ("molotov_flame" goes into its own literal pool: another, undrafted function of the unit must use
// it too), SpecialEntityCalcCollisionSteps (the unarmed branch's float-to-int conversion is shared with the player
// branches' in ours; the original converts in each). Several others (ClearWeapons, PreRender, TakeOffGoggles,
// GiveDelayedWeapon, ReplaceWeaponWhenExitingVehicle, SetCurrentWeapon(int), ...) only differ in branches to
// functions of this unit, which line up once the whole unit is laid out as the original.
#include "Ped.h"
#include "PedGroup.h"
#include "PedIntelligence.h"
#include "PlayerPed.h"
#include "PedType.h"
#include "pedplacement.h"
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
#include "../Core/SurfaceTable.h"
#include "../Core/player.h"
#include "../Core/World.h"
#include "../FrontEnd/Radar.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/Object.h"
#include "../Objects/ObjectData.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/specialfx.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../RwStuff/handy.h"
#include "../Event/Events.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskJumpFall.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskCarUtils.h"
#include "../Task/cover.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Bmx.h"
#include "../Vehicles/handlingMgr.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/WeaponInfo.h"

// unconfirmed: none of these names is in the DWARF; the values are the ones the original uses (as in PedIK.cpp)
enum
{
    BONE_R_HAND = 24,
};

enum
{
    PEDIK_SLOPE_PITCH = 8,
};

int32 CPed::nCloseBlockedLosWaitTime = 1500;
int32 CPed::nFarBlockedLosWaitTime = 3000;
uint16 CPed::m_sGunFlashBlendStart = 10000;
uint16 CPed::m_sGunFlashBlendOutRate = 10;

static CVector vecVehicleSeatPosOffset(0.0f, 0.0f, -0.5f);
static CColPoint aTempPedColPts[32];

CVector vecTestTemp(-1.0f, -1.0f, -1.0f);

float fTempBikeY = 0.7f;
float fTempBikeZ = 0.65f;

CVector aStdBonePosisions[303] = {
    CVector(0.0f, 0.0f, 0.0f),   CVector(0.0f, 0.0f, 0.0f),   CVector(0.0f, 0.0f, 0.0f),   CVector(0.0f, 0.0f, 0.4f),
    CVector(0.0f, 0.0f, 0.6f),   CVector(0.0f, 0.0f, 0.7f),   CVector(0.0f, 0.0f, 0.8f),   CVector(0.0f, 0.0f, 0.8f),
    CVector(0.0f, 0.0f, 0.7f),   CVector(0.1f, 0.0f, 0.6f),   CVector(0.2f, 0.0f, 0.6f),   CVector(0.2f, 0.0f, 0.4f),
    CVector(0.2f, 0.0f, 0.0f),   CVector(0.2f, 0.0f, 0.0f),   CVector(0.2f, 0.0f, 0.0f),   CVector(-0.1f, 0.0f, 0.6f),
    CVector(-0.2f, 0.0f, 0.6f),  CVector(-0.2f, 0.0f, 0.4f),  CVector(-0.2f, 0.0f, 0.0f),  CVector(-0.2f, 0.0f, 0.0f),
    CVector(-0.2f, 0.0f, 0.0f),  CVector(-0.1f, 0.0f, -0.3f), CVector(-0.1f, 0.0f, -0.5f), CVector(-0.1f, 0.0f, -0.9f),
    CVector(-0.1f, 0.0f, -0.9f), CVector(0.1f, 0.0f, -0.3f),  CVector(0.1f, 0.0f, -0.5f),  CVector(0.1f, 0.0f, -0.9f),
    CVector(0.1f, 0.0f, -0.9f),  CVector(0.0f, 0.0f, 0.2f),   CVector(0.1f, 0.0f, 0.5f),   CVector(-0.1f, 0.0f, 0.5f),
};

CPed::CPed(uint32 pedType)
    : m_extractedVelocity(0.0f, 0.0f),
      m_acquaintances(),
      m_ik(this),
      m_nHealth(100.0f),
      m_nMaxHealth(100.0f),
      m_nArmour(0.0f),
      m_nPedType(pedType)
{
    SetTypePed();
    m_nPhysicalFlags.bPedPhysics = true;
    SetUsesCollisionRecords(true);

    CharCreatedBy = RANDOM_CHAR;
    m_pMyVehicle = NULL;
    m_nAntiSpazTimer = 0;
    m_nUnconsciousTimer = m_nLookTimer = m_nAttackTimer = m_nTimeOfDeath = 0;
    m_vecCurrentVelocity = CVector2D(0.0f, 0.0f);
    m_fCurrentHeading = 0.0f;
    m_fHeadingChangeRate = 15.0f;
    m_fHeadingChangeRateAccel = 0.1f;
    m_fDesiredHeading = 0.0f;
    m_pGroundPhysical = NULL;
    m_vecGroundOffset = CVector(0.0f, 0.0f, 0.0f);
    m_vecGroundNormal = CVector(0.0f, 0.0f, 1.0f);
    m_nShootRate = 40;
    m_pAccident = NULL;
    m_pNOCollisionVehicle = NULL;
    m_nPedState = PED_IDLE;
    m_eMoveState = PEDMOVE_STILL;
    m_eMoveStateAnim = PEDMOVE_NONE;
    m_pFire = NULL;
    FireDamageMultiplier = 1.0f;
    m_pEntLockOnTarget = NULL;
    m_pEntMagnetizeTarget = NULL;
    m_pEntLookEntity = NULL;
    m_fLookHeading = 0.0f;
    m_pEntityStandingOn = NULL;
    m_fHitHeadHeight = 99999.99f;
    m_fMass = 70.0f;
    m_fTurnMass = 100.0f;
    m_fAirResistance = 0.4f / m_fMass;
    m_fElasticity = 0.05f;
    m_nLimbRemoveIndex = -1;

    m_nPedFlags.bIsStanding = false;
    m_nPedFlags.bWasStanding = false;
    m_nPedFlags.bIsLooking = false;
    m_nPedFlags.bIsRestoringLook = false;
    m_nPedFlags.bIsAimingGun = false;
    m_nPedFlags.bIsRestoringGun = false;
    m_nPedFlags.bCanPointGunAtTarget = false;
    m_nPedFlags.bIsTalking = false;
    m_nPedFlags.bInVehicle = false;
    m_nPedFlags.bIsInTheAir = false;
    m_nPedFlags.bIsLanding = false;
    m_nPedFlags.bHitSomethingLastFrame = false;
    m_nPedFlags.bIsNearCar = false;
    m_nPedFlags.bRenderPedInCar = true;
    m_nPedFlags.bUpdateAnimHeading = false;
    m_nPedFlags.bRemoveHead = false;
    m_nPedFlags.bFiringWeapon = false;
    m_nPedFlags.bHasACamera = (CGeneral::GetRandomNumber() & 3) == 0;
    m_nPedFlags.bPedIsBleeding = false;
    m_nPedFlags.bStopAndShoot = false;
    m_nPedFlags.bIsPedDieAnimPlaying = false;
    m_nPedFlags.bStayInSamePlace = false;
    m_nPedFlags.bKindaStayInSamePlace = false;
    m_nPedFlags.bBeingChasedByPolice = false;
    m_nPedFlags.bNotAllowedToDuck = false;
    m_nPedFlags.bCrouchWhenShooting = false;
    m_nPedFlags.bIsDucking = false;
    m_nPedFlags.bGetUpAnimStarted = false;
    m_nPedFlags.bDoBloodyFootprints = false;
    m_nPedFlags.bDontDragMeOutCar = false;
    m_nPedFlags.bStillOnValidPoly = false;
    m_nPedFlags.bAllowMedicsToReviveMe = true;
    m_nPedFlags.bResetWalkAnims = false;
    m_nPedFlags.bOnBoat = false;
    m_nPedFlags.bBusJacked = false;
    m_nPedFlags.bFadeOut = false;
    m_nPedFlags.bKnockedUpIntoAir = false;
    m_nPedFlags.bHitSteepSlope = false;
    m_nPedFlags.bCullExtraFarAway = false;
    m_nPedFlags.bTryingToReachDryLand = false;
    m_nPedFlags.bCollidedWithMyVehicle = false;
    m_nPedFlags.bRichFromMugging = false;
    m_nPedFlags.bChrisCriminal = false;
    m_nPedFlags.bShakeFist = false;
    m_nPedFlags.bNoCriticalHits = false;
    m_nPedFlags.bHasAlreadyBeenRecorded = false;
    m_nPedFlags.bUpdateMatricesRequired = false;
    m_nPedFlags.bFleeWhenStanding = false;
    m_nPedFlags.bMiamiViceCop = false;
    m_nPedFlags.bMoneyHasBeenGivenByScript = false;
    m_nPedFlags.bHasBeenPhotographed = false;
    m_nPedFlags.bIsDrowning = false;
    m_nPedFlags.bDrownsInWater = true;
    m_nPedFlags.bHeadStuckInCollision = false;
    m_nPedFlags.bDeadPedInFrontOfCar = false;
    m_nPedFlags.bStayInCarOnJack = false;
    m_nPedFlags.bDontFight = false;
    m_nPedFlags.bDoomAim = true;
    m_nPedFlags.bCanBeShotInVehicle = true;
    m_nPedFlags.bPushedAlongByCar = false;
    m_nPedFlags.bNeverEverTargetThisPed = false;
    m_nPedFlags.bThisPedIsATargetPriority = false;
    m_nPedFlags.bCrouchWhenScared = false;
    m_nPedFlags.bKnockedOffBike = false;
    m_nPedFlags.bDonePositionOutOfCollision = false;
    m_nPedFlags.bDontRender = false;
    m_nPedFlags.bHasBeenAddedToPopulation = false;
    m_nPedFlags.bHasJustLeftCar = false;
    m_nPedFlags.bIsInDisguise = false;
    m_nPedFlags.bDoesntListenToPlayerGroupCommands = false;
    m_nPedFlags.bIsBeingArrested = false;
    m_nPedFlags.bHasJustSoughtCover = false;
    m_nPedFlags.bKilledByStealth = false;
    m_nPedFlags.bDoesntDropWeaponsWhenDead = false;
    m_nPedFlags.bCalledPreRender = false;
    m_nPedFlags.bBloodPuddleCreated = false;
    m_nPedFlags.bPartOfAttackWave = false;
    m_nPedFlags.bClearRadarBlipOnDeath = false;
    m_nPedFlags.bNeverLeavesGroup = false;
    m_nPedFlags.bTestForBlockedPositions = false;
    m_nPedFlags.bRightArmBlocked = false;
    m_nPedFlags.bLeftArmBlocked = false;
    m_nPedFlags.bDuckRightArmBlocked = false;
    m_nPedFlags.bMidriffBlockedForJump = false;
    m_nPedFlags.bFallenDown = false;
    m_nPedFlags.bUseAttractorInstantly = false;
    m_nPedFlags.bDontAcceptIKLookAts = false;
    m_nPedFlags.bHasAScriptBrain = false;
    m_nPedFlags.bWaitingForScriptBrainToLoad = false;
    m_nPedFlags.bHasGroupDriveTask = false;
    m_nPedFlags.bCanExitCar = true;
    m_nPedFlags.CantBeKnockedOffBike = 0;
    m_nPedFlags.bIsCached = false;
    m_nPedFlags.bPushOtherPeds = false;
    m_nPedFlags.bHasBulletProofVest = false;
    m_nPedFlags.bUsingMobilePhone = false;
    m_nPedFlags.bUpperBodyDamageAnimsOnly = false;
    m_nPedFlags.bStuckUnderCar = false;
    m_nPedFlags.bKeepTasksAfterCleanUp = false;
    m_nPedFlags.bIgnoreHeightCheckOnGotoPointTask = false;
    m_nPedFlags.bForceDieInCar = false;
    m_nPedFlags.bCheckColAboveHead = false;
    m_nPedFlags.bIgnoreWeaponRange = false;
    m_nPedFlags.bDruggedUp = false;
    m_nPedFlags.bWantedByPolice = false;
    m_nPedFlags.bSignalAfterKill = true;
    m_nPedFlags.bCanClimbOntoBoat = false;
    m_nPedFlags.bPedHitWallLastFrame = false;
    m_nPedFlags.bIgnoreHeightDifferenceFollowingNodes = false;
    m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask = false;
    m_nPedFlags.bGetOutUpsideDownCar = true;
    m_nPedFlags.bJustGotOffTrain = false;
    m_nPedFlags.bDeathPickupsPersist = false;
    m_nPedFlags.bTestForShotInVehicle = false;

    m_PedWeaponAudioEntity.Initialise(this);
    m_PedAudioEntity.Initialise(this);

    m_acquaintances = CPedType::GetPedTypeAcquaintances(GetPedType());

    m_nCurrentWeapon = 0;
    m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
    m_eDelayedWeapon = WEAPONTYPE_UNIDENTIFIED;

    for (int loop = 0; loop < 13; loop++)
    {
        m_WeaponSlots[loop].m_eWeaponType = WEAPONTYPE_UNARMED;
        m_WeaponSlots[loop].m_eState = WEAPONSTATE_READY;
        m_WeaponSlots[loop].m_nAmmoInClip = 0;
        m_WeaponSlots[loop].m_nAmmoTotal = 0;
        m_WeaponSlots[loop].m_nTimer = 0;
    }

    m_nWeaponSkill = WEAPONSKILL_STD;
    m_nExtraMeleeCombo = 4;
    m_nExtraMeleeComboFlags = 0;

    GiveWeapon(WEAPONTYPE_UNARMED, 0, false);

    SetShootingAccuracy(60);

    LastDamagedWeaponType = -1;
    pLastDamageEntity = NULL;
    LastDamagedTime = 0;
    m_pAttachToEntity = NULL;
    m_nOriginalWeaponAmmo = 0;

    m_storedCollPoly.bValidPolyStored = false;
    m_distTravelledSinceLastHeightCheck = 0.0f;

    WeaponModelInHand = -1;
    m_MoneyCarried = 0;

    BleedingFrames = 0;

    DontUseSmallerRemovalRange = 0;

    m_pMyAccidentVehicle = NULL;

    m_pWeaponClump = NULL;
    m_pWeaponFlashFrame = NULL;
    m_pGogglesClump = NULL;
    m_pbGogglesEffect = NULL;
    m_nGunFlashBlendAmount = 0;
    m_nGunFlashBlendOutRate = 0;
    m_nGunFlashBlendAmount2 = 0;
    m_nGunFlashBlendOutRate2 = 0;

    m_pCoverPoint = NULL;
    m_pLastEntryExit = NULL;

    LastTalkSfx = -1;

    m_pPedIntelligence = new CPedIntelligence(this);
    m_pPlayerData = NULL;

    if (!IsPlayer())
        GetPedIntelligence()->AddTaskSecondaryFacialComplex(new CTaskComplexFacial);

    GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(0, true, false, 8.0f), false);
    m_wobble = 0.0f;

    fRemoveRangeMultiplier = 1.0f;
    StreamedScriptBrainToLoad = -1;

    CPopulation::UpdatePedCount(this, false);

    m_nPedFlags.bHasBeenRendered = false;
    m_nPedFlags.bIsDyingStuck = false;

    if (CCheat::IsCheatActive(CCheat::EVERYBODYATTACKSPLAYER_CHEAT) && !IsPlayer())
    {
        m_acquaintances.SetAsAcquaintance(ACQUAINTANCE_TYPE_PED_HATE, CPedType::GetPedFlag(PEDTYPE_PLAYER1));
        CEventAcquaintancePedHate event(FindPlayerPed(-1));
        event.SetResponseTaskType(CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT);
        GetPedIntelligence()->AddEvent(event, false);
    }
}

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

    if (!CanUseTorsoWhenLooking())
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
    else if (CharCreatedBy != MISSION_CHAR)  // the line table: the stats' decision maker (line 696) before -1 (700)
        GetPedIntelligence()->SetPedDecisionMakerType(m_pPedStats->m_iDefaultDecisionMaker);
    else
        GetPedIntelligence()->SetPedDecisionMakerType(-1);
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

bool CPed::PositionAnyPedOutOfCollision()
{
    CVector vecPosition, vecOldPosition, vecDiff;
    CVector vecBestPosition(0.0f, 0.0f, 0.0f), vecBestPositionCar(0.0f, 0.0f, 0.0f);
    int fBestDistance = 999, fBestDistanceCar = 999;
    float fAmount, fDistance;
    bool bFound = false;
    bool bFoundCar = false;
    int nSteps;
    CEntity *pCar;

    vecPosition.y = GetPosition().y;
    vecPosition.y += -3.5f;
    vecPosition.z = GetPosition().z;

    for (int y = 0; y < 15; y++)
    {
        vecPosition.x = GetPosition().x + -3.5f;

        for (int x = 0; x < 15; x++)
        {
            CPedPlacement::FindZCoorForPed(&vecPosition);

            if (!CWorld::TestSphereAgainstWorld(vecPosition, 0.6f, this, true, false, false, true, false, false))
            {
                fDistance = (vecPosition - GetPosition()).MagnitudeSqr();
                pCar = CWorld::TestSphereAgainstWorld(vecPosition, 0.6f, this, false, true, false, false, false, false);
                if (pCar)
                {
                    if (fDistance < fBestDistanceCar)
                    {
                        bFoundCar = true;
                        fBestDistanceCar = fDistance;
                        vecBestPositionCar = vecPosition;
                    }
                }
                else if (fDistance < fBestDistance)
                {
                    fBestDistance = fDistance;
                    vecBestPosition = vecPosition;
                    bFound = true;
                }
            }

            vecPosition.x += 0.5f;
        }

        vecPosition.y += 0.5f;
    }

    if (!bFound && !bFoundCar)
        return false;

    if (bFound)
    {
        SetPosition(vecBestPosition);
    }
    else
    {
        CVector bBoxVMax = pCar->GetColModel().GetBoundBox().m_vecMax;
        vecBestPositionCar.z += bBoxVMax.z;
        SetPosition(vecBestPositionCar);
    }

    return true;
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
            return !CWorld::ProcessLineOfSight(vecMyPos, vecTargetPos, colPoint, pHitEntity, true, false, false, true,
                                               false, false, false, true);
        }
        else
        {
            return !CWorld::ProcessLineOfSight(vecMyPos, vecTargetPos, colPoint, pHitEntity, true, false, false, false,
                                               false, false, false, false);
        }
    }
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

void CPed::SetMoveAnim()
{
    CAnimBlendAssociation *pAnim = NULL;

    if (m_nPedState == PED_DIE || m_nPedState == PED_DEAD)
        return;

    if (m_nPedFlags.bIsDucking || m_pAttachToEntity)
        return;

    if (m_eMoveStateAnim == m_eMoveState)
    {
        if (m_eMoveState >= PEDMOVE_WALK && (m_ik.GetSlopeAngle() > 0.01f || m_ik.GetSlopeAngle() < -0.01f))
        {
            AnimationId nAnim = ANIM_STD_WALK;
            if (m_eMoveState == PEDMOVE_SPRINT)
                nAnim = ANIM_STD_RUNFAST;
            else if (m_eMoveState == PEDMOVE_RUN)
                nAnim = ANIM_STD_RUN;

            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)m_pRwObject, nAnim);
            if (pAnim && !m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask)
                SetMoveAnimSpeed(pAnim);
        }
        return;
    }

    if (m_eMoveState == PEDMOVE_NONE)
    {
        m_eMoveStateAnim = PEDMOVE_NONE;
        return;
    }

    AssocGroupId MotionAnimGroup = m_motionAnimGroup;

    m_eMoveStateAnim = m_eMoveState;

    if (m_eMoveState == PEDMOVE_WALK || m_eMoveState == PEDMOVE_RUN || m_eMoveState == PEDMOVE_SPRINT)
    {
        CAnimBlendAssociation *pTempAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)m_pRwObject, 0x10);
        while (pTempAnim)
        {
            if (!pTempAnim->IsFlagSet(0x408))
            {
                pTempAnim->SetFlag(4);
                pTempAnim->SetBlendDelta(-2.0f);
            }
            pTempAnim = RpAnimBlendGetNextAssociation(pTempAnim, 0x10);
        }

        ClearAimFlag();
        ClearLookFlag();
    }

    switch (m_eMoveState)
    {
    case PEDMOVE_STILL:
        pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, MotionAnimGroup, ANIM_STD_IDLE, 4.0f);
        break;
    case PEDMOVE_TURN_L:
        pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, ANIM_STD_PED, ANIM_STD_TURN_L, 16.0f);
        break;
    case PEDMOVE_TURN_R:
        pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, ANIM_STD_PED, ANIM_STD_TURN_R, 16.0f);
        break;
    case PEDMOVE_WALK:
        pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, MotionAnimGroup, ANIM_STD_WALK, 1.0f);
        break;
    case PEDMOVE_RUN:
        if (m_nPedState == PED_FLEE_ENTITY)
            pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, MotionAnimGroup, ANIM_STD_RUN, 3.0f);
        else
            pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, MotionAnimGroup, ANIM_STD_RUN, 1.0f);
        break;
    case PEDMOVE_SPRINT:
        if (CPedGroups::IsInPlayersGroup(this) == true &&
            CPedGroups::GetPedsGroup(this)->GetGroupMembership()->GetLeader() &&
            CPedGroups::GetPedsGroup(this)->GetGroupMembership()->GetLeader()->GetMoveState() >= PEDMOVE_RUN)
            pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, ANIM_PLAYER_PED, ANIM_STD_RUNFAST, 1.0f);
        else
            pAnim = CAnimManager::BlendAnimation((RpClump *)m_pRwObject, MotionAnimGroup, ANIM_STD_RUNFAST, 1.0f);
        break;
    default:
        break;
    }

    if (pAnim && !m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask)
        SetMoveAnimSpeed(pAnim);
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

void CPed::CalculateNewVelocity()
{
    if (IsPedInControl())
    {
        float fBestHeading, fHeadingDiff;
        float fMaxHeadingChange;
        bool bReverseDir;

        fMaxHeadingChange = CTimer::GetTimeStep() * (m_fHeadingChangeRate * PI / 180.0f);

        m_fCurrentHeading = CGeneral::LimitRadianAngle(m_fCurrentHeading);
        fBestHeading = CGeneral::LimitRadianAngle(m_fDesiredHeading);

        if (m_fCurrentHeading + PI < fBestHeading)
            fBestHeading -= TWOPI;
        else if (m_fCurrentHeading - PI > fBestHeading)
            fBestHeading += TWOPI;

        fHeadingDiff = fBestHeading - m_fCurrentHeading;

        if (IsPlayer())
            m_fHeadingChangeRateAccel = 1.0f;
        else if (fHeadingDiff >= 0.0f && m_fHeadingChangeRateAccel < 0.0f)
            m_fHeadingChangeRateAccel = 0.1f;
        else if (fHeadingDiff < 0.0f && m_fHeadingChangeRateAccel > 0.0f)
            m_fHeadingChangeRateAccel = -0.1f;

        bool bTurningAFAP;
        if (fHeadingDiff > fMaxHeadingChange * CMaths::Abs(m_fHeadingChangeRateAccel))
        {
            m_fCurrentHeading += fMaxHeadingChange * CMaths::Abs(m_fHeadingChangeRateAccel);
            m_fHeadingChangeRateAccel = CMaths::Min(m_fHeadingChangeRateAccel + 0.1f * CTimer::GetTimeStep(), 1.0f);
            bTurningAFAP = true;
        }
        else if (fHeadingDiff < -fMaxHeadingChange * CMaths::Abs(m_fHeadingChangeRateAccel))
        {
            m_fCurrentHeading -= fMaxHeadingChange * CMaths::Abs(m_fHeadingChangeRateAccel);
            m_fHeadingChangeRateAccel = CMaths::Max(m_fHeadingChangeRateAccel - 0.1f * CTimer::GetTimeStep(), -1.0f);
            bTurningAFAP = true;
        }
        else if (CMaths::Abs(fHeadingDiff) > 0.1f * fMaxHeadingChange && !IsPlayer())
        {
            m_fCurrentHeading += fHeadingDiff * 0.5f;
            m_fHeadingChangeRateAccel *= 0.5f;
            bTurningAFAP = false;
        }
        else
        {
            m_fCurrentHeading += fHeadingDiff;
            m_fHeadingChangeRateAccel = CMaths::Max(CMaths::Abs(fHeadingDiff) / fMaxHeadingChange, 0.1f);
            bTurningAFAP = false;
        }

        if ((GetMoveState() == PEDMOVE_NONE || GetMoveState() == PEDMOVE_STILL) && bTurningAFAP == true &&
            !IsPlayer() && !GetPedIntelligence()->GetTaskUseGun() && !GetPedIntelligence()->GetTaskFighting())
        {
            if (fHeadingDiff > 0.0f)
                SetMoveState(PEDMOVE_TURN_L);
            else
                SetMoveState(PEDMOVE_TURN_R);
        }
        else if (GetMoveState() == PEDMOVE_TURN_L || GetMoveState() == PEDMOVE_TURN_R)
        {
            SetMoveState(PEDMOVE_STILL);
        }

        m_ik.SetBodyRollAngle(0.0f);
    }

    float fGroundNormalFwd = DotProduct(m_vecGroundNormal, GetMatrix().GetForward());
    float fGroundNormalRight = DotProduct(m_vecGroundNormal, GetMatrix().GetRight());

    if (m_ik.IsFlagSet(PEDIK_SLOPE_PITCH))
    {
        float fRate;

        if (GetPedState() == PED_DIE || m_nPedFlags.bFallenDown ||
            (GetMoveState() >= PEDMOVE_WALK && !g_surfaceInfos.IsStairs(m_LastMaterialToHaveBeenStandingOn) &&
             !m_nPedFlags.bPedHitWallLastFrame))
        {
            if (GetPedState() == PED_DIE || m_nPedFlags.bFallenDown)
                m_ik.SetSlopeRollAngle(CMaths::ASin(CMaths::Clamp(fGroundNormalRight, -1.0f, 1.0f)));
            else
                m_ik.SetSlopeRollAngle(0.0f);

            {
                float fAngle = CMaths::ASin(CMaths::Clamp(fGroundNormalFwd, -1.0f, 1.0f));
                m_ik.SetSlopeAngle(fAngle * 0.25f + m_ik.GetSlopeAngle() * 0.75f);
            }
        }
        else if (m_ik.GetSlopeAngle() != 0.0f || m_ik.GetSlopeRollAngle() != 0.0f)
        {
            fRate = CMaths::Pow(0.9f, CTimer::GetTimeStep());

            if (CMaths::Abs(m_ik.GetSlopeAngle()) > 0.01f)
                m_ik.SetSlopeAngle(fRate * m_ik.GetSlopeAngle());
            else
                m_ik.SetSlopeAngle(0.0f);

            if (CMaths::Abs(m_ik.GetSlopeRollAngle()) > 0.02f)
                m_ik.SetSlopeRollAngle(fRate * m_ik.GetSlopeRollAngle());
            else
                m_ik.SetSlopeRollAngle(0.0f);
        }
    }
    else if (GetMoveState() >= PEDMOVE_WALK && !IsPlayer())
    {
        if (CMaths::Abs(m_ik.GetSlopeRollAngle()) > 0.02f)
        {
            float fRate = CMaths::Pow(0.9f, CTimer::GetTimeStep());
            m_ik.SetSlopeRollAngle(m_ik.GetSlopeRollAngle() * fRate);
        }
        else
        {
            m_ik.SetSlopeRollAngle(0.0f);
        }
    }

    fGroundNormalFwd = CMaths::Sqrt(CMaths::Max(1.0f - fGroundNormalFwd * fGroundNormalFwd, 0.0f));
    fGroundNormalRight = CMaths::Sqrt(CMaths::Max(1.0f - fGroundNormalRight * fGroundNormalRight, 0.0f));

    m_vecCurrentVelocity = CVector2D(0.0f, 0.0f);
    m_vecCurrentVelocity += fGroundNormalFwd * m_extractedVelocity.y * GetMatrix().GetForward();
    m_vecCurrentVelocity += fGroundNormalRight * m_extractedVelocity.x * GetMatrix().GetRight();

    if (CTimer::GetTimeStep() < 0.01f && !CTimer::bSlowMotionActive)
        m_vecCurrentVelocity *= 0.01f;
    else
        m_vecCurrentVelocity /= CTimer::GetTimeStep();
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

        if (fStickY == 0.0f)
        {
            if (fStickX > 0.0f)
                GetPlayerData()->m_fFPSMoveHeading = -HALFPI;
            else if (fStickX < 0.0f)
                GetPlayerData()->m_fFPSMoveHeading = HALFPI;
        }
        else
        {
            GetPlayerData()->m_fFPSMoveHeading = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -fStickX, fStickY);
        }

        return CGeneral::LimitRadianAngle(GetPlayerData()->m_fFPSMoveHeading + CurrentHeading);
    }

    return 0.0f;
}

void CPed::UpdatePosition()
{
    CVector2D vecChange;

    if (!GetIsStanding())
    {
        if (GetPedIntelligence()->GetTaskSwim() || GetPedIntelligence()->GetTaskJetPack() ||
            (GetPedIntelligence()->GetTaskPrimary() &&
             GetPedIntelligence()->GetTaskPrimary()->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_SWAT_ROPE))
        {
            SetHeading(m_fCurrentHeading);
        }
        return;
    }

    if (m_pAttachToEntity)
        return;

    SetHeading(m_fCurrentHeading);

    if (m_pGroundPhysical)
    {
        CVector vecGroundVelocity;

        if (!IsPlayer() && m_pGroundPhysical->GetIsTypeVehicle() &&
            ((CVehicle *)m_pGroundPhysical)->GetBaseVehicleType() == VEHICLE_TYPE_BOAT)
        {
            CVector vecBoatOffset = GetPosition();
            vecBoatOffset.z += -1.0f;
            vecBoatOffset -= m_pGroundPhysical->GetPosition();

            vecGroundVelocity =
                m_pGroundPhysical->m_vecMoveSpeed + CrossProduct(m_pGroundPhysical->m_vecTurnSpeed, vecBoatOffset);
            vecGroundVelocity -=
                CTimer::GetTimeStep() * (vecBoatOffset * m_pGroundPhysical->m_vecTurnSpeed.MagnitudeSqr());

            m_vecMoveSpeed.z = vecGroundVelocity.z;
        }
        else
        {
            vecGroundVelocity = m_pGroundPhysical->GetSpeed(m_vecGroundOffset);
        }

        vecChange.x = vecGroundVelocity.x + m_vecCurrentVelocity.x - m_vecMoveSpeed.x;
        vecChange.y = vecGroundVelocity.y + m_vecCurrentVelocity.y - m_vecMoveSpeed.y;

        m_fCurrentHeading += m_pGroundPhysical->m_vecTurnSpeed.z * CTimer::GetTimeStep();
        m_fDesiredHeading += m_pGroundPhysical->m_vecTurnSpeed.z * CTimer::GetTimeStep();
    }
    else if (g_surfaceInfos.IsSteepSlope(m_LastMaterialToHaveBeenStandingOn) &&
             (m_vecGroundNormal.x != 0.0f || m_vecGroundNormal.y != 0.0f))
    {
        CVector2D vecPush(m_vecGroundNormal.x, m_vecGroundNormal.y);
        vecPush.Normalise();

        m_vecMoveSpeed.x = 0.0f;
        m_vecMoveSpeed.y = 0.0f;
        m_vecMoveSpeed.z = -0.001f;

        vecChange.x = vecPush.x * 0.02f + m_vecCurrentVelocity.x;
        vecChange.y = vecPush.y * 0.02f + m_vecCurrentVelocity.y;

        float fStopMove = DotProduct(vecChange, vecPush);
        if (fStopMove < 0.0f)
        {
            vecChange.x -= fStopMove * vecPush.x;
            vecChange.y -= fStopMove * vecPush.y;
        }
    }
    else
    {
        vecChange.x = m_vecCurrentVelocity.x - m_vecMoveSpeed.x;
        vecChange.y = m_vecCurrentVelocity.y - m_vecMoveSpeed.y;
    }

    float fChangeMagnitude;
    float fMaxChangeMagnitude;

    if (m_pGroundPhysical && !m_pGroundPhysical->m_pAttachToEntity &&
        !(m_pGroundPhysical->m_nPhysicalFlags.bInfiniteMass && !m_pGroundPhysical->m_nPhysicalFlags.bInfiniteMassFixed))
    {
        fChangeMagnitude = vecChange.Magnitude();
        fMaxChangeMagnitude = 0.01f * CTimer::GetTimeStep();

        if (m_pGroundPhysical->GetIsTypeVehicle())
        {
            if (m_nPedState == PED_DIE)
            {
                fMaxChangeMagnitude = 0.002f * CTimer::GetTimeStep();
            }
            else if (((CVehicle *)m_pGroundPhysical)->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
            {
                if (((CVehicle *)m_pGroundPhysical)->GetBaseVehicleType() == VEHICLE_TYPE_BIKE &&
                    m_pGroundPhysical->m_vecMoveSpeed.MagnitudeSqr() > 0.04f)
                    fMaxChangeMagnitude = 0.0002f * CTimer::GetTimeStep();
                else
                    fMaxChangeMagnitude = fChangeMagnitude;
            }
        }

        if (fChangeMagnitude > fMaxChangeMagnitude)
            vecChange *= fMaxChangeMagnitude / fChangeMagnitude;
    }
    else if (m_nPedFlags.bFallenDown && !m_pGroundPhysical)
    {
        fChangeMagnitude = vecChange.Magnitude();
        fMaxChangeMagnitude = 0.01f * CTimer::GetTimeStep();

        if (fChangeMagnitude > fMaxChangeMagnitude)
            vecChange *= fMaxChangeMagnitude / fChangeMagnitude;
    }

    m_vecMoveSpeed.x += vecChange.x;
    m_vecMoveSpeed.y += vecChange.y;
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

        if (pWeapon == GetWeapon())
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

        if (pWeapon == GetWeapon())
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

    if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED && m_nCurrentWeapon != 0)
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
        m_WeaponSlots[slot].m_nAmmoTotal = MIN(m_WeaponSlots[slot].m_nAmmoTotal, 99999);

        m_WeaponSlots[slot].m_nAmmoInClip = MIN(m_WeaponSlots[slot].m_nAmmoTotal, m_WeaponSlots[slot].m_nAmmoInClip);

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
    float fBikeSkill = 0.0f;
    if (GetPlayerData())
        fBikeSkill = CMaths::Min(CStats::GetStatValue(229) / 1000.0f, 1.0f);
    else if (CharCreatedBy == MISSION_CHAR)
        fBikeSkill = 1.0f;
    return fBikeSkill;
}

void CPed::ShoulderBoneRotation(RpClump *pClump)
{
    RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump(pClump);
    RwMatrix *pMatrix;
    int32 nBone;
    const int32 rotationOrder = 21;
    bool bPlayerShoulderRotation;
    float rx, ry, rz;
    RwMatrix *pMatrix2;

    nBone = RpHAnimIDGetIndex(pHierarchy, 302);
    pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];
    nBone = RpHAnimIDGetIndex(pHierarchy, 32);
    pMatrix2 = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];
    *pMatrix = *pMatrix2;

    CMatrix mat(pMatrix, false);

    nBone = RpHAnimIDGetIndex(pHierarchy, 31);
    pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];
    CMatrix pedMat(pMatrix, false);
    CMatrix invPedMat(Invert(pedMat));

    mat = invPedMat * mat;
    mat.ConvertToEulerAngles(rx, ry, rz, rotationOrder);

    rx *= 0.5f;

    mat.ConvertFromEulerAngles(rx, ry, rz, rotationOrder);
    mat = pedMat * mat;
    mat.UpdateRW();

    nBone = RpHAnimIDGetIndex(pHierarchy, 301);
    pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];
    nBone = RpHAnimIDGetIndex(pHierarchy, 22);
    pMatrix2 = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];
    *pMatrix = *pMatrix2;

    mat.Attach(pMatrix, false);

    nBone = RpHAnimIDGetIndex(pHierarchy, 21);
    pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];
    pedMat.Attach(pMatrix, false);
    invPedMat = Invert(pedMat);

    mat = invPedMat * mat;
    mat.ConvertToEulerAngles(rx, ry, rz, rotationOrder);

    rx *= 0.5f;

    mat.ConvertFromEulerAngles(rx, ry, rz, rotationOrder);
    mat = pedMat * mat;
    mat.UpdateRW();
}

void CPed::PreRender()
{
    if (!DoesRenderAndPreRenderThroughVehicle())
        PreRenderAfterTest();
}

void CPed::Render()
{
    if (CMirrors::TypeOfMirror == 3)
        return;

    UInt32 alphaTestRef = 1;
    if (IsPlayer())
    {
        RwRenderStateGet(rwRENDERSTATEALPHATESTFUNCTIONREF, &alphaTestRef);
        RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)1);
    }

    if (m_nPedFlags.bDontRender)
        return;

    if (!m_nFlags.bIsVisible && (!CMirrors::bRenderingReflection || CMirrors::TypeOfMirror == 2))
        return;

    if (m_nPedFlags.bInVehicle && m_pMyVehicle &&
        !GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) &&
        !GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_CAR_SLOW_BE_DRAGGED_OUT_AND_STAND_UP))
    {
        if (!m_nPedFlags.bRenderPedInCar)
            return;

        if (m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE &&
            m_pMyVehicle->GetVehicleType() != VEHICLE_TYPE_QUADBIKE && !IsPlayer())
        {
            float distToCameraSqr = (TheCamera.GetPosition() - GetPosition()).MagnitudeSqr();
            if (m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BOAT)
            {
                if (distToCameraSqr > (40.0f * GetDriverViewMult() * TheCamera.LODDistMultiplier) *
                                          (40.0f * GetDriverViewMult() * TheCamera.LODDistMultiplier))
                    return;
            }
            else if (distToCameraSqr > (25.0f * GetDriverViewMult() * TheCamera.LODDistMultiplier) *
                                           (25.0f * GetDriverViewMult() * TheCamera.LODDistMultiplier))
            {
                return;
            }
        }
    }

    if (CPostEffects::IsVisionFXActive() == true)
    {
        CPostEffects::InfraredVisionStoreAndSetLightsForHeatObjects(this);
        CPostEffects::NightVisionSetLights();
        CEntity::Render();
        CPostEffects::InfraredVisionRestoreLightsForHeatObjects();
    }
    else
    {
        CEntity::Render();
    }

    bool8 bRenderWeapon;
    if (GetPlayerData())
        bRenderWeapon = GetPlayerData()->m_bRenderWeapon;
    else
        bRenderWeapon = true;

    if (bRenderWeapon == true && m_pWeaponClump &&
        (!m_nPhysicalFlags.bIsInWater || !GetPedIntelligence()->GetTaskSwim()) &&
        !GetPedIntelligence()->GetTaskHold(false))
    {
        CVisibilityPlugins::AddWeaponPedForPC(this);

        if (m_nGunFlashBlendAmount > 0 || m_nGunFlashBlendAmount2 > 0)
            ResetGunFlashAlpha();
    }

    if (m_pGogglesClump)
    {
        RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)GetRwObject());

        RwMatrix *pNodeMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[RpHAnimIDGetIndex(pHierarchy, 5)];

        RwFrame *pGogglesFrame = RpClumpGetFrame(m_pGogglesClump);
        RwMatrix *pGogglesMatrix = RwFrameGetMatrix(pGogglesFrame);

        *pGogglesMatrix = *pNodeMatrix;

        CVector vec(0.0f, 0.084f, 0.0f);

        RwV3dTransformPoints((RwV3d *)&vec, (RwV3d *)&vec, 1, pGogglesMatrix);

        pGogglesMatrix->pos = *(RwV3d *)&vec;

        RwFrameUpdateObjects(pGogglesFrame);

        RpClumpRender(m_pGogglesClump);
    }

    if (GetPedIntelligence()->GetTaskJetPack())
        GetPedIntelligence()->GetTaskJetPack()->RenderJetPack(this);

    m_nPedFlags.bHasBeenRendered = true;

    if (IsPlayer())
        RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)alphaTestRef);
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
            m_nPhysicalFlags.bSkipLineCol = true;
        }
        // 342: a model index (no model ids in the DWARF)
        else if (pObject->GetModelIndex() == 342 &&
                 pObject->GetMatrix().GetTranslate().z < GetMatrix().GetTranslate().z)
        {
            bSkipCol = true;
            m_nPhysicalFlags.bSkipLineCol = true;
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
        m_nPhysicalFlags.bSkipLineCol = true;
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

    // the line table's columns: `if(m_pAttachToEntity!=NULL || !GetPlayerData() && ...`, then
    // `m_vecMoveSpeed.Magnitude()*CTimer::GetTimeStep()` (the speed's x load is then hoisted above the player test)
    if (m_pAttachToEntity != NULL ||
        !GetPlayerData() && m_vecMoveSpeed.MagnitudeSqr() * CTimer::GetTimeStep() * CTimer::GetTimeStep() < 0.3f * 0.3f)
        return 1;

    {
        float fStepDist = m_vecMoveSpeed.Magnitude() * CTimer::GetTimeStep();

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
    // two flushes (merged; the line table has the task test on its own line, 19 lines below the player test, at
    // depth 2): the player test isn't folded into a pedtype range check
    if (IsPlayer())
    {
        GetPedIntelligence()->FlushImmediately(true);
    }
    else
    {
        if (GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR))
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

void CPed::SetPedPositionInCar()
{
    CVector vecLocalSeatPosition;
    CVector vecFinalPosition;
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex());
    bool bFoundOldAnim;

    CMatrix Matrix(m_pMyVehicle->GetMatrix());
    CMatrix Matrix2;

    if (m_pMyVehicle->pDriver == this)
    {
        vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
        if (m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BOAT &&
            m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
            vecLocalSeatPosition.x = -vecLocalSeatPosition.x;

        if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BMX)
            vecLocalSeatPosition.z += CMaths::Abs(((CBmx *)m_pMyVehicle)->m_fControlJump) * -0.001f;
    }
    else if (m_pMyVehicle->pPassengers[0] == this)
    {
        if (m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ||
            m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_QUADBIKE)
            vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
        else
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
    }
    else if (m_pMyVehicle->pPassengers[1] == this)
    {
        vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
        vecLocalSeatPosition.x = -vecLocalSeatPosition.x;
    }
    else if (m_pMyVehicle->pPassengers[2] == this)
    {
        vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
    }
    else
    {
        vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
    }

    if (m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        ((CBike *)m_pMyVehicle)->CalculateLeanMatrix();
        Matrix = ((CBike *)m_pMyVehicle)->m_LeanMatrix;
    }
    // 532: a model index (no model ids in the DWARF); car node 1 (no names in the DWARF)
    else if (m_pMyVehicle->GetModelIndex() == 532)
    {
        float fChassisZPos;
        if (((CAutomobile *)m_pMyVehicle)->m_aCarNodes[1])
        {
            Matrix2.Attach(RwFrameGetMatrix(((CAutomobile *)m_pMyVehicle)->m_aCarNodes[1]), false);
            fChassisZPos = Matrix2.GetTranslate().z;
            Matrix2.Detach();
        }
        else
        {
            fChassisZPos = 0.0f;
        }

        Matrix2.SetTranslate(0.0f, 0.0f, -fChassisZPos);
        Matrix2.RotateY(((CAutomobile *)m_pMyVehicle)->GunOrientation);
        Matrix2.Translate(0.0f, 0.0f, fChassisZPos);
        Matrix *= Matrix2;
    }

    vecFinalPosition = Multiply3x3(Matrix, vecLocalSeatPosition);
    Matrix.GetTranslate().x += vecFinalPosition.x;
    Matrix.GetTranslate().y += vecFinalPosition.y;
    Matrix.GetTranslate().z += vecFinalPosition.z;
    Matrix2.SetUnity();

    if (m_pMyVehicle->pHandling->AnimGroup == 13)
    {
        if (m_pMyVehicle->pPassengers[1] == this)
        {
            m_fCurrentHeading = m_pMyVehicle->GetHeading() - HALFPI;
            Matrix2.SetTranslate(0.0f, 0.0f, 0.0f);
            Matrix2.RotateZ(-HALFPI);
            Matrix2.Translate(0.0f, 0.6f, 0.0f);
            Matrix *= Matrix2;
        }
        else if (m_pMyVehicle->pPassengers[2] == this)
        {
            m_fCurrentHeading = m_pMyVehicle->GetHeading() + HALFPI;
            Matrix2.SetTranslate(0.0f, 0.0f, 0.0f);
            Matrix2.RotateZ(HALFPI);
            Matrix *= Matrix2;
        }
        else
        {
            m_fCurrentHeading = m_pMyVehicle->GetHeading();
        }
    }
    else
    {
        m_fCurrentHeading = m_pMyVehicle->GetHeading();
    }

    m_fDesiredHeading = m_fCurrentHeading;
    SetMatrix(Matrix);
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

        SetPedState(PED_SNIPER_MODE);
    }
    else
    {
        GiveWeapon(nWeaponType, 30000, false);
        SetCurrentWeapon(nWeaponType);
    }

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

void CPed::PositionAttachedPed()
{
    if (m_pAttachToEntity)
    {
        CMatrix newMatrix, Matrix2;
        CVector vecAttachOffset;

        // 544: a model index (no model ids in the DWARF); 21: a car node (no names in the DWARF)
        if (m_pAttachToEntity->GetModelIndex() == 544 && ((CAutomobile *)m_pAttachToEntity)->m_aCarNodes[21] &&
            m_vecAttachOffset.z < -900.0f)
        {
            newMatrix.Attach(RwFrameGetLTM(((CAutomobile *)m_pAttachToEntity)->m_aCarNodes[21]), false);
            newMatrix.Detach();
            vecAttachOffset = m_vecAttachOffset;
            vecAttachOffset.z += 1000.0f;
        }
        else
        {
            newMatrix = m_pAttachToEntity->GetMatrix();
            vecAttachOffset = m_vecAttachOffset;
        }

        CVector vecFinalPosition = Multiply3x3(newMatrix, vecAttachOffset) + newMatrix.GetTranslate();
        newMatrix.tx = vecFinalPosition.x;
        newMatrix.ty = vecFinalPosition.y;
        newMatrix.tz = vecFinalPosition.z;

        float fEntHeading = CMaths::ATan2(-newMatrix.GetForward().x, newMatrix.GetForward().y);

        if (!IsPlayer())
        {
            float fAttachedHeading = fEntHeading;
            switch (m_nAttachLookDirn)
            {
            case 0:  // the line table leaves room for it (cases at 8904, 8907, 8910); it orders the literal pool
                break;
            case 1:
                fAttachedHeading += HALFPI;
                break;
            case 2:
                fAttachedHeading += PI;
                break;
            case 3:
                fAttachedHeading += -HALFPI;
                break;
            }

            fAttachedHeading = CGeneral::LimitRadianAngle(fAttachedHeading);
            m_fCurrentHeading = CGeneral::LimitRadianAngle(m_fCurrentHeading);

            float fHeadingDiff = m_fCurrentHeading - fAttachedHeading;

            if (fHeadingDiff > PI)
                fHeadingDiff -= TWOPI;
            else if (fHeadingDiff < -PI)
                fHeadingDiff += TWOPI;

            if (fHeadingDiff > m_fAttachHeadingLimit)
                m_fCurrentHeading = fAttachedHeading + m_fAttachHeadingLimit;
            else if (fHeadingDiff < -m_fAttachHeadingLimit)
                m_fCurrentHeading = fAttachedHeading - m_fAttachHeadingLimit;

            m_fCurrentHeading = CGeneral::LimitRadianAngle(m_fCurrentHeading);
        }

        Matrix2.SetRotateZ(m_fCurrentHeading - fEntHeading);
        newMatrix *= Matrix2;

        SetMatrix(newMatrix);

        if (m_pAttachToEntity->GetIsTypeVehicle() || m_pAttachToEntity->GetIsTypeObject())
        {
            m_vecMoveSpeed = ((CPhysical *)m_pAttachToEntity)->m_vecMoveSpeed;
            m_vecTurnSpeed = ((CPhysical *)m_pAttachToEntity)->m_vecTurnSpeed;
        }

        SetIsStanding(true);
        m_pGroundPhysical = NULL;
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

    vecPedFeet = CVector((RwMatrixGetPos(pMatLeftFoot)->x + RwMatrixGetPos(pMatRightFoot)->x) * 0.5f,
                         (RwMatrixGetPos(pMatLeftFoot)->y + RwMatrixGetPos(pMatRightFoot)->y) * 0.5f,
                         (RwMatrixGetPos(pMatLeftFoot)->z + RwMatrixGetPos(pMatRightFoot)->z) * 0.5f);

    if (bOffset)
    {
        // FAKEMATCH (#706): the DWARF declares vecOffsetHead/vecOffsetFeet (lines 9488-9489) before tempVectorHead/
        // tempVectorFeet (9491-9492); declared in that order, the two pairs swap stack slots
        CVector tempVectorHead(0.0f, 0.0f, 0.0f);
        CVector tempVectorFeet(0.0f, 0.0f, 0.0f);
        CVector vecOffsetHead(0.5f, 0.0f, 0.2f);
        CVector vecOffsetFeet(-0.5f, 0.0f, -0.2f);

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
