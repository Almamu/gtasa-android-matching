// Work in progress: 36 of 49 drafted functions match (counting C1/C2 copies). Left:
// - CPlayerInfo::Process (7428 bytes, line 240-1186): not drafted. Its locals and inlined calls are in the DWARF
//   (tools/locals.py _ZN11CPlayerInfo7ProcessEi); it owns the .data statics bPlayerHasMoved/bPlayerIsNearCarNodes
//   and the guarded OldCoors.
// - CPlayerCrossHair::Render: 1004 bytes against 1016; same structure (including the read of OldTime[2][...], past
//   the array's end), register allocation and the colour selects differ.
// - FindObjectToSteal: 588 against 608 (the sector loop's addressing). WorkOutEnergyFromHunger: same size, the
//   muscle/health blocks are laid out the other way round. Clear, the two constructors and SetInitialState: store
//   order and merging of the zeroed members. FindPlayerSpeed/FindPlayerEntity: the vehicle-or-ped select's operand
//   order. IsPlayerRemotePlane: 4 bytes long (the ped null test). FindPlayerCentreOfWorldForMap: same size,
//   scheduling.
// Without Process the unit's .text order differs from the piece's anyway (functions are placed at first reference).
#include "player.h"
#include <string.h>
#include "Camera.h"
#include "Clock.h"
#include "Fire.h"
#include "Game.h"
#include "General.h"
#include "Pad.h"
#include "Stats.h"
#include "Timer.h"
#include "Wanted.h"
#include "World.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/AEPoliceScannerAudioEntity.h"
#include "../Control/carctrl.h"
#include "../Control/cheat.h"
#include "../Control/darkel.h"
#include "../Control/entryexits.h"
#include "../Control/gamelogic.h"
#include "../Control/gangwars.h"
#include "../Control/remote.h"
#include "../FrontEnd/HID.h"
#include "../FrontEnd/hud.h"
#include "../FrontEnd/menusystem.h"
#include "../Objects/Object.h"
#include "../Peds/PedGeometryAnalyser.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/PlayerSkin.h"
#include "../Renderer/Streaming.h"
#include "../Task/TaskCarUtils.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/cranes.h"
#include "../Weapons/ProjectileInfo.h"
#include "../Weapons/explosion.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Renderer/Draw.h"
#include "../Renderer/Coronas.h"
#include "../Renderer/Sprite.h"
#include "../skeleton/skeleton.h"
#include "../Weapons/Weapon.h"

void CamShakeNoPos(CCamera *pCamera, float fStrength);

static CRGBA COLMISSIONMARKER(255, 0, 0, 255);
static CRGBA COLMISSIONARROW(255, 255, 0, 255);
static CRGBA COLMISSIONTUBE(255, 0, 0, 100);
static CRGBA COLMISSIONTORUS(255, 0, 0, 255);

CPlayerInfo::CPlayerInfo()
{
    m_pSkinTexture = NULL;
    m_bParachuteReferenced = false;
    m_nRequireParachuteTimer = 0;
}

void CPlayerInfo::Clear()
{
    pPed = NULL;
    pRemoteVehicle = NULL;
    if (pSpecCar)
    {
        pSpecCar->m_nPhysicalFlags.bUsingSpecialColModel = false;
        pSpecCar = NULL;
    }

    Score = 0;
    DisplayScore = 0;
    CollectablesPickedUp = 0;
    TotalNumCollectables = 3;
    PlayerState = 0;
    CarDensityForCurrentZone = 0;
    RoadDensityAroundPlayer = 1.0f;
    bAfterRemoteVehicleExplosion = false;
    bCreateRemoteVehicleExplosion = false;
    bFadeAfterRemoteVehicleExplosion = false;

    bTaxiTimerScore = false;
    m_bTryingToExitCar = false;
    TaxiTimer = 0;
    vehicle_time_counter = CTimer::GetTimeInMilliseconds();

    LastTimeEnergyLost = 0;
    LastTimeArmourLost = 0;
    LastTimeBigGunFired = 0;
    TimesUpsideDownInARow = 0;
    TimesStuckInARow = 0;
    nCarTwoWheelCounter = 0;
    fCarTwoWheelDist = 0.0f;
    nCarLess3WheelCounter = 0;
    nBikeRearWheelCounter = 0;
    fBikeRearWheelDist = 0.0f;
    nBikeFrontWheelCounter = 0;
    fBikeFrontWheelDist = 0.0f;
    nTempBufferCounter = 0;
    nBestCarTwoWheelsTimeMs = 0;
    fBestCarTwoWheelsDistM = 0.0f;
    nBestBikeWheelieTimeMs = 0;
    fBestBikeWheelieDistM = 0.0f;
    nBestBikeStoppieTimeMs = 0;
    fBestBikeStoppieDistM = 0.0f;

    DoesNotGetTired = false;
    FastReload = false;
    FireProof = false;
    MaxHealth = 100;
    MaxArmour = 100;
    bGetOutOfJailFree = false;
    bFreeHealthCare = false;
    bCanDoDriveBy = true;

    TimeOfLastCarExplosionCaused = 0;
    ExplosionMultiplier = 0;
    HavocCaused = 0;

    // the player in focus's, not this one's
    CWorld::Players[CWorld::PlayerInFocus].TimeLastEaten = 0;

    CurrentChaseValue = 0.0f;

    m_nLastBustMessageNumber = 1;
    m_nBustedAudioStatus = 0;

    bGetOject = false;
    CrossHair.SwitchCrossHairOff();

    m_nRequireParachuteTimer = 0;
    if (m_bParachuteReferenced)
        StreamParachuteWeapon(false);
}

void CPlayerInfo::SetLastTargetVehicle(CVehicle *pTargetVehicle)
{
    if (pLastTargetVehicle)
        pLastTargetVehicle->CleanUpOldReference((CEntity **)&pLastTargetVehicle);
    pLastTargetVehicle = pTargetVehicle;
    if (pTargetVehicle)
        pTargetVehicle->RegisterReference((CEntity **)&pLastTargetVehicle);
}

bool CPlayerInfo::IsPlayerInRemoteMode()
{
    return pRemoteVehicle || bAfterRemoteVehicleExplosion;
}

void CPlayerInfo::FindClosestCarSectorList(CPtrList &list, CPed *pPed, float MinX, float MinY, float MaxX, float MaxY,
                                           float *pCloseness, CVehicle **ppClosestVehicle)
{
    float Distance;
    CPtrNode *pNode;

    for (pNode = list.GetHeadPtr(); pNode;)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode() && pEntity->GetUsesCollision() &&
            pEntity->GetIsTypeVehicle())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());

            if (pEntity->GetStatus() != STATUS_WRECKED && pEntity->GetStatus() != STATUS_WRECKED + 1)
            {
                if (pEntity->GetMatrix().GetUp().z > 0.3f ||
                    (pEntity->GetIsTypeVehicle() && ((CVehicle *)pEntity)->GetBaseVehicleType() == VEHICLE_TYPE_BIKE))
                {
                    CVector vecBoundCentre = pEntity->GetBoundCentre();

                    vecBoundCentre = pEntity->GetPosition();
                    vecBoundCentre.z = vecBoundCentre.z - ((CVehicle *)pEntity)->GetHeightAboveRoad() + 1.0f;

                    CVector vDiff;
                    vDiff.FromSubtract(pPed->GetPosition(), vecBoundCentre);

                    float fHeightDiff = DotProduct(vDiff, CVector(0.0f, 0.0f, 1.0f));

                    bool bIgnoreHeightCheck = false;
                    if (pEntity->GetModelIndex() == 577)
                    {
                        int iDoor = 0;
                        CVector vDoorPos;
                        if (CCarEnterExit::GetNearestCarDoor(*pPed, *(CVehicle *)pEntity, vDoorPos, iDoor) == true)
                        {
                            fHeightDiff = CMaths::Abs(pPed->GetPosition().z - vDoorPos.z);
                            if (fHeightDiff < 1.0f)
                                bIgnoreHeightCheck = true;
                        }
                    }

                    if (bIgnoreHeightCheck || CMaths::Abs(fHeightDiff) < 2.0f ||
                        (((CVehicle *)pEntity)->GetBaseVehicleType() == VEHICLE_TYPE_BOAT &&
                         ((vecBoundCentre.z < pPed->GetPosition().z &&
                           vecBoundCentre.z > pPed->GetPosition().z - 4.0f) ||
                          pPed->m_pEntityStandingOn == pEntity)))
                    {
                        if (((CVehicle *)pEntity)->m_nVehicleFlags.bConsideredByPlayer)
                        {
                            CVector vDiff;
                            vDiff.FromSubtract(pPed->GetPosition(), pEntity->GetPosition());
                            vDiff.z = 0.0f;
                            Distance = vDiff.Magnitude();

                            if (Distance > 10.0f &&
                                CPedGeometryAnalyser::LiesInsideBoundingBox(*pPed, pPed->GetPosition(), *pEntity))
                                Distance = 10.0f;

                            if (Distance <= 10.0f)
                            {
                                if (!CCranes::IsThisCarBeingCarriedByAnyCrane((CVehicle *)pEntity))
                                    EvaluateCarPosition(pEntity, pPed, Distance, pCloseness, ppClosestVehicle);
                            }
                        }
                    }
                }
            }
        }
    }
}

void CPlayerInfo::EvaluateCarPosition(CEntity *pEntity, CPed *pPed, float Distance, float *pCloseness,
                                      CVehicle **ppClosestVehicle)
{
    float PedOrientation, CarOrientation, AngleDiff, Closeness;

    PedOrientation = CGeneral::GetATanOfXY(pPed->GetMatrix().GetForward().x, pPed->GetMatrix().GetForward().y);
    CarOrientation = CGeneral::GetATanOfXY(pEntity->GetPosition().x - pPed->GetPosition().x,
                                           pEntity->GetPosition().y - pPed->GetPosition().y);
    AngleDiff = PedOrientation - CarOrientation;
    while (AngleDiff > PI)
        AngleDiff -= TWOPI;
    while (AngleDiff < -PI)
        AngleDiff += TWOPI;

    Closeness = (10.0f - Distance) * (1.0f - CMaths::Abs(AngleDiff) / TWOPI);

    if (Closeness >= *pCloseness)
    {
        int iDoor = 0;
        CVector vDoorPos;
        if (CCarEnterExit::GetNearestCarDoor(*pPed, *(CVehicle *)pEntity, vDoorPos, iDoor) == true)
        {
            *pCloseness = Closeness;
            *ppClosestVehicle = (CVehicle *)pEntity;
        }
    }
}

CObject *CPlayerInfo::FindObjectToSteal(CPed *pPed)
{
    CObject *pObject;
    CObject *pBestObject = NULL;
    float fBestValue = 1000.0f;

    CVector vecTargetPos;
    CVector vecTempOffset;

    vecTempOffset = 0.5f * pPed->GetMatrix().GetForward();
    vecTargetPos = vecTempOffset * 1.5f + pPed->GetPosition();

    float MinX = vecTargetPos.x - 1.5f;
    float MaxX = vecTargetPos.x + 1.5f;
    float MinY = vecTargetPos.y - 1.5f;
    float MaxY = vecTargetPos.y + 1.5f;

    Int32 nLeft = MAX((Int32)CMaths::Floor(MinX / 50.0f + 60.0f), 0);
    Int32 nBottom = MAX((Int32)CMaths::Floor(MinY / 50.0f + 60.0f), 0);
    Int32 nRight = MIN((Int32)CMaths::Floor(MaxX / 50.0f + 60.0f), 119);
    Int32 nTop = MIN((Int32)CMaths::Floor(MaxY / 50.0f + 60.0f), 119);

    CWorld::AdvanceCurrentScanCode();

    for (Int32 LoopY = nBottom; LoopY <= nTop; LoopY++)
    {
        for (Int32 LoopX = nLeft; LoopX <= nRight; LoopX++)
        {
            CPtrNode *pNode = CWorld::GetRepeatSector(LoopX, LoopY).GetOverlapObjectPtrList().GetHeadPtr();
            while (pNode)
            {
                pObject = (CObject *)pNode->GetPtr();
                pNode = pNode->GetNextPtr();

                if (pObject->m_nObjectFlags.bIsStealable && pObject->GetScanCode() != CWorld::GetCurrentScanCode() &&
                    (pObject->GetPosition() - vecTargetPos).MagnitudeSqr() < 1.5f * 1.5f)
                {
                    vecTempOffset = pObject->GetPosition() - vecTargetPos;
                    float fValue = DotProduct(vecTempOffset, pObject->GetMatrix().GetForward());
                    if (fValue < 0.0f)
                        fValue = 10.0f - fValue;
                    fValue = CMaths::Abs(DotProduct(vecTempOffset, pObject->GetMatrix().GetRight())) * 3.0f + fValue;

                    if (fValue < fBestValue)
                        pBestObject = pObject;
                }
            }
        }
    }
    return pBestObject;
}

CVector CPlayerInfo::GetSpeed()
{
    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        return pPed->m_pMyVehicle->m_vecMoveSpeed;
    return pPed->m_vecMoveSpeed;
}

CVector CPlayerInfo::GetPos()
{
    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        return pPed->m_pMyVehicle->GetPosition();
    return pPed->GetPosition();
}

CVector FindPlayerCoors(Int32 Player)
{
    if (Player < 0)
        Player = CWorld::PlayerInFocus;

    CPlayerPed *pPed = CWorld::Players[Player].pPed;
    if (pPed)
        return CWorld::Players[Player].GetPos();
    return CVector(0.0f, 0.0f, 0.0f);
}

const CVector &FindPlayerSpeed(Int32 Player)
{
    if (Player < 0)
        Player = CWorld::PlayerInFocus;

    CPlayerPed *pPed = CWorld::Players[Player].pPed;
    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        return pPed->m_pMyVehicle->m_vecMoveSpeed;
    return pPed->m_vecMoveSpeed;
}

CVehicle *FindPlayerVehicle(Int32 Player, bool bReturnRemoteVehicle)
{
    if (Player < 0)
        Player = CWorld::PlayerInFocus;

    CPlayerPed *pPed = CWorld::Players[Player].pPed;
    if (!pPed || !pPed->m_nPedFlags.bInVehicle)
        return NULL;

    if (bReturnRemoteVehicle == true && CWorld::Players[Player].pRemoteVehicle)
        return CWorld::Players[Player].pRemoteVehicle;
    return pPed->m_pMyVehicle;
}

bool IsPlayerRemotePlane()
{
    if (FindPlayerVehicle(-1, false) && CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle &&
        CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE)
        return true;
    return false;
}

CEntity *FindPlayerEntity(Int32 Player)
{
    if (Player < 0)
        Player = CWorld::PlayerInFocus;

    CPlayerPed *pPed = CWorld::Players[Player].pPed;
    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        return pPed->m_pMyVehicle;
    return pPed;
}

CVehicle *FindPlayerTrain(Int32 Player)
{
    if (FindPlayerVehicle(Player, false) &&
        FindPlayerVehicle(Player, false)->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        return FindPlayerVehicle(Player, false);
    return NULL;
}

CPlayerPed *FindPlayerPed(Int32 Player)
{
    if (CHID::GetInstanceIndex() == 1)
        return CWorld::Players[1].pPed;
    if (Player < 0)
        Player = CWorld::PlayerInFocus;
    return CWorld::Players[Player].pPed;
}

CWanted *FindPlayerWanted(Int32 Player)
{
    if (Player < 0)
        Player = CWorld::PlayerInFocus;
    return CWorld::Players[Player].PlayerPedData.m_Wanted;
}

const CVector &FindPlayerCentreOfWorld(Int32 Player)
{
    if (Player < 0)
        Player = CWorld::PlayerInFocus;

    if (CCarCtrl::bCarsGeneratedAroundCamera)
        return TheCamera.GetPosition();
    if (CWorld::Players[Player].pRemoteVehicle)
        return CWorld::Players[Player].pRemoteVehicle->GetPosition();
    if (FindPlayerVehicle(-1, false))
        return FindPlayerVehicle(-1, false)->GetPosition();
    return CWorld::Players[Player].pPed->GetPosition();
}

static CVector NullVec(0.0f, 0.0f, 0.0f);

const CVector &FindPlayerCentreOfWorld_NoSniperShift(Int32 Player)
{
    if (CCarCtrl::bCarsGeneratedAroundCamera)
        return TheCamera.GetPosition();
    if (CWorld::Players[Player].pRemoteVehicle)
        return CWorld::Players[Player].pRemoteVehicle->GetPosition();
    if (FindPlayerVehicle(Player, false))
        return FindPlayerVehicle(Player, false)->GetPosition();
    if (CWorld::Players[Player].pPed)
        return CWorld::Players[Player].pPed->GetPosition();
    return NullVec;
}

CVector FindPlayerCentreOfWorldForMap(Int32 Player)
{
    CVector vecPos(0.0f, 0.0f, 0.0f);
    if (FindPlayerPed(Player))
    {
        vecPos = FindPlayerCentreOfWorld(Player);
        CEntryExitManager::GetPositionRelativeToOutsideWorld(vecPos);
    }
    return vecPos;
}

float FindPlayerHeading(Int32 Player)
{
    if (CWorld::Players[Player].pRemoteVehicle)
        return CWorld::Players[Player].pRemoteVehicle->GetHeading();
    if (FindPlayerVehicle(Player, false))
        return FindPlayerVehicle(Player, false)->GetHeading();
    return CWorld::Players[Player].pPed->GetHeading();
}

float FindPlayerHeight()
{
    return CWorld::Players[CWorld::PlayerInFocus].pPed->GetPosition().z;
}

Bool8 CPlayerInfo::IsRestartingAfterDeath()
{
    return PlayerState == 1;
}

Bool8 CPlayerInfo::IsRestartingAfterArrest()
{
    return PlayerState == 2;
}

Bool8 CPlayerInfo::IsRestartingAfterMissionFailed()
{
    return PlayerState == 3;
}

void CPlayerInfo::KillPlayer()
{
    if (PlayerState != 0)
        return;

    PlayerState = 1;
    CDarkel::ResetOnPlayerDeath();
    CMessages::AddBigMessage(TheText.Get("DEAD"), 4000, 2);
    CStats::IncrementStat(135, 1.0f);
    CGangWars::EndGangWar(false);
}

void CPlayerInfo::ArrestPlayer()
{
    if (PlayerState != 0)
        return;

    PlayerState = 2;
    m_nBustedAudioStatus = 0;
    CDarkel::ResetOnPlayerDeath();
    CStats::IncrementStat(133, 1.0f);
    CGangWars::EndGangWar(false);
}

void CPlayerInfo::WorkOutEnergyFromHunger()
{
    if (CCheat::IsCheatActive(76))
        return;

    static bool message_displayed = false;
    static UInt8 lastGameClockHours = CClock::ms_nGameClockHours;
    static UInt8 time_start_muscle_dec = 0;

    if (CPad::GetPad(0)->DisablePlayerControls)
        return;
    if (CMenuSystem::NumMenusInUse() || TheCamera.m_WideScreenOn || CCutsceneMgr::IsCutsceneRunning())
        return;
    if (CGameLogic::IsCoopGameGoingOn() || pRemoteVehicle)
        return;
    if (!pPed || pPed->m_pAttachToEntity)
        return;

    if (CClock::ms_nGameClockHours != lastGameClockHours)
    {
        if (TimeLastEaten == 0)
            time_start_muscle_dec = 0;
        TimeLastEaten++;
    }

    if (TimeLastEaten > 48)
    {
        if (CClock::ms_nGameClockHours != lastGameClockHours)
        {
            pPed->Say(337, 0, 1.0f, false, false, false);
            CPad::GetPad(0)->StartShake(400, 110, 0);

            if (!message_displayed)
            {
                CHud::SetHelpMessage("NOTEAT", TheText.Get("NOTEAT"), true, false, true, 0);
                message_displayed = true;
            }
            else
            {
                bool bFatReduced = false;
                if (CStats::GetStatValue(21) > 0.0f)
                {
                    CStats::DecrementStat(21, 25.0f);
                    CStats::DisplayScriptStatUpdateMessage(false, 21, 25.0f);
                    if (!time_start_muscle_dec)
                        time_start_muscle_dec = TimeLastEaten + 24;
                    bFatReduced = true;
                }

                if (CStats::GetStatValue(23) > 0.0f &&
                    (time_start_muscle_dec == 0 || TimeLastEaten > time_start_muscle_dec))
                {
                    CStats::DecrementStat(23, 20.0f);
                    CStats::DisplayScriptStatUpdateMessage(false, 23, 25.0f);
                    bFatReduced = true;
                }
                if (!bFatReduced)
                    pPed->m_nHealth -= 1.6;
            }
        }
    }
    else
        message_displayed = false;

    if (CClock::ms_nGameClockHours != lastGameClockHours)
        lastGameClockHours = CClock::ms_nGameClockHours;
}

void CPlayerInfo::PlayerFailedCriticalMission()
{
    if (PlayerState != 0)
        return;

    PlayerState = 3;
    CGameLogic::GameState = 3;
    CGameLogic::TimeOfLastEvent = CTimer::GetTimeInMilliseconds();
    CDarkel::ResetOnPlayerDeath();
}

void CPlayerInfo::CancelPlayerEnteringCars(CVehicle *pSpecificCar)
{
}

void CPlayerInfo::MakePlayerSafe(bool bSafeState, float ExtinguishRange)
{
    CPad *pPad = pPed->GetPadFromPlayer();

    if (bSafeState == true)
    {
        PlayerPedData.m_Wanted->m_EverybodyBackOff = true;
        CWorld::StopAllLawEnforcersInTheirTracks();
        pPad->DisablePlayerControls |= 0x20;
        CPad::StopPadsShaking();

        pPed->m_nPhysicalFlags.bOnlyDamagedByPlayer = true;
        pPed->m_nPhysicalFlags.bNotDamagedByBullets = true;
        pPed->m_nPhysicalFlags.bNotDamagedByFlames = true;
        pPed->m_nPhysicalFlags.bIgnoresExplosions = true;
        pPed->m_nPhysicalFlags.bNotDamagedByCollisions = true;
        pPed->m_nPhysicalFlags.bNotDamagedByMelee = true;
        pPed->GetPlayerData()->bCanBeDamaged = false;

        pPed->ClearAdrenaline();
        if (PlayerPedData.m_fSprintEnergy < 0.0f)
            PlayerPedData.m_fSprintEnergy = 0.0f;

        pPed->GetPedIntelligence()->ClearTasks(true, false);

        gFireManager.ExtinguishPoint(GetPos(), ExtinguishRange);
        CExplosion::RemoveAllExplosionsInArea(GetPos(), 4000.0f);
        CProjectileInfo::RemoveAllProjectiles();
        CWorld::SetAllCarsCanBeDamaged(false);
        CWorld::ExtinguishAllCarFiresInArea(GetPos(), ExtinguishRange);
        pPed->ClearWeaponTarget();
        FindPlayerPed(-1)->GetPlayerData()->m_bFreeAiming = false;
    }
    else
    {
        PlayerPedData.m_Wanted->m_EverybodyBackOff = false;
        pPad->DisablePlayerControls &= ~0x20;

        pPed->m_nPhysicalFlags.bOnlyDamagedByPlayer = false;
        pPed->m_nPhysicalFlags.bNotDamagedByBullets = false;
        pPed->m_nPhysicalFlags.bNotDamagedByFlames = false;
        pPed->m_nPhysicalFlags.bIgnoresExplosions = false;
        pPed->m_nPhysicalFlags.bNotDamagedByCollisions = false;
        pPed->m_nPhysicalFlags.bNotDamagedByMelee = false;
        pPed->GetPlayerData()->bCanBeDamaged = true;

        CWorld::SetAllCarsCanBeDamaged(true);
    }
}

void CPlayerInfo::BlowUpRCBuggy(bool bCauseExplosion)
{
    if (!pRemoteVehicle || pRemoteVehicle->m_nFlags.bRemoveFromWorld)
        return;

    CRemote::TakeRemoteControlledCarFromPlayer(bCauseExplosion);
    if (bCauseExplosion == true)
        pRemoteVehicle->BlowUpCar(FindPlayerPed(-1), false);
}

void CPlayerInfo::SetPlayerSkin(const char *pSkinName)
{
    strncpy(m_skinName, pSkinName, 32);
    LoadPlayerSkin();
}

void CPlayerInfo::LoadPlayerSkin()
{
    DeletePlayerSkin();
    m_pSkinTexture = CPlayerSkin::GetSkinTexture(m_skinName);
}

void CPlayerInfo::DeletePlayerSkin()
{
    if (m_pSkinTexture)
    {
        RwTextureDestroy(m_pSkinTexture);
        m_pSkinTexture = NULL;
    }
}

void CPlayerInfo::AddHealth(Int32 Amount)
{
    pPed->m_nHealth = CMaths::Max(pPed->m_nHealth, CMaths::Min(pPed->m_nHealth + Amount, (float)MaxHealth));
}

void CPlayerInfo::StreamParachuteWeapon(bool bAllowParachute)
{
    if (CGameLogic::IsCoopGameGoingOn() == true && bAllowParachute)
        return;

    if (bAllowParachute == true)
    {
        if (pPed && pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle &&
            (pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE ||
             pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_HELI))
        {
            if (m_nRequireParachuteTimer > CTimer::GetTimeElapsedInMilliseconds())
                m_nRequireParachuteTimer -= CTimer::GetTimeElapsedInMilliseconds();
            else if (pPed->m_pMyVehicle->GetPosition().z - TheCamera.CalculateGroundHeight(0) > 50.0f)
                m_nRequireParachuteTimer = 5000;
            else
                m_nRequireParachuteTimer = 0;
        }

        if (m_nRequireParachuteTimer)
        {
            CStreaming::RequestModel(371, STREAMING_MISSION_REQUIRED);
            m_bParachuteReferenced = true;
            return;
        }
    }

    if (m_bParachuteReferenced)
    {
        CStreaming::SetModelIsDeletable(371);
        m_bParachuteReferenced = false;
        m_nRequireParachuteTimer = 0;
    }
}

void CPlayerInfo::GivePlayerParachute()
{
    if (m_nRequireParachuteTimer && CStreaming::HasModelLoaded(371))
    {
        pPed->GiveWeapon(WEAPONTYPE_PARACHUTE, 1, true);
        pPed->m_eStoredWeapon = WEAPONTYPE_PARACHUTE;
    }
}

void CPlayerCrossHair::Update(Int32 PlayerIndex, CPad *pPad)
{
    if (!bActivated)
        return;

    TargetX += CTimer::GetTimeStep() * pPad->GetSteeringLeftRight() / 3000.0f;
    if (MobileSettings::Get(MS_InvertLook))
        TargetY += CTimer::GetTimeStep() * pPad->GetSteeringUpDown() / 3000.0f;
    else
        TargetY -= CTimer::GetTimeStep() * pPad->GetSteeringUpDown() / 3000.0f;

    if (TargetX > 0.9f)
        TargetX = 0.9f;
    else if (TargetX < -0.9f)
        TargetX = -0.9f;
    if (TargetY > 0.9f)
        TargetY = 0.9f;
    else if (TargetY < -0.9f)
        TargetY = -0.9f;

    if (pPad->GetCarGunFired(false, false))
    {
        CamShakeNoPos(&TheCamera, 0.2f);

        CVector TargetCoors;
        TargetCoors =
            TheCamera.m_cameraMatrix.GetForward() -
            TheCamera.m_cameraMatrix.GetRight() * TargetX * CMaths::Tan(TheCamera.FindCamFOV() * (PI / 180.0f) * 0.5f) -
            TheCamera.m_cameraMatrix.GetUp() *
                (TargetY * CMaths::Tan(TheCamera.FindCamFOV() * (PI / 180.0f) * 0.5f) / CDraw::GetAspectRatio());
        TargetCoors *= 200.0f;
        TargetCoors += TheCamera.m_cameraMatrix.GetTranslate();

        CWeapon tempWeapon(WEAPONTYPE_M4, 5000);
        CVector vecFirePos = TheCamera.GetPosition();
        bool bTemp = CWorld::Players[PlayerIndex].pPed->m_nPedFlags.bDoomAim;
        CWorld::Players[PlayerIndex].pPed->m_nPedFlags.bDoomAim = false;
        tempWeapon.FireInstantHit(CWorld::Players[PlayerIndex].pPed, &vecFirePos, &vecFirePos, NULL, &TargetCoors, NULL,
                                  true, true);
        CWorld::Players[PlayerIndex].pPed->m_nPedFlags.bDoomAim = bTemp;
    }
}

static float OldTargetX[2][5];
static float OldTargetY[2][5];
static UInt32 OldTime[2][5];

void CPlayerCrossHair::Render(Int32 PlayerIndex)
{
    Int32 Cor;

    if (!bActivated)
        return;

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVDESTALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[8]));

    for (Cor = 4; Cor > 0; Cor--)
    {
        OldTargetX[PlayerIndex][Cor] = OldTargetX[PlayerIndex][Cor - 1];
        OldTargetY[PlayerIndex][Cor] = OldTargetY[PlayerIndex][Cor - 1];
        // reads row 2, past the end, not PlayerIndex's
        OldTime[PlayerIndex][Cor] = OldTime[2][Cor - 1];
    }
    OldTargetX[PlayerIndex][0] = TargetX;
    OldTargetY[PlayerIndex][0] = TargetY;
    OldTime[PlayerIndex][0] = CTimer::GetTimeInMilliseconds();

    UInt32 R, G, B;
    if (PlayerIndex == 0)
    {
        R = 0;
        G = 255;
        B = 50;
    }
    else
    {
        R = 50;
        G = 0;
        B = 255;
    }

    for (Int32 C = 0; C < 5; C++)
    {
        float Rotation = PI / 4.0f;
        float Scale = CMaths::Sin((OldTime[PlayerIndex][0] & 1023) * (TWOPI / 1024.0f)) * 0.2f + 1.0f;
        for (Int32 Bla = 0; Bla < 3; Bla++)
        {
            for (Int32 Four = 0; Four < 4; Four++)
            {
                float X = Scale * (Bla * 10.0f + 20.0f) * CMaths::Cos(Rotation - Four * (PI / 2.0f)) +
                          (OldTargetX[PlayerIndex][C] + 1.0f) * RsGlobal.screenWidth * 0.5f;
                float Y = Scale * (Bla * 10.0f + 20.0f) * CMaths::Sin(Rotation - Four * (PI / 2.0f)) +
                          (OldTargetY[PlayerIndex][C] + 1.0f) * RsGlobal.screenHeight * 0.5f;
                CSprite::RenderOneXLUSprite_Rotate_Aspect(X, Y, 10.0f, 15.0f, 15.0f, R, G, B, 255, 0.01f, 0.0f, 255);
            }
        }
        R /= 2;
        G /= 2;
        B /= 2;
    }

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
}

CPlayerPedData::CPlayerPedData()
{
    m_Wanted = NULL;
    m_pClothes = NULL;
    m_MeleeWeaponAnimReferenced = ANIM_STD_PED;
    m_MeleeWeaponAnimReferencedExtra = ANIM_STD_PED;
    SetInitialState();
    m_pSpecialAtomic = NULL;
    m_FireHSMissilePressedTime = 0;
    m_LastHSMissileTarget = NULL;
    m_LastHSMissileLOSTime = 0;
    m_bLastHSMissileLOS = true;
}

CPlayerPedData::~CPlayerPedData()
{
    if (m_Wanted)
    {
        delete m_Wanted;
        m_Wanted = NULL;
    }
    if (m_pClothes)
    {
        delete m_pClothes;
        m_pClothes = NULL;
    }
}

void CPlayerPedData::SetInitialState()
{
    m_ArrestingOfficer = NULL;
    m_vecFightMovement = CVector2D(0.0f, 0.0f);
    m_moveBlendRatio = 0.0f;
    m_nChosenWeapon = 0;
    m_nCarDangerCounter = 0;
    m_nStandStillTimer = 0;
    m_nHitAnimDelayTimer = 0;
    m_bStoppedMoving = false;
    m_bAdrenaline = false;
    m_bHaveTargetSelected = false;
    m_bFreeAiming = false;
    m_JustBeenSnacking = false;
    m_bInVehicleDontAllowWeaponChange = false;
    m_fAttackButtonCounter = 0.0f;
    m_pDangerCar = NULL;
    m_AdrenalineEndTime = 0;
    m_nDrunkenness = 0;
    m_bFadeDrunkenness = false;
    m_nDrugLevel = 0;
    m_nScriptLimitToGangSize = 99;
    m_fFPSMoveHeading = 0.0f;
    m_fLookPitch = 0.0f;
    m_fSkateBoardSpeed = 0.0f;
    m_fGunSpinSpeed = 0.0f;
    m_fGunSpinAngle = 0.0f;
    m_LastTimeFiring = 0;
    m_nTargetBone = 0;
    m_vecTargetBoneOffset = CVector(0.0f, 0.0f, 0.0f);
    m_busFaresCollected = 0;
    m_bPlayerSprintDisabled = false;
    m_bDontAllowWeaponChange = false;
    m_bForceInteriorLighting = false;
    m_DPadDownPressedInMilliseconds = 0;
    m_DPadUpPressedInMilliseconds = 0;
    bCanBeDamaged = true;
    m_bRenderWeapon = true;
    m_playersGangActive = true;
    m_wetness = 0;
    m_fSprintEnergy = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_SPRINT_ENERGY);
    m_fSprintControlCounter = 0.0f;
    m_fBreath = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER);
    m_bRequireHandleBreath = false;
    m_FireHSMissilePressedTime = 0;
    m_LastHSMissileTarget = NULL;
    m_LastHSMissileLOSTime = 0;
    m_bLastHSMissileLOS = true;
    m_pCurrentProstitutePed = NULL;
    m_pLastProstituteShagged = NULL;
    m_nModelIndexOfLastBuildingShot = -1;
}

void CPlayerPedData::AllocateData()
{
    if (!m_Wanted)
        m_Wanted = new CWanted();
    m_Wanted->Initialise();

    if (!m_pClothes)
        m_pClothes = new CPedClothesDesc;
    m_pClothes->Initialise();
}

void CPlayerPedData::DeAllocateData()
{
    delete m_Wanted;
    m_Wanted = NULL;
    delete m_pClothes;
    m_pClothes = NULL;
}
