// Doesn't match yet: 28 of 29 functions match (the data and static initializer too); the DWARF's locals and inlined
// calls agree everywhere (tools/dwcmp.py).
// - Update: 4816 bytes against 4832. The line table's columns show pPlayerInfo-> everywhere the draft had
//   CWorld::Players[P]. / [0]. (the P loop, and all three restart cases; assigned &CWorld::Players[0] before the
//   switch here, unconfirmed: a constant leaves no trace), and the WASTED penalty as two nested ifs (lines 319/322);
//   with pPlayerInfo, the -100 score clamp written MAX(0, x - 100) matches (subs; it lt), while the Bribe one stays
//   MAX(x - Bribe, 0) (cmp #0; it le). Left: in the WASTED and BUSTED cases the original reloads m_pMyVehicle and the
//   status byte between the GetStatus() != STATUS_WRECKED test and SetStatus(STATUS_ABANDONED) (but not pPed), so the
//   test isn't if-converted; the third copy (case 3/4), with the same columns, matches as written. GVN removes ours;
//   knobs that don't reproduce the reload: -memdep-block-scan-limit, -memdep-block-number-limit,
//   -enable-load-pre=false; a lifetime.end of an escaped local inserted between them (IR surgery) doesn't either.
//   Line 556's CleanUpOldReference call sits at the statement's column (8), not the method name's, and so does the
//   reload of Players[0].pPed after it (ours carries the next line's): a macro whose expansion reads pPed after the
//   call, or a static call (unconfirmed; same in all three copies). A macro that also stores NULL leaves two stores.
#include "gamelogic.h"
#include "carctrl.h"
#include "cheat.h"
#include "entryexits.h"
#include "garages.h"
#include "pickups.h"
#include "restart.h"
#include "script.h"
#include "shopping.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/audiozones.h"
#include "../Clothes/clothes.h"
#include "../Collision/Collision.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Fire.h"
#include "../Core/Game.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Renderer.h"
#include "../Core/Stats.h"
#include "../Core/TimeCycle.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/references.h"
#include "../FrontEnd/hud.h"
#include "../Maths/Maths.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/mblur.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/WaterLevel.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponEffects.h"
#include "../Weapons/WeaponInfo.h"

// riots.cpp (no header declares it)
extern bool gbLARiots;

UInt8 CGameLogic::ActivePlayers;
UInt8 CGameLogic::GameState;
UInt32 CGameLogic::TimeOfLastEvent;
bool CGameLogic::bScriptCoopGameGoingOn;
CVector CGameLogic::SkipDestination;
float CGameLogic::SkipDestinationOrientation;
Int32 CGameLogic::SkipState;
UInt32 CGameLogic::SkipTimer;
CVehicle *CGameLogic::SkipVehicle;
bool CGameLogic::SkipToBeFinishedByScript;
bool CGameLogic::bPenaltyForDeathApplies = true;
bool CGameLogic::bPenaltyForArrestApplies = true;
Int32 CGameLogic::NumAfterDeathStartPoints;
CVector CGameLogic::AfterDeathStartPoints[16];
float CGameLogic::AfterDeathStartPointOrientations[16];
CVector CGameLogic::ShortCutDropOffForMission;
float CGameLogic::ShortCutDropOffOrientationForMission;
bool CGameLogic::MissionDropOffReadyToBeUsed;
bool CGameLogic::bLimitPlayerDistance = true;
float CGameLogic::MaxPlayerDistance = 20.0f;
bool CGameLogic::bPlayersCannotTargetEachother;
bool CGameLogic::bPlayersCanBeInSeparateCars;
CVector CGameLogic::vec2PlayerStartLocation;
float CGameLogic::f2PlayerStartHeading;
uint32 CGameLogic::n2PlayerPedInFocus = 2;
uint32 CGameLogic::nPrintFocusHelpTimer;
uint32 CGameLogic::nPrintFocusHelpCounter;
CWeapon CGameLogic::SavedWeaponSlots[13];

void CGameLogic::InitAtStartOfGame()
{
    ActivePlayers = 1;

    SkipState = 0;

    NumAfterDeathStartPoints = 0;

    GameState = 0;
    TimeOfLastEvent = 0;
    nPrintFocusHelpTimer = 0;
    nPrintFocusHelpCounter = 0;
    bScriptCoopGameGoingOn = false;
}

void CGameLogic::ResetStuffUponResurrection()
{
    CPlayerInfo *pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];

    CMessages::ClearMessages(false);
    CCarCtrl::ClearInterestingVehicleList();
    CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
    PassTime(720);
    RestorePlayerStuffDuringResurrection(pPlayerInfo->pPed, pPlayerInfo->pPed->GetPosition(),
                                         pPlayerInfo->pPed->m_fCurrentHeading * 180.0f / PI);
    SortOutStreamingAndMemory(pPlayerInfo->pPed->GetPosition(), pPlayerInfo->pPed->GetHeading());
    TheCamera.ResetCamShakeForce();
    TheCamera.SetMotionBlur(0, 0, 0, 0, 0);
    CPad::GetPad(0)->StopShaking(0);
    CReferences::RemoveReferencesToPlayer();
    CPopulation::m_CountDownToPedsAtStart = 10;
    CCarCtrl::CountDownToCarsAtStart = 10;
    CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
    GameState = 0;
    TimeOfLastEvent = 0;
}

void CGameLogic::Update()
{
    CPlayerInfo *pPlayerInfo;
    UInt32 TimeSinceEvent, OldTimeSinceEvent;
    float NewHeading;
    CVector vCurrentPos;

    CStats::UpdateRespectStat(0);
    CStats::UpdateSexAppealStat();
    SetPlayerWantedLevelForForbiddenTerritories(false);

    if (CCutsceneMgr::IsCutsceneProcessing())
        return;

    if (!IsCoopGameGoingOn())
    {
        UpdateSkip();
    }
    else
    {
        float DistBetweenPlayers =
            (CWorld::Players[0].pPed->GetPosition() - CWorld::Players[1].pPed->GetPosition()).Magnitude2D();
        static float OldDistBetweenPlayers;

        if (DistBetweenPlayers > 100.0f)
        {
            if (GameState != 3)
            {
                GameState = 3;
                TimeOfLastEvent = CTimer::GetTimeInMilliseconds();
            }
        }
        else if (DistBetweenPlayers > 85.0f && OldDistBetweenPlayers <= 85.0f)
        {
            CHud::SetHelpMessage("WRN_2P", TheText.Get("WRN_2P"), false, false, false, 0);
        }
        else if (DistBetweenPlayers > MaxPlayerDistance && nPrintFocusHelpCounter < 5)
        {
            if (OldDistBetweenPlayers <= MaxPlayerDistance && CTimer::GetTimeInMilliseconds() > nPrintFocusHelpTimer)
            {
                CHud::SetHelpMessage("WRN1_2P", TheText.Get("WRN1_2P"), false, false, false, 0);
                nPrintFocusHelpTimer = CTimer::GetTimeInMilliseconds() + 15000;
                nPrintFocusHelpCounter++;
            }
            else if (CTimer::GetTimeInMilliseconds() > nPrintFocusHelpTimer)
            {
                CHud::SetHelpMessage("WRN2_2P", TheText.Get("WRN2_2P"), false, false, false, 0);
                nPrintFocusHelpTimer = CTimer::GetTimeInMilliseconds() + 60000;
                nPrintFocusHelpCounter++;
            }
        }

        if (n2PlayerPedInFocus != 2 && nPrintFocusHelpTimer != 0)
            nPrintFocusHelpTimer = CTimer::GetTimeInMilliseconds() + 30000;

        OldDistBetweenPlayers = DistBetweenPlayers;
    }

    for (Int32 P = 0; P < 2; P++)
    {
        pPlayerInfo = &CWorld::Players[P];
        if (pPlayerInfo->pPed && pPlayerInfo->PlayerState == 0)
        {
            const CTask *pTaskSimplest = pPlayerInfo->pPed->GetPedIntelligence()->GetTaskActiveSimplest();

            if (pPlayerInfo->pPed->GetPedState() == PED_DEAD ||
                (pPlayerInfo->pPed->GetPedState() == PED_DIE && pPlayerInfo->pPed->m_nPedFlags.bIsDyingStuck))
            {
                pPlayerInfo->pPed->ClearAdrenaline();
                pPlayerInfo->KillPlayer();
                GameState = 1;
                TimeOfLastEvent = CTimer::GetTimeInMilliseconds();
            }
            if (pPlayerInfo->pPed->GetPedState() == PED_ARRESTED)
            {
                pPlayerInfo->pPed->ClearAdrenaline();
                pPlayerInfo->ArrestPlayer();
                pPlayerInfo->pPed->Say(15, 2300, 1.0f, true, true, true);
                GameState = 2;
                TimeOfLastEvent = CTimer::GetTimeInMilliseconds();

                if (P == 1 && CHud::m_BigMessage[2][0] == 0)
                {
                    GxtChar *pText = TheText.Get("BUSTED");
                    CMessages::AddBigMessage(pText, 5000, 2);
                }
            }
        }
    }

    pPlayerInfo = &CWorld::Players[0];
    switch (GameState)
    {
    case 0:
        break;
    case 1:
    {
        CWeaponEffects::ClearCrossHairs();

        OldTimeSinceEvent = CTimer::GetPreviousTimeInMilliseconds() - TimeOfLastEvent;
        TimeSinceEvent = CTimer::GetTimeInMilliseconds() - TimeOfLastEvent;

        if (OldTimeSinceEvent <= 3000 && TimeSinceEvent > 3000)
        {
            TheCamera.SetFadeColour(0, 0, 0);
            TheCamera.Fade(2.0f, 0);
        }

        if (TimeSinceEvent > 3000 && !TheCamera.m_bFading)
        {
            CVector Temp;

            if (!IsCoopGameGoingOn())
            {
                if (bPenaltyForDeathApplies)
                {
                    if (pPlayerInfo->bFreeHealthCare)
                    {
                        pPlayerInfo->bFreeHealthCare = false;
                    }
                    else
                    {
                        if (pPlayerInfo->Score > 0)
                        {
                            pPlayerInfo->Score = MAX(0, pPlayerInfo->Score - 100);
                        }
                    }
                }
            }

            pPlayerInfo->PlayerState = 0;
            GameState = 0;

            if (pPlayerInfo->pPed->m_nPedFlags.bInVehicle && pPlayerInfo->pPed->m_pMyVehicle)
            {
                if (pPlayerInfo->pPed->m_pMyVehicle->pDriver == pPlayerInfo->pPed)
                {
                    pPlayerInfo->pPed->m_pMyVehicle->pDriver->CleanUpOldReference(
                        (CEntity **)&pPlayerInfo->pPed->m_pMyVehicle->pDriver);
                    pPlayerInfo->pPed->m_pMyVehicle->pDriver = NULL;

                    if (pPlayerInfo->pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED)
                    {
                        pPlayerInfo->pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
                    }
                }
                else
                {
                    pPlayerInfo->pPed->m_pMyVehicle->RemovePassenger(pPlayerInfo->pPed);
                }
            }

            CMessages::ClearMessages(false);
            CHud::SetHelpMessage(NULL, NULL, true, false, false, 0);
            CCarCtrl::ClearInterestingVehicleList();
            CGarages::CloseHideOutGaragesBeforeSave();
            CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);

            vCurrentPos = pPlayerInfo->pPed->GetPosition();
            if (pPlayerInfo->pPed->m_pLastEntryExit)
            {
                pPlayerInfo->pPed->m_pLastEntryExit->GetPositionRelativeToOutsideWorld(vCurrentPos);
            }

            CRestart::FindClosestHospitalRestartPoint(vCurrentPos, &Temp, &NewHeading);

            if (IsCoopGameGoingOn())
            {
                Temp = vec2PlayerStartLocation;
                NewHeading = f2PlayerStartHeading * 180.0f / PI;
                RestorePedsWeapons(FindPlayerPed(0));
            }
            Remove2ndPlayerIfPresent();

            PassTime(720);

            CWorld::Players[CWorld::PlayerInFocus].TimeLastEaten = 0;

            RestorePlayerStuffDuringResurrection(pPlayerInfo->pPed, Temp, NewHeading);

            SortOutStreamingAndMemory(pPlayerInfo->pPed->GetPosition(), pPlayerInfo->pPed->GetHeading());
            TheCamera.ResetCamShakeForce();
            TheCamera.SetMotionBlur(0, 0, 0, 0, 0);
            CPad::GetPad(0)->StopShaking(0);

            CReferences::RemoveReferencesToPlayer();

            CCarCtrl::CountDownToCarsAtStart = 10;
            CPopulation::m_CountDownToPedsAtStart = 10;
            CPopulation::m_bIsHospital = true;

            CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;

            if (CRestart::bFadeInAfterNextDeath)
            {
                TheCamera.SetFadeColour(0, 0, 0);
                TheCamera.Fade(3.0f, 1);
            }
            else
            {
                CRestart::bFadeInAfterNextDeath = true;
            }
        }
        break;
    }
    case 2:
    {
        CWeaponEffects::ClearCrossHairs();

        OldTimeSinceEvent = CTimer::GetPreviousTimeInMilliseconds() - TimeOfLastEvent;
        TimeSinceEvent = CTimer::GetTimeInMilliseconds() - TimeOfLastEvent;

        if (OldTimeSinceEvent <= 3000 && TimeSinceEvent > 3000)
        {
            TheCamera.SetFadeColour(0, 0, 0);
            TheCamera.Fade(2.0f, 0);
        }

        if (!CTheScripts::IsPlayerOnAMission() && !pPlayerInfo->m_nBustedAudioStatus)
        {
            Int32 RandomInt = CGeneral::GetRandomNumberInRange(0, 4);
            if (RandomInt == 0)
            {
                pPlayerInfo->m_nBustedAudioStatus = 1;
                pPlayerInfo->m_nLastBustMessageNumber = (pPlayerInfo->m_nLastBustMessageNumber % 28) + 1;
            }
            else
            {
                pPlayerInfo->m_nBustedAudioStatus = 2;
            }
        }

        if (TimeSinceEvent >= 4000 && !TheCamera.m_bFading)
        {
            CVector Temp;

            pPlayerInfo->PlayerState = 0;
            GameState = 0;

            if (!IsCoopGameGoingOn())
            {
                Int32 Bribe;
                switch (pPlayerInfo->PlayerPedData.m_Wanted->m_WantedLevel)
                {
                case 2:
                    Bribe = 200;
                    break;
                case 3:
                    Bribe = 400;
                    break;
                case 4:
                    Bribe = 600;
                    break;
                case 5:
                    Bribe = 900;
                    break;
                case 6:
                    Bribe = 1500;
                    break;
                default:
                    Bribe = 100;
                    break;
                }

                if (bPenaltyForArrestApplies)
                {
                    if (pPlayerInfo->bGetOutOfJailFree)
                    {
                        pPlayerInfo->bGetOutOfJailFree = false;
                    }
                    else
                    {
                        if (pPlayerInfo->Score > 0)
                        {
                            pPlayerInfo->Score = MAX(pPlayerInfo->Score - Bribe, 0);
                        }
                        pPlayerInfo->pPed->ClearWeapons();
                    }
                }
            }

            if (pPlayerInfo->pPed->m_nPedFlags.bInVehicle && pPlayerInfo->pPed->m_pMyVehicle)
            {
                if (pPlayerInfo->pPed->m_pMyVehicle->pDriver == pPlayerInfo->pPed)
                {
                    pPlayerInfo->pPed->m_pMyVehicle->pDriver->CleanUpOldReference(
                        (CEntity **)&pPlayerInfo->pPed->m_pMyVehicle->pDriver);
                    pPlayerInfo->pPed->m_pMyVehicle->pDriver = NULL;

                    if (pPlayerInfo->pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED)
                    {
                        pPlayerInfo->pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
                    }
                }
                else
                {
                    pPlayerInfo->pPed->m_pMyVehicle->RemovePassenger(pPlayerInfo->pPed);
                }
            }

            CMessages::ClearMessages(false);
            CHud::SetHelpMessage(NULL, NULL, true, false, false, 0);
            CCarCtrl::ClearInterestingVehicleList();
            CGarages::CloseHideOutGaragesBeforeSave();
            CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);

            vCurrentPos = pPlayerInfo->pPed->GetPosition();
            if (pPlayerInfo->pPed->m_pLastEntryExit)
            {
                pPlayerInfo->pPed->m_pLastEntryExit->GetPositionRelativeToOutsideWorld(vCurrentPos);
            }

            CRestart::FindClosestPoliceRestartPoint(vCurrentPos, &Temp, &NewHeading);

            if (IsCoopGameGoingOn())
            {
                Temp = vec2PlayerStartLocation;
                NewHeading = f2PlayerStartHeading * 180.0f / PI;
                RestorePedsWeapons(FindPlayerPed(0));
            }
            Remove2ndPlayerIfPresent();

            PassTime(720);

            RestorePlayerStuffDuringResurrection(pPlayerInfo->pPed, Temp, NewHeading);

            SortOutStreamingAndMemory(pPlayerInfo->pPed->GetPosition(), pPlayerInfo->pPed->GetHeading());
            TheCamera.ResetCamShakeForce();
            TheCamera.SetMotionBlur(0, 0, 0, 0, 0);
            CPad::GetPad(0)->StopShaking(0);

            CReferences::RemoveReferencesToPlayer();

            CCarCtrl::CountDownToCarsAtStart = 10;
            CPopulation::m_CountDownToPedsAtStart = 10;

            CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;

            if (CRestart::bFadeInAfterNextArrest)
            {
                TheCamera.SetFadeColour(0, 0, 0);
                TheCamera.Fade(3.0f, 1);
            }
            else
            {
                CRestart::bFadeInAfterNextArrest = true;
            }
        }
        break;
    }
    case 3:
    case 4:
    {
        OldTimeSinceEvent = CTimer::GetPreviousTimeInMilliseconds() - TimeOfLastEvent;
        TimeSinceEvent = CTimer::GetTimeInMilliseconds() - TimeOfLastEvent;

        if (OldTimeSinceEvent <= 3000 && TimeSinceEvent > 3000)
        {
            TheCamera.SetFadeColour(0, 0, 0);
            TheCamera.Fade(2.0f, 0);
        }

        if (TimeSinceEvent > 3000 && !TheCamera.m_bFading)
        {
            CVector Temp;

            pPlayerInfo->PlayerState = 0;
            GameState = 0;

            if (pPlayerInfo->pPed->m_nPedFlags.bInVehicle && pPlayerInfo->pPed->m_pMyVehicle)
            {
                if (pPlayerInfo->pPed->m_pMyVehicle->pDriver == pPlayerInfo->pPed)
                {
                    pPlayerInfo->pPed->m_pMyVehicle->pDriver->CleanUpOldReference(
                        (CEntity **)&pPlayerInfo->pPed->m_pMyVehicle->pDriver);
                    pPlayerInfo->pPed->m_pMyVehicle->pDriver = NULL;

                    if (pPlayerInfo->pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED)
                    {
                        pPlayerInfo->pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
                    }
                }
                else
                {
                    pPlayerInfo->pPed->m_pMyVehicle->RemovePassenger(pPlayerInfo->pPed);
                }
            }

            CMessages::ClearMessages(false);
            CCarCtrl::ClearInterestingVehicleList();
            CGarages::CloseHideOutGaragesBeforeSave();
            CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);

            vCurrentPos = pPlayerInfo->pPed->GetPosition();
            if (pPlayerInfo->pPed->m_pLastEntryExit)
            {
                pPlayerInfo->pPed->m_pLastEntryExit->GetPositionRelativeToOutsideWorld(vCurrentPos);
            }

            CRestart::FindClosestPoliceRestartPoint(vCurrentPos, &Temp, &NewHeading);

            if (IsCoopGameGoingOn())
            {
                Temp = vec2PlayerStartLocation;
                NewHeading = f2PlayerStartHeading * 180.0f / PI;
                RestorePedsWeapons(FindPlayerPed(0));
            }
            Remove2ndPlayerIfPresent();

            RestorePlayerStuffDuringResurrection(pPlayerInfo->pPed, Temp, NewHeading);

            SortOutStreamingAndMemory(pPlayerInfo->pPed->GetPosition(), pPlayerInfo->pPed->GetHeading());
            TheCamera.ResetCamShakeForce();
            TheCamera.SetMotionBlur(0, 0, 0, 0, 0);
            CPad::GetPad(0)->StopShaking(0);

            CReferences::RemoveReferencesToPlayer();

            CCarCtrl::CountDownToCarsAtStart = 10;
            CPopulation::m_CountDownToPedsAtStart = 10;

            CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;

            TheCamera.SetFadeColour(0, 0, 0);
            TheCamera.Fade(3.0f, 1);
        }
        break;
    }
    }

    if (bLimitPlayerDistance && CWorld::Players[0].pPed && CWorld::Players[1].pPed)
    {
        CVector VecToOther;
        float PlayerDist;

        PlayerDist =
            CMaths::Sqrt((CWorld::Players[0].pPed->GetPosition().x - CWorld::Players[1].pPed->GetPosition().x) *
                             (CWorld::Players[0].pPed->GetPosition().x - CWorld::Players[1].pPed->GetPosition().x) +
                         (CWorld::Players[0].pPed->GetPosition().y - CWorld::Players[1].pPed->GetPosition().y) *
                             (CWorld::Players[0].pPed->GetPosition().y - CWorld::Players[1].pPed->GetPosition().y));

        if (PlayerDist > MaxPlayerDistance)
        {
            VecToOther = CWorld::Players[1].pPed->GetPosition() - CWorld::Players[0].pPed->GetPosition();
            VecToOther.Normalise();

            StopPlayerMovingFromDirection(0, VecToOther);
            VecToOther = -VecToOther;
            StopPlayerMovingFromDirection(1, VecToOther);
        }
    }
}

void CGameLogic::ForceDeathRestart()
{
    CWorld::Players[CWorld::PlayerInFocus].PlayerState = 1;
    GameState = 1;
    TimeOfLastEvent = CTimer::GetTimeInMilliseconds() - 3001;
    TheCamera.SetFadeColour(0, 0, 0);
    TheCamera.Fade(4.0f, 0);
}

void CGameLogic::StopPlayerMovingFromDirection(Int32 Player, CVector VecToOther)
{
    CPhysical *pPlayerPhysical = CWorld::Players[Player].pPed;

    if (CWorld::Players[Player].pPed->m_nPedFlags.bInVehicle && CWorld::Players[Player].pPed->m_pMyVehicle)
    {
        pPlayerPhysical = CWorld::Players[Player].pPed->m_pMyVehicle;
    }
    else if (!CWorld::Players[Player].pPed->m_nPedFlags.bIsStanding &&
             !CWorld::Players[Player].pPed->GetPedIntelligence()->GetTaskJetPack())
    {
        return;
    }

    VecToOther.z = MAX(VecToOther.z, 0.0f);

    CVector Speed = pPlayerPhysical->GetMoveSpeed();
    float DotPr = DotProduct(Speed, VecToOther);
    if (DotPr < 0.0f)
    {
        Speed -= DotPr * VecToOther;
    }
    pPlayerPhysical->SetMoveSpeed(Speed);
}

bool CGameLogic::IsPlayerAllowedToGoInThisDirection(CPlayerPed *pPlayerPed, CVector Dir, float fExtraDist)
{
    if (!IsCoopGameGoingOn() || !bLimitPlayerDistance)
        return true;

    if (n2PlayerPedInFocus <= 1)
    {
        if (CWorld::Players[n2PlayerPedInFocus].pPed == pPlayerPed)
            return true;

        CVector vecThisPedsHead(0.0f, 0.0f, 0.2f);
        pPlayerPed->GetTransformedBonePosition(vecThisPedsHead, 5, false);

        if (!pPlayerPed->GetIsOnScreen() ||
            !CWorld::GetIsLineOfSightClear(*TheCamera.GetGameCamPosition(), vecThisPedsHead, true, false, false, false,
                                           false, true, false))
            return false;
    }

    float PlayerDist =
        CMaths::Sqrt((CWorld::Players[0].pPed->GetPosition().x - CWorld::Players[1].pPed->GetPosition().x) *
                         (CWorld::Players[0].pPed->GetPosition().x - CWorld::Players[1].pPed->GetPosition().x) +
                     (CWorld::Players[0].pPed->GetPosition().y - CWorld::Players[1].pPed->GetPosition().y) *
                         (CWorld::Players[0].pPed->GetPosition().y - CWorld::Players[1].pPed->GetPosition().y));

    if (PlayerDist < MaxPlayerDistance + fExtraDist)
        return true;

    float DotPr = DotProduct(Dir, CWorld::Players[0].pPed->GetPosition() - CWorld::Players[1].pPed->GetPosition());

    if (CWorld::Players[0].pPed == pPlayerPed)
    {
        return DotPr < 0.0f;
    }
    return DotPr > 0.0f;
}

bool CGameLogic::IsPlayerUse2PlayerControls(CPlayerPed *pPlayerPed)
{
    if (!IsCoopGameGoingOn())
        return false;

    if (n2PlayerPedInFocus == 2)
        return true;

    return CWorld::Players[n2PlayerPedInFocus].pPed != pPlayerPed;
}

bool CGameLogic::IsCoopGameGoingOn()
{
    return CWorld::Players[0].pPed && CWorld::Players[1].pPed;
}

bool CGameLogic::IsScriptCoopGameGoingOn()
{
    return bScriptCoopGameGoingOn;
}

void CGameLogic::Remove2ndPlayerIfPresent()
{
    if (CWorld::Players[1].pPed)
    {
        CWorld::Remove(CWorld::Players[1].pPed);
        delete CWorld::Players[1].pPed;
        CWorld::Players[1].pPed = NULL;

        CClothes::RebuildPlayer(CWorld::Players[0].pPed, false);
        CWorld::Players[0].pPed->m_nPedFlags.CantBeKnockedOffBike = 0;
    }
    n2PlayerPedInFocus = 2;
}

bool CGameLogic::Disable2ndControllerForDebug()
{
    return true;
}

void CGameLogic::SortOutStreamingAndMemory(const CVector &posn, float heading)
{
    CTimer::Stop();
    float FarClip = CTimeCycle::FindFarClipForCoors(posn);
    RwCameraSetFarClipPlane(TheCamera, FarClip);
    CStreaming::FlushRequestList();
    CStreaming::DeleteRwObjectsAfterDeath(posn);
    CStreaming::RemoveUnusedModelsInLoadedList();
    CGame::DrasticTidyUpMemory(true);
    CStreaming::LoadSceneCollision(posn);
    CRenderer::RequestObjectsInDirection(posn, heading, 0x20);
    CStreaming::LoadScene(posn);
    CTimer::Update();
}

void CGameLogic::RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector NewCoors, float NewHeading)
{
    CPlayerInfo *pPlayer;

    ClearSkip(false);

    if (pPlayerPed->m_nHealth <= 0.0f)
        CStats::UpdateStatsOnRespawn();

    pPlayer = pPlayerPed->GetPlayerInfoForThisPlayerPed();
    pPlayerPed->m_nHealth = pPlayer->MaxHealth;
    pPlayerPed->m_nArmour = 0.0f;
    pPlayerPed->m_nFlags.bIsVisible = true;
    pPlayerPed->m_nTimeOfDeath = 0;
    pPlayerPed->m_nPedFlags.bDoBloodyFootprints = false;
    pPlayerPed->m_nPhysicalFlags.bRenderScorched = false;

    pPlayerPed->GetPlayerData()->m_nDrunkenness = 0;
    pPlayerPed->GetPlayerData()->m_bFadeDrunkenness = false;
    CMBlur::ClearDrunkBlur();
    pPlayerPed->GetPlayerData()->m_nDrugLevel = 0;

    pPlayerPed->ClearAdrenaline();
    pPlayerPed->ResetSprintEnergy();

    if (pPlayerPed->m_pFire)
    {
        pPlayerPed->m_pFire->m_bCreatedByScript = false;
        pPlayerPed->m_pFire->Extinguish();
        pPlayerPed->m_pFire = NULL;
    }

    pPlayerPed->m_PedAudioEntity.TurnOffJetPack();

    pPlayerPed->m_nPedFlags.bInVehicle = false;
    if (pPlayerPed->m_pMyVehicle)
        pPlayerPed->m_pMyVehicle->CleanUpOldReference((CEntity **)&pPlayerPed->m_pMyVehicle);
    pPlayerPed->m_pMyVehicle = NULL;

    pPlayerPed->GetPlayerWanted()->Reset();

    pPlayerPed->RestartNonPartialAnims();

    pPlayer->MakePlayerSafe(false, 10000.0f);

    pPlayerPed->m_nFlags.bRemoveFromWorld = false;
    pPlayerPed->ClearWeaponTarget();
    pPlayerPed->SetInitialState(false);
    pPlayerPed->m_acquaintances = CPedType::GetPedTypeAcquaintances(pPlayerPed->GetPedType());

    CCarCtrl::ClearInterestingVehicleList();

    pPlayerPed->Teleport(NewCoors + CVector(0.0f, 0.0f, 1.0f), false);
    pPlayerPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);

    NewHeading = NewHeading * PI / 180.0f;
    pPlayerPed->m_fCurrentHeading = NewHeading;
    pPlayerPed->m_fDesiredHeading = NewHeading;
    pPlayerPed->SetHeading(NewHeading);

    CTheScripts::ClearSpaceForMissionEntity(NewCoors, pPlayerPed);
    CWorld::ClearExcitingStuffFromArea(NewCoors, 4000.0f, true);
    pPlayerPed->RestoreHeadingRate();

    pPlayerPed->SetAreaCode(AREA_MAIN_MAP);
    pPlayerPed->m_pLastEntryExit = NULL;
    CEntryExitManager::ClearEntryExitStack();

    CGame::currArea = AREA_MAIN_MAP;
    CPopulation::bInPoliceStation = false;
    CStreaming::RemoveBuildingsNotInArea(AREA_MAIN_MAP);

    TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
    TheCamera.RestoreWithJumpCut();

    CReferences::RemoveReferencesToPlayer();
    CGarages::PlayerArrestedOrDied();
    CStats::SetStatValue(176, 0.0f);

    CShopping::RemoveLoadedShop();

    CWorld::Remove(pPlayerPed);
    CWorld::Add(pPlayerPed);

    CHud::ResetWastedText();

    CStreaming::StreamZoneModels(NewCoors);
    CPostEffects::m_waterEnable = false;

    CTimeCycle::StopExtraColour(false);
    CPostEffects::EffectsOff();

    bool bRebuildPlayer = false;
    CPedClothesDesc *pClothes = pPlayerPed->GetPlayerData()->m_pClothes;

    if (pClothes->GetModel(9))
    {
        pClothes->SetTextureAndModel((UInt32)0, (UInt32)0, 17);
        CClothes::RebuildPlayer(pPlayerPed, false);
    }
    else
        CClothes::RebuildPlayerIfNeeded(pPlayerPed);

    CAudioZones::Update(true, NewCoors);
    AudioEngine.StopPoliceScanner(true);
    CWaterLevel::FindNearestWaterAndItsFlow();
    TheCamera.DistanceToWater = 99999.9f;
}

void CGameLogic::PassTime(UInt32 GameMinutes)
{
    Int32 Minutes = CClock::ms_nGameClockMinutes + GameMinutes;
    Int32 Hours = CClock::ms_nGameClockHours;
    Int32 Days = CClock::CurrentDay;

    while (Minutes >= 60)
    {
        Minutes -= 60;
        Hours++;
    }

    while (Hours >= 24)
    {
        Hours -= 24;
        CStats::IncrementStat(134, 1.0f);
        Days++;
        if (Days > 7)
            Days = 1;
    }

    CClock::SetGameClock(Hours, Minutes, Days);
    CPickups::PassTime(GameMinutes * 1000);
}

void CGameLogic::SetUpSkip(CVector DestCoors, float DestOrientation, bool bAfterMission, CVehicle *pSpecificVehicle,
                           bool bScriptToFinish)
{
    ClearSkip(false);

    SkipState = bAfterMission ? 4 : 1;
    SkipDestination = DestCoors;
    SkipDestinationOrientation = DestOrientation;
    SkipVehicle = pSpecificVehicle;
    SkipTimer = CTimer::GetTimeInMilliseconds();
    if (pSpecificVehicle)
        pSpecificVehicle->RegisterReference((CEntity **)&SkipVehicle);
    SkipToBeFinishedByScript = bScriptToFinish;
}

void CGameLogic::ClearSkip(bool bLeaveAfterMission)
{
    if (SkipState == 4 && bLeaveAfterMission)
        return;

    if (SkipState == 2)
    {
        TheCamera.SetFadeColour(0, 0, 0);
        TheCamera.Fade(0.5f, 1);
    }

    SkipState = 0;

    CPad::GetPad(0)->EnableControlsShortCut();
}

bool CGameLogic::SkipCanBeActivated()
{
    if (CGame::currArea != AREA_MAIN_MAP)
        return false;

    if (TheCamera.m_bFading)
        return false;

    if (SkipState == 4 || SkipState == 1)
    {
        if (FindPlayerVehicle(-1, false) && (!SkipVehicle || SkipVehicle == FindPlayerVehicle(-1, false)))
        {
            if (FindPlayerVehicle(-1, false)->GetVehicleType() == 9 ||
                FindPlayerVehicle(-1, false)->GetVehicleType() == 0 ||
                FindPlayerVehicle(-1, false)->GetVehicleType() == 1 ||
                FindPlayerVehicle(-1, false)->GetVehicleType() == 2 ||
                FindPlayerVehicle(-1, false)->GetVehicleType() == 10)
                return true;
        }
    }
    if (SkipState == 4 && FindPlayerPed(-1)->GetPedIntelligence()->GetTaskSwim())
        return true;

    return false;
}

void CGameLogic::UpdateSkip()
{
    if (SkipState == 1 && (FindPlayerCoors(-1) - SkipDestination).Magnitude2D() < 25.0f)
    {
        SkipState = 0;
    }

    if ((SkipState == 1 || SkipState == 4) && CTimer::GetTimeInMilliseconds() > SkipTimer + 35000)
    {
        SkipState = 0;
    }

    switch (SkipState)
    {
    case 0:  // empty: gives the switch the original's case-list order (literal pool); the value (0 or 5) is unconfirmed
        break;
    case 1:
    case 4:
        SkipCanBeActivated();
        break;
    case 2:
        if (CTimer::GetTimeInMilliseconds() > SkipTimer)
        {
            float Distance;
            CVector2D Temp;

            CTimer::Suspend();
            CStreaming::LoadSceneCollision(SkipDestination);
            CStreaming::LoadScene(SkipDestination);
            Distance = (SkipDestination - FindPlayerCoors(-1)).Magnitude2D();

            if (FindPlayerVehicle(-1, false))
            {
                CTheScripts::ClearSpaceForMissionEntity(SkipDestination, FindPlayerVehicle(-1, false));
                FindPlayerVehicle(-1, false)->Teleport(SkipDestination, false);
                FindPlayerVehicle(-1, false)->SetHeading(SkipDestinationOrientation * PI / 180.0f);
                if (FindPlayerVehicle(-1, false)->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
                {
                    ((CBike *)FindPlayerVehicle(-1, false))->PlaceOnRoadProperly();
                }
                else if (FindPlayerVehicle(-1, false)->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
                {
                    ((CAutomobile *)FindPlayerVehicle(-1, false))->PlaceOnRoadProperly();
                }
                FindPlayerVehicle(-1, false)->SetMoveSpeed(FindPlayerVehicle(-1, false)->GetMatrix().GetForward() *
                                                           0.4f);
                TheCamera.Cams[TheCamera.ActiveCam].Beta = FindPlayerVehicle(-1, false)->GetHeading() - HALFPI;
            }
            else
            {
                CTheScripts::ClearSpaceForMissionEntity(SkipDestination, FindPlayerPed(-1));
                FindPlayerPed(-1)->Teleport(SkipDestination, false);
                FindPlayerPed(-1)->GetPosition().z =
                    CWorld::FindGroundZForCoord(SkipDestination.x, SkipDestination.y) + 1.0f;
            }

            SkipTimer = CTimer::GetTimeInMilliseconds() + 1500;
            CHud::SetMessage(NULL);
            CTimer::Resume();
            PassTime(Distance / 20.0f + 23.0f);
            if (SkipToBeFinishedByScript)
            {
                SkipState = 5;
                CPad::GetPad(0)->EnableControlsShortCut();
            }
            else
            {
                TheCamera.SetFadeColour(0, 0, 0);
                TheCamera.Fade(1.5f, 1);
                SkipState = 3;
            }
        }
        break;
    case 3:
        if (CTimer::GetTimeInMilliseconds() > SkipTimer)
        {
            SkipState = 0;
            CPad::GetPad(0)->EnableControlsShortCut();
        }
        break;
    }
}

bool CGameLogic::IsSkipWaitingForScriptToFadeIn()
{
    if (SkipState == 5)
    {
        SkipState = 0;
        return true;
    }
    return false;
}

bool CGameLogic::IsPointWithinLineArea(CVector *pPointArray, Int32 NumPoints, CVector TestPoint)
{
    Int32 NumTimesLineCrossed = 0;

    for (Int32 C = 0; C < NumPoints; C++)
    {
        NumTimesLineCrossed += CCollision::Test2DLineAgainst2DLine(
            TestPoint.x, TestPoint.y, 1000000.0f, 0.0f, pPointArray[C].x, pPointArray[C].y,
            pPointArray[(C + 1 == NumPoints) ? 0 : C + 1].x - pPointArray[C].x,
            pPointArray[(C + 1 == NumPoints) ? 0 : C + 1].y - pPointArray[C].y);
    }

    return NumTimesLineCrossed & 1;
}

static CVector AreaSanFran[9] = {
    CVector(28.0f, -3000.0f, 0.0f),   CVector(-30.0f, -1280.0f, 0.0f),  CVector(-148.0f, -911.0f, 0.0f),
    CVector(-487.0f, -372.0f, 0.0f),  CVector(-1028.0f, -424.0f, 0.0f), CVector(-1145.0f, 479.0f, 0.0f),
    CVector(-1461.0f, 1488.0f, 0.0f), CVector(-3000.0f, 1668.0f, 0.0f), CVector(-3000.0f, -3000.0f, 0.0f),
};

static CVector AreaLasVegas[10] = {
    CVector(3000.0f, 535.0f, 0.0f),   CVector(1759.0f, 576.0f, 0.0f),   CVector(989.0f, 693.0f, 0.0f),
    CVector(-128.0f, 490.0f, 0.0f),   CVector(-845.0f, 707.0f, 0.0f),   CVector(-1477.0f, 1677.0f, 0.0f),
    CVector(-2154.0f, 2497.0f, 0.0f), CVector(-2971.0f, 2180.0f, 0.0f), CVector(-3000.0f, 3000.0f, 0.0f),
    CVector(3000.0f, 3000.0f, 0.0f),
};

void CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(bool bAlways)
{
    if (bAlways || (CTimer::m_FrameCounter & 31) == 18)
    {
        if (FindPlayerCoors(-1).z > 950.0f)
            return;

        if (FindPlayerPed(-1)->GetPedIntelligence()->GetTaskSwim())
            return;

        if (FindPlayerPed(-1)->GetPlayerWanted()->GetWantedLevel() > 3)
            return;

        if (CStats::GetStatValue(181) <= 1.0f)
        {
            if (IsPointWithinLineArea(AreaLasVegas, 10, FindPlayerCoors(-1)))
            {
                FindPlayerPed(-1)->SetWantedLevel(4);
                if (bAlways == true)
                    FindPlayerWanted(-1)->m_LastTimeWantedLevelChanged = 0;
            }
        }
        if (CStats::GetStatValue(181) <= 0.0f)
        {
            if (IsPointWithinLineArea(AreaSanFran, 9, FindPlayerCoors(-1)))
            {
                FindPlayerPed(-1)->SetWantedLevel(4);
                if (bAlways == true)
                    FindPlayerWanted(-1)->m_LastTimeWantedLevelChanged = 0;
            }
        }
    }
}

float CGameLogic::CalcDistanceToForbiddenTrainCrossing(CVector Point, CVector Forward, bool bIgnoreSpeed,
                                                       CVector *pVecToBarrier)
{
    float MinDistance = 100000.0f;

    if (CStats::GetStatValue(181) == 0.0f)
    {
        CVector VecToBarrier = CVector(82.0f, -1021.0f, 0.0f) - Point;
        if (DotProduct(VecToBarrier, Forward) > 0.0f || bIgnoreSpeed == true)
        {
            if ((Point - CVector(82.0f, -1021.0f, 0.0f)).Magnitude2D() < MinDistance)
            {
                MinDistance = (Point - CVector(82.0f, -1021.0f, 0.0f)).Magnitude2D();
                *pVecToBarrier = VecToBarrier;
            }
        }
    }

    if (CStats::GetStatValue(181) == 1.0f)
    {
        CVector VecToBarrier = CVector(-1568.0f, 537.0f, 0.0f) - Point;
        if (DotProduct(VecToBarrier, Forward) > 0.0f || bIgnoreSpeed == true)
        {
            if ((Point - CVector(-1568.0f, 537.0f, 0.0f)).Magnitude2D() < MinDistance)
            {
                MinDistance = (Point - CVector(-1568.0f, 537.0f, 0.0f)).Magnitude2D();
                *pVecToBarrier = VecToBarrier;
            }
        }
    }

    if (CStats::GetStatValue(181) <= 1.0f)
    {
        CVector VecToBarrier = CVector(2770.0f, 277.0f, 0.0f) - Point;
        if (DotProduct(VecToBarrier, Forward) > 0.0f || bIgnoreSpeed == true)
        {
            if ((Point - CVector(2770.0f, 277.0f, 0.0f)).Magnitude2D() < MinDistance)
            {
                MinDistance = (Point - CVector(2770.0f, 277.0f, 0.0f)).Magnitude2D();
                *pVecToBarrier = VecToBarrier;
            }
        }
    }

    return MinDistance;
}

Int32 CGameLogic::FindCityClosestToPoint(CVector Point)
{
    float DistLA = (Point - CVector(1670.0f, -1137.0f, 0.0f)).Magnitude2D();
    float DistSF = (Point - CVector(-1810.0f, 884.0f, 0.0f)).Magnitude2D();
    float DistVegas = (Point - CVector(2161.0f, 2140.0f, 0.0f)).Magnitude2D();

    Int32 ClosestCity = 1;
    float ClosestDist = DistLA;
    if (DistVegas < ClosestDist)
    {
        ClosestCity = 3;
        ClosestDist = DistVegas;
    }
    if (DistSF < ClosestDist)
        ClosestCity = 2;

    return ClosestCity;
}

bool CGameLogic::LaRiotsActiveHere()
{
    if (FindPlayerCoors(-1).z > 950.0f)
        return false;

    if (CCheat::IsCheatActive(CCheat::RIOT_CHEAT))
        return true;

    if (!gbLARiots)
        return false;

    CVector TestCoors = FindPlayerCoors(-1);
    if (TestCoors.x > 1620.0f && TestCoors.x < 2824.0f && TestCoors.y > -2178.0f && TestCoors.y < -1067.0f)
        return true;
    if (TestCoors.x > 157.0f && TestCoors.x < 1630.0f && TestCoors.y > -1950.0f && TestCoors.y < -1192.0f)
        return true;

    return false;
}

void CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(bool bGivePlayer2Weapons)
{
    StorePedsWeapons(FindPlayerPed(0));

    if (bGivePlayer2Weapons == true)
    {
        for (Int32 Slot = 0; Slot < 13; Slot++)
        {
            if (FindPlayerPed(0)->m_WeaponSlots[Slot].m_eWeaponType)
            {
                FindPlayerPed(1)->GiveWeapon(FindPlayerPed(0)->m_WeaponSlots[Slot].m_eWeaponType,
                                             FindPlayerPed(0)->m_WeaponSlots[Slot].m_nAmmoTotal, true);
            }
        }

        FindPlayerPed(0)->PickWeaponAllowedFor2Player();
        FindPlayerPed(1)->GetPlayerData()->m_nChosenWeapon = FindPlayerPed(0)->GetPlayerData()->m_nChosenWeapon;
    }
}

void CGameLogic::StorePedsWeapons(CPed *pPed)
{
    for (Int32 Slot = 0; Slot < 13; Slot++)
        SavedWeaponSlots[Slot] = pPed->m_WeaponSlots[Slot];
}

void CGameLogic::RestorePedsWeapons(CPed *pPed)
{
    pPed->ClearWeapons();

    for (Int32 Slot = 0; Slot < 13; Slot++)
    {
        int32 id = CWeaponInfo::GetWeaponInfo(SavedWeaponSlots[Slot].m_eWeaponType, 1)->GetModelId();
        int32 id2 = CWeaponInfo::GetWeaponInfo(SavedWeaponSlots[Slot].m_eWeaponType, 1)->GetModelId2();

        if ((id == -1 || CStreaming::HasModelLoaded(id)) && (id2 == -1 || CStreaming::HasModelLoaded(id)))
        {
            pPed->GiveWeapon(SavedWeaponSlots[Slot].m_eWeaponType, SavedWeaponSlots[Slot].m_nAmmoTotal, true);
        }
    }
}
