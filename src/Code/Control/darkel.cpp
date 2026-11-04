#include "darkel.h"
#include "gamelogic.h"
#include "gangwars.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Debug.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../FrontEnd/TouchInterface.h"
#include "../FrontEnd/Widget.h"
#include "../FrontEnd/hud.h"
#include "../FrontEnd/hud_colour.h"
#include "../Maths/Rect.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedType.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PopCycle.h"
#include "../Peds/population.h"
#include "../Renderer/font.h"
#include "../Renderer/sprite2d.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponInfo.h"
#include "../skeleton/skeleton.h"
#include <stdio.h>

UInt16 CDarkel::Status;
eWeaponType CDarkel::WeaponType;
Int32 CDarkel::ModelToKill;
Int32 CDarkel::ModelToKill2;
Int32 CDarkel::ModelToKill3;
Int32 CDarkel::ModelToKill4;
Int32 CDarkel::KillsNeeded;
Int32 CDarkel::TimeLimit;
Int32 CDarkel::PreviousTime;
UInt32 CDarkel::TimeOfFrenzyStart;
eWeaponType CDarkel::InterruptedWeaponTypeSelected;
eWeaponType CDarkel::InterruptedWeaponType;
Int32 CDarkel::AmmoInterruptedWeapon;
GxtChar *CDarkel::pStartMessage;
Int16 CDarkel::RegisteredKills[800][2];
bool CDarkel::bStandardSoundAndMessages;
bool CDarkel::bNeedHeadShot;
bool CDarkel::bProperKillFrenzy;

void CDarkel::Init()
{
    Status = 0;
}

void CDarkel::Update()
{
    Int32 TimeLeft;
    Int32 NewTimeInSeconds;

    if (Status == 1 || Status == 4)
    {
        TimeLeft = TimeLimit - (CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart);

        if ((TimeLimit >= 0 && TimeLeft < 1) || (Status == 4 && !CWorld::Players[1].pPed))
        {
            if (Status == 4)
            {
                CGameLogic::GameState = 3;
                CGameLogic::TimeOfLastEvent = CTimer::GetTimeInMilliseconds();
            }

            Status = 3;
            CPopulation::m_AllRandomPedsThisType = -1;
            TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();

            DealWithWeaponChangeAtEndOfFrenzy();
        }
        else
        {
            NewTimeInSeconds = TimeLeft / 1000;

            if (NewTimeInSeconds != PreviousTime)
            {
                if (PreviousTime < 12)
                {
                    AudioEngine.ReportFrontendAudioEvent(33, 0.0f, 1.0f);
                }
                PreviousTime = NewTimeInSeconds;
            }
        }

        if (KillsNeeded <= 0)
        {
            if (Status == 4)
            {
                CGameLogic::GameState = 4;
                CGameLogic::TimeOfLastEvent = CTimer::GetTimeInMilliseconds();
            }

            Status = 2;
            CPopulation::m_AllRandomPedsThisType = -1;

            if (bProperKillFrenzy)
                CStats::IncrementStat(168, 1.0f);
            TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
            FindPlayerPed(-1)->SetWantedLevel(0);

            DealWithWeaponChangeAtEndOfFrenzy();
        }
    }
}

void CDarkel::DrawMessages()
{
    UInt32 TimeExpired;

    switch (Status)
    {
    case 1:
    case 4:
    {
        // the line table has the timer read on its own line and the subtraction hoisted from both branches (no line
        // of its own); TimeExpired's location list has no range for the timer value alone (unconfirmed)
        TimeExpired = CTimer::GetTimeInMilliseconds();
        if (bStandardSoundAndMessages)
        {
            TimeExpired -= TimeOfFrenzyStart;
            if (TimeExpired >= 3000)
            {
                if (TimeExpired < 11000 && pStartMessage)
                    CMessages::AddBigMessage(pStartMessage, 3000, 0);
            }
        }
        else
        {
            TimeExpired -= TimeOfFrenzyStart;
            if (TimeExpired < 8000)
            {
                if (pStartMessage)
                    CMessages::AddBigMessage(pStartMessage, 3000, 0);
            }
        }

        CWidget *pWidget = CTouchInterface::GetWidget(CTouchInterface::WIDGET_MISSION_TIMERS);
        if (pWidget && !CHud::bDrawingVitalStats && TimeLimit > 0)
        {
            CRect RectScreen = pWidget->GetScreenRect();
            float fGap = 1.0f;
            float fAlpha;
            float fCellHeight = (RectScreen.Height() - fGap * 2.0f) / 3.0f;
            float fTop = RectScreen.bottom;

            CRect RectCell(RectScreen.left, fTop, RectScreen.right, fTop + fCellHeight);
            CSprite2d::DrawRect(RectCell, CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 255),
                                CRGBA(0, 0, 0, 255));
            RectCell =
                CRect(RectScreen.left, fTop + fCellHeight + fGap, RectScreen.right, fTop + fCellHeight * 2.0f + fGap);
            CSprite2d::DrawRect(RectCell, CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 255),
                                CRGBA(0, 0, 0, 255));

            CFont::SetBackground(false, false);
            CFont::SetProportional(true);
            CFont::SetFontStyle(FO_FONT_STYLE_SPACEAGE);
            CFont::SetRightJustifyWrap(0.0f);
            CFont::SetEdge(0);
            CFont::SetWrapx(RsGlobal.screenWidth);
            CFont::SetDropColor(CRGBA(0, 0, 0, 255));
            CFont::SetColor(HudColour.GetRGBA(5));
            CFont::SetScale(fCellHeight * 0.0325f);

            CFont::SetOrientation(FO_LEFT);
            float fPadding = RectScreen.Width() * 0.03f;
            CFont::PrintString(RectScreen.left + fPadding, fTop + fCellHeight * 0.5f - CFont::GetHeight(false) * 0.5f,
                               TheText.Get("RAC_TIM"));

            CFont::SetOrientation(FO_RIGHT);
            UInt32 TimeLeft = TimeLimit - (CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart);
            sprintf(gString, "%d:%02d", TimeLeft / 60000, TimeLeft % 60000 / 1000);
            AsciiToGxtChar(gString, gGxtString);
            if (TimeLeft > 4000 || CTimer::m_FrameCounter & 1)
            {
                CFont::PrintString(RectScreen.right - fPadding,
                                   fTop + fCellHeight * 0.5f - CFont::GetHeight(false) * 0.5f, gGxtString);
            }

            fTop += fCellHeight + fGap;

            CFont::SetOrientation(FO_LEFT);
            CFont::PrintString(RectScreen.left + fPadding, fTop + fCellHeight * 0.5f - CFont::GetHeight(false) * 0.5f,
                               TheText.Get("COOPKIL"));

            CFont::SetOrientation(FO_RIGHT);
            sprintf(gString, "%d", KillsNeeded > 0 ? KillsNeeded : 0);
            AsciiToGxtChar(gString, gGxtString);
            CFont::PrintString(RectScreen.right - fPadding, fTop + fCellHeight * 0.5f - CFont::GetHeight(false) * 0.5f,
                               gGxtString);
        }
        break;
    }
    case 2:
        if (bStandardSoundAndMessages)
        {
            TimeExpired = CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart;
            if (TimeExpired < 5000)
            {
                CMessages::AddBigMessage(TheText.Get("KILLPA"), 3000, 0);
            }
        }
        break;
    }
}

UInt16 CDarkel::ReadStatus()
{
    return Status;
}

bool CDarkel::FrenzyOnGoing()
{
    return Status == 1 || Status == 4;
}

void CDarkel::ResetOnPlayerDeath()
{
    CHud::SetHelpMessage(NULL, NULL, true, false, false, 0);

    if (Status == 1 || Status == 4)
    {
        Status = 3;
        CPopulation::m_AllRandomPedsThisType = -1;
        TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();

        DealWithWeaponChangeAtEndOfFrenzy();
    }
}

void CDarkel::FailKillFrenzy()
{
    if (Status == 4)
    {
        CGameLogic::GameState = 3;
        CGameLogic::TimeOfLastEvent = CTimer::GetTimeInMilliseconds();
    }

    ResetOnPlayerDeath();
}

void CDarkel::RegisterKillByPlayer(const CPed *pKilledPed, eWeaponType WeaponUsed, bool bHeadShot, Int32 PlayerNo)
{
    Bool8 bMatchFound = false;

    switch (pKilledPed->GetPedType())
    {
    case PEDTYPE_COP:
    case PEDTYPE_DEALER:
        CStats::IncrementStat(68, 1.5f);
        break;
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
    case PEDTYPE_GANG10:
        CStats::IncrementStat(68, 0.75f);
        CStats::IncrementStat(239, 1.0f);
        break;
    case PEDTYPE_GANG2:
        CStats::DecrementStat(68, 5.0f);
        CStats::IncrementStat(240, 1.0f);

        if (CPedGroups::ms_groups[FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup].GetGroupMembership()->IsMember(
                pKilledPed) == true)
        {
            CStats::IncrementStat(163, 1.0f);
            CStats::DisplayScriptStatUpdateMessage(0, 336, 1.0f);
        }
        break;
    }

    if (Status == 1 || Status == 4)
    {
        if (((WeaponType == WEAPONTYPE_ANYMELEE || WeaponType == WEAPONTYPE_ANYWEAPON) &&
             CheckDamagedWeaponType(WeaponUsed, WeaponType)) ||
            WeaponUsed == WeaponType || WeaponUsed == WEAPONTYPE_EXPLOSION ||
            (WeaponUsed == WEAPONTYPE_UZI_DRIVEBY && WeaponType == WEAPONTYPE_MICRO_UZI) ||
            (WeaponUsed == WEAPONTYPE_RAMMEDBYCAR && WeaponType == WEAPONTYPE_RUNOVERBYCAR) ||
            (WeaponUsed == WEAPONTYPE_RUNOVERBYCAR && WeaponType == WEAPONTYPE_RAMMEDBYCAR) ||
            (WeaponUsed == WEAPONTYPE_FLAMETHROWER && WeaponType == WEAPONTYPE_MOLOTOV))
        {
            if (ThisPedShouldBeKilledForFrenzy(pKilledPed))
            {
                if (!bNeedHeadShot || bHeadShot == true)
                {
                    KillsNeeded--;

                    AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.0f);
                }
            }

            if (pKilledPed->GetPedType() == PEDTYPE_COP)
            {
                CStats::IncrementStat(206, 1.0f);
            }
            else
            {
                CStats::IncrementStat(205, 1.0f);
            }
        }
    }

    RegisteredKills[pKilledPed->GetModelIndex()][PlayerNo]++;

    CStats::IncrementStat(121, 1.0f);

    if (pKilledPed->m_nPedFlags.bChrisCriminal)
        CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL]++;
    else
        CStats::PedsKilledOfThisType[pKilledPed->GetPedType()]++;

    if (bHeadShot == true)
        CStats::IncrementStat(130, 1.0f);
    CStats::IncrementStat(176, 1.0f);

    if (PlayerNo == 0 && !CWorld::Players[PlayerNo].pPed->m_nPedFlags.bInVehicle)
        CGangWars::AddKillToProvocation(pKilledPed->GetPedType());

    if (pKilledPed->GetPedType() >= PEDTYPE_DEALER)
        CPopCycle::PlayerKilledADealer();
}

bool CDarkel::CheckDamagedWeaponType(Int32 DamagedBy, Int32 GeneralWeaponType)
{
    if (DamagedBy == -1)
        return false;

    switch (GeneralWeaponType)
    {
    case WEAPONTYPE_ANYMELEE:
        switch (DamagedBy)
        {
        case WEAPONTYPE_UNARMED:
        case WEAPONTYPE_BRASSKNUCKLE:
        case WEAPONTYPE_GOLFCLUB:
        case WEAPONTYPE_NIGHTSTICK:
        case WEAPONTYPE_KNIFE:
        case WEAPONTYPE_BASEBALLBAT:
        case WEAPONTYPE_SHOVEL:
        case WEAPONTYPE_POOL_CUE:
        case WEAPONTYPE_KATANA:
        case WEAPONTYPE_CHAINSAW:
        case WEAPONTYPE_DILDO1:
        case WEAPONTYPE_DILDO2:
        case WEAPONTYPE_VIBE1:
        case WEAPONTYPE_VIBE2:
        case WEAPONTYPE_FLOWERS:
        case WEAPONTYPE_CANE:
            return true;
        case WEAPONTYPE_GRENADE:
        case WEAPONTYPE_TEARGAS:
        case WEAPONTYPE_MOLOTOV:
        case WEAPONTYPE_ROCKET:
        case WEAPONTYPE_ROCKET_HS:
        case WEAPONTYPE_FREEFALL_BOMB:
        case WEAPONTYPE_PISTOL:
        case WEAPONTYPE_PISTOL_SILENCED:
        case WEAPONTYPE_DESERT_EAGLE:
        case WEAPONTYPE_SHOTGUN:
        case WEAPONTYPE_SAWNOFF_SHOTGUN:
        case WEAPONTYPE_SPAS12_SHOTGUN:
        case WEAPONTYPE_MICRO_UZI:
        case WEAPONTYPE_MP5:
        case WEAPONTYPE_AK47:
        case WEAPONTYPE_M4:
        case WEAPONTYPE_TEC9:
        case WEAPONTYPE_COUNTRYRIFLE:
        case WEAPONTYPE_SNIPERRIFLE:
        case WEAPONTYPE_ROCKETLAUNCHER:
        case WEAPONTYPE_ROCKETLAUNCHER_HS:
        case WEAPONTYPE_FLAMETHROWER:
        case WEAPONTYPE_MINIGUN:
        case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        case WEAPONTYPE_DETONATOR:
        case WEAPONTYPE_SPRAYCAN:
        case WEAPONTYPE_EXTINGUISHER:
        case WEAPONTYPE_CAMERA:
        case WEAPONTYPE_NIGHTVISION:
        case WEAPONTYPE_INFRARED:
        case WEAPONTYPE_PARACHUTE:
        case WEAPONTYPE_LAST_WEAPONTYPE:
        case WEAPONTYPE_ARMOUR:
        case WEAPONTYPE_RAMMEDBYCAR:
        case WEAPONTYPE_RUNOVERBYCAR:
        case WEAPONTYPE_EXPLOSION:
        case WEAPONTYPE_UZI_DRIVEBY:
        case WEAPONTYPE_DROWNING:
        case WEAPONTYPE_FALL:
        case WEAPONTYPE_UNIDENTIFIED:
            return false;
        }
        // the types the melee switch doesn't list fall through to the any-weapon one (the original's code has
        // that path)
    case WEAPONTYPE_ANYWEAPON:
        switch (DamagedBy)
        {
        case WEAPONTYPE_UNARMED:
        case WEAPONTYPE_BRASSKNUCKLE:
        case WEAPONTYPE_GOLFCLUB:
        case WEAPONTYPE_NIGHTSTICK:
        case WEAPONTYPE_KNIFE:
        case WEAPONTYPE_BASEBALLBAT:
        case WEAPONTYPE_SHOVEL:
        case WEAPONTYPE_POOL_CUE:
        case WEAPONTYPE_KATANA:
        case WEAPONTYPE_CHAINSAW:
        case WEAPONTYPE_DILDO1:
        case WEAPONTYPE_DILDO2:
        case WEAPONTYPE_VIBE1:
        case WEAPONTYPE_VIBE2:
        case WEAPONTYPE_FLOWERS:
        case WEAPONTYPE_CANE:
        case WEAPONTYPE_GRENADE:
        case WEAPONTYPE_TEARGAS:
        case WEAPONTYPE_MOLOTOV:
        case WEAPONTYPE_ROCKET:
        case WEAPONTYPE_ROCKET_HS:
        case WEAPONTYPE_FREEFALL_BOMB:
        case WEAPONTYPE_PISTOL:
        case WEAPONTYPE_PISTOL_SILENCED:
        case WEAPONTYPE_DESERT_EAGLE:
        case WEAPONTYPE_SHOTGUN:
        case WEAPONTYPE_SAWNOFF_SHOTGUN:
        case WEAPONTYPE_SPAS12_SHOTGUN:
        case WEAPONTYPE_MICRO_UZI:
        case WEAPONTYPE_MP5:
        case WEAPONTYPE_AK47:
        case WEAPONTYPE_M4:
        case WEAPONTYPE_TEC9:
        case WEAPONTYPE_COUNTRYRIFLE:
        case WEAPONTYPE_SNIPERRIFLE:
        case WEAPONTYPE_ROCKETLAUNCHER:
        case WEAPONTYPE_ROCKETLAUNCHER_HS:
        case WEAPONTYPE_FLAMETHROWER:
        case WEAPONTYPE_MINIGUN:
        case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        case WEAPONTYPE_DETONATOR:
        case WEAPONTYPE_SPRAYCAN:
        case WEAPONTYPE_EXTINGUISHER:
        case WEAPONTYPE_CAMERA:
        case WEAPONTYPE_NIGHTVISION:
        case WEAPONTYPE_INFRARED:
        case WEAPONTYPE_EXPLOSION:
        case WEAPONTYPE_UZI_DRIVEBY:
            return true;
        case WEAPONTYPE_PARACHUTE:
        case WEAPONTYPE_LAST_WEAPONTYPE:
        case WEAPONTYPE_ARMOUR:
        case WEAPONTYPE_RAMMEDBYCAR:
        case WEAPONTYPE_RUNOVERBYCAR:
        case WEAPONTYPE_DROWNING:
        case WEAPONTYPE_FALL:
        case WEAPONTYPE_UNIDENTIFIED:
        case WEAPONTYPE_FLARE:
            return false;
        }
        break;
    }

    return false;
}

bool CDarkel::ThisPedShouldBeKilledForFrenzy(const CPed *pPed)
{
    if (Status == 1 || Status == 4)
    {
        if (ModelToKill == -1 || pPed->GetModelIndex() == ModelToKill || pPed->GetModelIndex() == ModelToKill2 ||
            pPed->GetModelIndex() == ModelToKill3 || pPed->GetModelIndex() == ModelToKill4)
        {
            if (pPed->GetPedType() != PEDTYPE_PLAYER1 && pPed->GetPedType() != PEDTYPE_PLAYER2)
                return true;
        }
    }
    return false;
}

void CDarkel::RegisterKillNotByPlayer(const CPed *pKilledPed, eWeaponType WeaponUsed)
{
    if (pKilledPed != FindPlayerPed(-1) &&
        CPedGroups::ms_groups[FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup].GetGroupMembership()->IsMember(
            pKilledPed) == true)
    {
        CStats::DecrementStat(68, 2.0f);
        CStats::IncrementStat(163, 1.0f);
        CStats::DisplayScriptStatUpdateMessage(0, 336, 1.0f);
    }

    CStats::IncrementStat(120, 1.0f);

    switch (pKilledPed->GetPedType())
    {
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
    case PEDTYPE_GANG10:
        CStats::IncrementStat(239, 1.0f);
        break;
    case PEDTYPE_GANG2:
        CStats::IncrementStat(240, 1.0f);
        break;
    }
}

void CDarkel::RegisterCarBlownUpByPlayer(CVehicle *pDestroyedAuto, Int32 Player)
{
    if (ThisVehicleShouldBeKilledForFrenzy(pDestroyedAuto))
    {
        KillsNeeded--;

        AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.0f);
    }

    RegisteredKills[pDestroyedAuto->GetModelIndex()][Player]++;

    switch (pDestroyedAuto->GetVehicleAppearance())
    {
    case 4:
        CStats::IncrementStat(123, 1.0f);
        break;
    case 1:
    case 2:
        CStats::IncrementStat(122, 1.0f);
        break;
    case 3:
    case 5:
        CStats::IncrementStat(124, 1.0f);
        break;
    }

    if (Status == 1 || Status == 4)
    {
        if (pDestroyedAuto->GetModelIndex() == 432)
        {
            CStats::IncrementStat(209, 1.0f);
        }
        else if (pDestroyedAuto->IsLawEnforcementVehicle())
        {
            CStats::IncrementStat(208, 1.0f);
        }
        else
        {
            CStats::IncrementStat(207, 1.0f);
        }
    }
}

bool CDarkel::ThisVehicleShouldBeKilledForFrenzy(const CVehicle *pVeh)
{
    if (Status == 1 || Status == 4)
    {
        if (ModelToKill == -2 || pVeh->GetModelIndex() == ModelToKill || pVeh->GetModelIndex() == ModelToKill2 ||
            pVeh->GetModelIndex() == ModelToKill3 || pVeh->GetModelIndex() == ModelToKill4 ||
            (ModelToKill == -3 && pVeh->GetVehicleType() == VEHICLE_TYPE_BIKE))
            return true;
    }
    return false;
}

void CDarkel::StartFrenzy(eWeaponType ArgWeaponType, Int32 ArgTimeLimit, UInt16 NumKillsRequired, Int32 ArgModelToKill,
                          GxtChar *pArgStartMessage, Int32 Arg2ndModelToKill, Int32 Arg3rdModelToKill,
                          Int32 Arg4thModelToKill, bool ArgStandardSoundAndMessages, bool bArgNeedHeadShot)
{
    eWeaponType RealWeaponType;

    CGameLogic::ClearSkip(false);

    RealWeaponType = ArgWeaponType;
    if (ArgWeaponType == WEAPONTYPE_UZI_DRIVEBY)
        RealWeaponType = WEAPONTYPE_MICRO_UZI;

    if (CGameLogic::IsCoopGameGoingOn() == true)
    {
        Status = 4;
        CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(false);
    }
    else
    {
        Status = 1;
    }

    WeaponType = ArgWeaponType;
    KillsNeeded = NumKillsRequired;
    ModelToKill = ArgModelToKill;
    ModelToKill2 = Arg2ndModelToKill;
    ModelToKill3 = Arg3rdModelToKill;
    ModelToKill4 = Arg4thModelToKill;
    pStartMessage = pArgStartMessage;

    if (pArgStartMessage == TheText.Get("PAGE_00"))
    {
        pStartMessage = NULL;
        bProperKillFrenzy = true;
    }
    else
    {
        bProperKillFrenzy = false;
    }

    bStandardSoundAndMessages = ArgStandardSoundAndMessages;
    bNeedHeadShot = bArgNeedHeadShot;
    TimeLimit = ArgTimeLimit;
    TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
    PreviousTime = ArgTimeLimit / 1000;

    if (RealWeaponType < WEAPONTYPE_LAST_WEAPONTYPE)
    {
        InterruptedWeaponTypeSelected = FindPlayerPed(-1)->GetWeapon()->m_eWeaponType;
        FindPlayerPed(-1)->RemoveWeaponAnims(InterruptedWeaponTypeSelected, -1000.0f);
        InterruptedWeaponType = FindPlayerPed(-1)
                                    ->m_WeaponSlots[CWeaponInfo::GetWeaponInfo(RealWeaponType, 1)->m_nWeaponSlot]
                                    .m_eWeaponType;
        AmmoInterruptedWeapon =
            FindPlayerPed(-1)->m_WeaponSlots[CWeaponInfo::GetWeaponInfo(RealWeaponType, 1)->m_nWeaponSlot].m_nAmmoTotal;
        if (InterruptedWeaponType)
            CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo(InterruptedWeaponType, 1)->GetModelId())->AddRef();

        for (Int32 Player = 0; Player < 2; Player++)
        {
            if (FindPlayerPed(Player))
            {
                FindPlayerPed(Player)->GiveWeapon(RealWeaponType, 30000, true);
                FindPlayerPed(Player)->SetCurrentWeapon(RealWeaponType);
                FindPlayerPed(Player)->MakeChangesForNewWeapon(RealWeaponType);
            }
        }

        if (FindPlayerVehicle(-1, false))
        {
            FindPlayerPed(-1)->SetCurrentWeapon(FindPlayerPed(-1)->GetPlayerData()->m_nChosenWeapon);
            FindPlayerPed(-1)->GetWeapon()->m_nAmmoInClip =
                FindPlayerPed(-1)->GetWeapon()->m_nAmmoTotal <
                        CWeaponInfo::GetWeaponInfo(FindPlayerPed(-1)->GetWeapon()->m_eWeaponType, 1)->m_nAmmo
                    ? FindPlayerPed(-1)->GetWeapon()->m_nAmmoTotal
                    : CWeaponInfo::GetWeaponInfo(FindPlayerPed(-1)->GetWeapon()->m_eWeaponType, 1)->m_nAmmo;
            FindPlayerPed(-1)->ClearWeaponTarget();
        }
    }
}

void CDarkel::ResetModelsKilledByPlayer(Int32 PlayerIndex)
{
    for (Int16 MI = 0; MI < 800; MI++)
    {
        RegisteredKills[MI][PlayerIndex] = 0;
    }
}

Int16 CDarkel::QueryModelsKilledByPlayer(Int32 ModelIndex, Int32 PlayerIndex)
{
    return RegisteredKills[ModelIndex][PlayerIndex];
}

Int32 CDarkel::FindTotalPedsKilledByPlayer(Int32 PlayerIndex)
{
    Int32 Result = 0;

    for (Int32 MI = 0; MI < 400; MI++)
    {
        Result += RegisteredKills[MI][PlayerIndex];
    }

    return Result;
}

UInt8 CDarkel::CalcFade(UInt32 Time, UInt32 Start, UInt32 End)
{
    if (Time >= Start && Time <= End)
    {
        if (Time < Start + 500)
            return 255 * (Time - Start) / 500;
        if (Time > End - 500)
            return 255 * (End - Time) / 500;
        return 255;
    }
    return 0;
}

// The chosen slot's if/else has the SetCurrentWeapon call in both arms (the rows after the 950/955 stores carry those
// lines): sinking it late leaves a select of the two constants that InstCombine would otherwise rewrite to reuse the
// slot's weapon type as the 0
void CDarkel::DealWithWeaponChangeAtEndOfFrenzy()
{
    eWeaponType RealWeaponType = WeaponType;
    if (WeaponType == WEAPONTYPE_UZI_DRIVEBY)
        RealWeaponType = WEAPONTYPE_MICRO_UZI;

    if (InterruptedWeaponType && RealWeaponType < WEAPONTYPE_LAST_WEAPONTYPE)
        CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo(InterruptedWeaponType, 1)->GetModelId())->RemoveRef();

    if (RealWeaponType < WEAPONTYPE_LAST_WEAPONTYPE)
    {
        UInt8 Slot = CWeaponInfo::GetWeaponInfo(RealWeaponType, 1)->m_nWeaponSlot;
        FindPlayerPed(-1)->RemoveWeaponModel(
            CWeaponInfo::GetWeaponInfo(FindPlayerPed(-1)->m_WeaponSlots[Slot].m_eWeaponType, 1)->GetModelId());
        FindPlayerPed(-1)->m_WeaponSlots[Slot].m_eWeaponType = WEAPONTYPE_UNARMED;
        FindPlayerPed(-1)->m_WeaponSlots[Slot].m_nAmmoTotal = 0;
        FindPlayerPed(-1)->m_WeaponSlots[Slot].m_nAmmoInClip = 0;
        FindPlayerPed(-1)->m_WeaponSlots[Slot].m_eState = WEAPONSTATE_READY;
        FindPlayerPed(-1)->RemoveWeaponAnims(RealWeaponType, -1000.0f);
        if (CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo(RealWeaponType, 1)->GetModelId())->GetNumRefs() > 0)
            CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo(RealWeaponType, 1)->GetModelId())->RemoveRef();

        FindPlayerPed(-1)->GetPlayerData()->m_nChosenWeapon =
            CWeaponInfo::GetWeaponInfo(InterruptedWeaponTypeSelected, 1)->m_nWeaponSlot;
        FindPlayerPed(-1)->GiveWeapon(InterruptedWeaponType, AmmoInterruptedWeapon, true);
    }

    if (FindPlayerVehicle(-1, false))
    {
        FindPlayerPed(-1)->RemoveWeaponModel(
            CWeaponInfo::GetWeaponInfo(FindPlayerPed(-1)->GetWeapon()->GetWeaponType(), 1)->GetModelId());

        if (FindPlayerPed(-1)->m_WeaponSlots[4].m_eWeaponType == WEAPONTYPE_UNARMED)
        {
            FindPlayerPed(-1)->GetPlayerData()->m_nChosenWeapon = 0;
            FindPlayerPed(-1)->SetCurrentWeapon(FindPlayerPed(-1)->GetPlayerData()->m_nChosenWeapon);
        }
        else
        {
            FindPlayerPed(-1)->GetPlayerData()->m_nChosenWeapon = 4;
            FindPlayerPed(-1)->SetCurrentWeapon(FindPlayerPed(-1)->GetPlayerData()->m_nChosenWeapon);
        }
        FindPlayerPed(-1)->MakeChangesForNewWeapon(FindPlayerPed(-1)->GetWeapon()->GetWeaponType());
    }
}
