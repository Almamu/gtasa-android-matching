// Not matching yet (chunk #133): every function is drafted; 50 of the 51 match (tools/funcdiff.py against the piece).
// Left:
// - ConstructStatLine: 11824 against 11920; register allocation: the original keeps Index in its stack slot (co in
//   r9, -99 in r8, rematerialised after r8's other uses) and tail-duplicates the `Index += 2; store` blocks, ours
//   keeps Index in r9 and rematerialises -99 at its uses. The loop's text matches the line table's columns
//   (`while (pCurrent_category[co].stat_num != -99)`); co is DW_AT_const_value 0 in both.
//   Greedy's trace (cc-debug.sh -debug-only=regalloc, 2026-10-31): the -99 (t2MOVi16 65437, hoisted to the entry in
//   both) has spill weight 2.325e-4 (halved for rematerialisation), Index (coalesced with the return value, so every
//   `return 0` is a def) 2.387e-4: 2.6% apart. A heavier interval (w 3.3e-3) takes the -99's R8, the -99 can't evict
//   Index and is split and rematerialised; the original's outcome needs Index lighter than the -99. The inlined
//   helpers follow the DWARF (dwcmp clean); the weights didn't move.
//   Branch weights (IR surgery: `!prof` on the frontend IR's branches, then the full pipeline, 2026-10-31): only the
//   loop body's first test moves the weights much. `show` is a bool8 (unsigned char), so BranchProbabilityInfo's zero
//   heuristic makes `show != 0` 20:12 likely; at 16:16 (or the GetStatValue test at 1:4) Index's weight drops below
//   the -99's (ratio 0.96) and the function comes out at the original's 3344 instructions (11908 bytes, idiff 0.80
//   against 0.65 now; the rest is stack-slot order). 18:14 through 12:20 give 11904-11964, none 11920. The
//   SafeToShowThisStat test (inlined; its weight is lost to jump threading), the stat_num < 10/100 tests and the
//   loop exit test don't flip it; `!details` 4:1 only narrows it (1.019). The source shape behind a 50/50 `show`
//   test isn't found: the original tests it with ldrb/cbnz at 930:34 (the `||`), so it's compared with 0 like ours.
// LoadActionReactionStats matches through a FAKEMATCH (an inner while for '#' lines; see there).
#include "Stats.h"
#include "StatsDisplayList.h"
#include "Timer.h"
#include "World.h"
#include "player.h"
#include "../Audio/AudioEngine.h"
#include "../Maths/Maths.h"
#include "../Peds/PlayerPed.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Bmx.h"
#include "../Weapons/WeaponInfo.h"
#include "../Control/gamelogic.h"
#include "../Control/cheat.h"
#include "../Control/gangwars.h"
#include "../Control/tag.h"
#include "../Control/stuntjump.h"
#include "../Peds/PedType.h"
#include "../FrontEnd/loadingscreen.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "fileMgr.h"
#include "FileLoader.h"
#include "../FrontEnd/hud.h"
#include "../Text/text.h"
#include "../Renderer/font.h"
#include "Debug.h"
#include "localisation.h"
#include <stdio.h>
#include <string.h>

extern char gString[];

sStatStruct StatsPlayerList[25] = {
    {21, 10, 1, 0},  {22, 10, 1, 0},  {64, 10, 1, 0},  {225, 10, 1, 0}, {25, 10, 1, 0}, {23, 10, 1, 0}, {160, 10, 1, 0},
    {223, 10, 1, 0}, {229, 10, 1, 0}, {230, 10, 1, 0}, {164, 0, 1, 1},  {81, 10, 0, 0}, {330, 0, 1, 1}, {170, 0, 1, 0},
    {135, 0, 1, 0},  {184, 0, 0, 0},  {186, 0, 0, 0},  {188, 0, 0, 0},  {185, 0, 0, 0}, {187, 0, 0, 0}, {189, 0, 0, 0},
    {190, 0, 0, 0},  {200, 0, 1, 0},  {233, 0, 1, 0},  {-99, 0, 0, 0},
};
sStatStruct StatsMoneyList[20] = {
    {53, 3, 0, 0},  {13, 3, 1, 0}, {14, 3, 1, 0}, {15, 3, 1, 0}, {16, 3, 1, 0}, {30, 3, 1, 0},  {31, 3, 1, 0},
    {33, 3, 1, 0},  {54, 3, 1, 0}, {55, 3, 1, 0}, {20, 3, 1, 0}, {62, 3, 1, 0}, {35, 3, 0, 0},  {37, 3, 0, 0},
    {334, 3, 0, 1}, {38, 3, 0, 0}, {39, 3, 0, 0}, {41, 3, 0, 0}, {40, 3, 0, 0}, {-99, 0, 0, 0},
};
sStatStruct StatsWeaponList[6] = {
    {328, 0, 1, 1}, {329, 0, 1, 1}, {126, 0, 1, 0}, {127, 0, 1, 0}, {128, 0, 1, 0}, {-99, 0, 0, 0},
};
sStatStruct StatsCriminalList[25] = {
    {191, 0, 0, 0}, {192, 0, 0, 0}, {182, 0, 0, 0}, {183, 0, 0, 0}, {194, 0, 0, 0}, {131, 0, 1, 0}, {132, 0, 1, 0},
    {133, 0, 1, 0}, {155, 0, 0, 0}, {217, 0, 0, 0}, {218, 0, 0, 0}, {325, 0, 1, 1}, {324, 0, 1, 1}, {120, 0, 1, 0},
    {121, 0, 1, 0}, {122, 0, 1, 0}, {123, 0, 1, 0}, {124, 0, 1, 0}, {125, 3, 1, 0}, {129, 0, 1, 0}, {130, 0, 1, 0},
    {216, 0, 1, 0}, {176, 0, 0, 0}, {177, 0, 1, 0}, {-99, 0, 0, 0},
};
sStatStruct StatsGangList[14] = {
    {323, 0, 1, 1}, {234, 0, 0, 0}, {235, 0, 0, 0}, {337, 0, 0, 1}, {236, 0, 0, 0}, {237, 0, 0, 0}, {238, 0, 0, 0},
    {163, 0, 0, 0}, {239, 0, 0, 0}, {240, 0, 0, 0}, {331, 0, 1, 1}, {332, 0, 1, 1}, {333, 0, 1, 1}, {-99, 0, 0, 0},
};
sStatStruct StatsAchievementList[50] = {
    {252, 0, 0, 1}, {253, 0, 0, 1}, {254, 0, 0, 1}, {255, 0, 0, 1}, {256, 0, 0, 1}, {257, 0, 0, 1}, {3, 7, 0, 0},
    {26, 7, 0, 0},  {4, 7, 0, 0},   {27, 7, 0, 0},  {5, 7, 0, 0},   {6, 7, 0, 0},   {7, 7, 0, 0},   {8, 7, 0, 0},
    {9, 7, 0, 0},   {28, 7, 0, 0},  {169, 0, 1, 1}, {173, 0, 1, 1}, {44, 9, 0, 0},  {29, 7, 0, 0},  {45, 9, 0, 0},
    {143, 0, 1, 1}, {144, 0, 1, 1}, {145, 0, 1, 1}, {10, 7, 1, 0},  {17, 9, 1, 0},  {11, 7, 1, 0},  {18, 9, 1, 0},
    {12, 7, 1, 0},  {19, 9, 1, 0},  {139, 7, 1, 0}, {140, 0, 1, 0}, {141, 4, 1, 0}, {142, 4, 1, 0}, {52, 9, 1, 0},
    {51, 9, 1, 0},  {156, 0, 0, 0}, {2, 7, 0, 0},   {46, 5, 0, 0},  {47, 5, 0, 0},  {205, 0, 0, 0}, {206, 0, 0, 0},
    {207, 0, 0, 0}, {208, 0, 0, 0}, {209, 0, 0, 0}, {322, 0, 1, 1}, {231, 0, 1, 1}, {243, 0, 1, 1}, {241, 0, 1, 1},
    {-99, 0, 0, 0},
};
sStatStruct StatsMissionList[87] = {
    {146, 0, 1, 0}, {147, 0, 1, 0}, {157, 0, 0, 0}, {152, 0, 0, 0}, {159, 0, 0, 0}, {153, 0, 0, 0}, {158, 0, 0, 0},
    {151, 0, 0, 0}, {149, 3, 0, 0}, {150, 0, 0, 0}, {161, 0, 0, 0}, {162, 3, 0, 0}, {210, 0, 0, 0}, {171, 0, 0, 0},
    {36, 3, 0, 0},  {213, 0, 0, 1}, {214, 0, 0, 0}, {201, 3, 0, 0}, {202, 9, 0, 0}, {154, 0, 0, 0}, {166, 0, 0, 0},
    {167, 0, 0, 1}, {168, 0, 0, 1}, {246, 9, 0, 0}, {247, 9, 0, 0}, {248, 9, 0, 0}, {249, 9, 0, 0}, {250, 9, 0, 0},
    {172, 0, 0, 0}, {48, 9, 0, 0},  {212, 9, 0, 0}, {221, 0, 0, 0}, {220, 9, 0, 0}, {219, 9, 0, 0}, {49, 9, 0, 0},
    {222, 9, 0, 0}, {174, 0, 0, 1}, {175, 0, 0, 1}, {179, 9, 0, 0}, {178, 0, 0, 0}, {211, 0, 0, 0}, {215, 0, 0, 0},
    {258, 0, 0, 0}, {259, 9, 0, 0}, {260, 0, 0, 0}, {261, 9, 0, 0}, {262, 0, 0, 0}, {263, 9, 0, 0}, {264, 0, 0, 0},
    {265, 9, 0, 0}, {266, 0, 0, 0}, {267, 9, 0, 0}, {268, 0, 0, 0}, {269, 9, 0, 0}, {270, 0, 0, 0}, {271, 9, 0, 0},
    {272, 0, 0, 0}, {273, 9, 0, 0}, {274, 0, 0, 0}, {275, 9, 0, 0}, {276, 0, 0, 0}, {277, 9, 0, 0}, {278, 0, 0, 0},
    {279, 9, 0, 0}, {280, 0, 0, 0}, {281, 9, 0, 0}, {282, 0, 0, 0}, {283, 9, 0, 0}, {284, 0, 0, 0}, {285, 9, 0, 0},
    {286, 0, 0, 0}, {287, 9, 0, 0}, {288, 0, 0, 0}, {289, 9, 0, 0}, {290, 0, 0, 0}, {291, 9, 0, 0}, {292, 0, 0, 0},
    {293, 9, 0, 0}, {294, 0, 0, 0}, {295, 9, 0, 0}, {296, 9, 0, 0}, {297, 9, 0, 0}, {298, 9, 0, 0}, {299, 9, 0, 0},
    {300, 9, 0, 0}, {301, 9, 0, 0}, {-99, 0, 0, 0},
};
sStatStruct StatsMiscList[13] = {
    {0, 0, 1, 1},   {320, 0, 1, 1}, {134, 0, 1, 0}, {136, 0, 1, 0}, {137, 0, 0, 0}, {138, 0, 1, 0}, {326, 0, 1, 1},
    {327, 0, 1, 1}, {195, 0, 0, 0}, {196, 0, 0, 0}, {197, 0, 0, 0}, {198, 0, 0, 0}, {-99, 0, 0, 0},
};

UInt32 CStats::DebugStatValue;
float CStats::StatTypesFloat[82];
Int32 CStats::StatTypesInt[223];
float CStats::StatReactionValue[59];
uint16 CStats::m_ThisStatIsABarChart;
UInt32 CStats::PedsKilledOfThisType[32];
Int32 CStats::FavoriteRadioStationList[14];
Int32 CStats::TimesMissionAttempted[100];
Int32 CStats::FavouriteVehicle[100];
Int32 CStats::FavouriteWeapon[57];
float CStats::MoneySpent[4];
float CStats::MoneyLost[4];
float CStats::BiggestWin[4];
float CStats::BiggestLoss[4];
bool CStats::bShowRespectStat;
bool CStats::bShowSexAppealStat;
bool8 CStats::bShowUpdateStats = true;
bool8 CStats::ShowChaseStatOnScreen;
Char CStats::LastMissionPassedName[8];
sStatMessageStruct CStats::StatMessage[128];
uint32 CStats::TotalNumStatMessages;
bool CStats::usingSexCheat;
bool CStats::usingRespectCheat;
UInt32 CStats::m_SprintStaminaCounter;
UInt32 CStats::m_CycleStaminaCounter;
UInt32 CStats::m_CycleSkillCounter;
UInt32 CStats::m_SwimStaminaCounter;
UInt32 CStats::m_SwimUnderWaterCounter;
UInt32 CStats::m_DrivingCounter;
UInt32 CStats::m_FlyingCounter;
UInt32 CStats::m_BoatCounter;
UInt32 CStats::m_BikeCounter;
UInt32 CStats::m_FatCounter;
UInt32 CStats::m_RunningCounter;
UInt32 CStats::m_WeaponCounter;
UInt32 CStats::m_DeathCounter;
UInt32 CStats::m_MaxHealthCounter;
UInt32 CStats::m_AddToHealthCounter;
int32 CStats::m_LastWeaponTypeFired;

void CStats::Init()
{
    Int32 i;

    CTimer::m_snTimeInMilliseconds = 0;

    for (i = 0; i < 82; i++)
        StatTypesFloat[i] = 0.0f;

    for (i = 0; i < 223; i++)
        StatTypesInt[i] = 0;

    CheckForStatsMessage(true);

    SetStatValue(24, 569.0f);
    SetStatValue(22, 100.0f);

    for (i = 0; i < 32; i++)
        PedsKilledOfThisType[i] = 0;

    for (i = 0; i < 100; i++)
        TimesMissionAttempted[i] = 0;

    memset(LastMissionPassedName, 0, 8);

    PopulateFavoriteRadioStationList();

    LoadActionReactionStats();
    LoadStatUpdateConditions();

    usingSexCheat = false;
    usingRespectCheat = false;

    m_SprintStaminaCounter = 0;
    m_CycleStaminaCounter = 0;
    m_SwimStaminaCounter = 0;
    m_DrivingCounter = 0;
    m_FlyingCounter = 0;
    m_BoatCounter = 0;
    m_BikeCounter = 0;
    m_FatCounter = 0;
    m_RunningCounter = 0;
}

char *CStats::GetStatID(UInt16 index)
{
    if (index <= 81)
        sprintf(gString, "stat_f_%d", index);
    else
        sprintf(gString, "stat_i_%d", index);

    return gString;
}

bool8 CStats::GetStatType(UInt16 index)
{
    if (index <= 81)
        return true;
    return false;
}

float CStats::GetStatValue(UInt16 index)
{
    if (index <= 81)
        return StatTypesFloat[index];
    return (float)StatTypesInt[index - 120];
}

void CStats::ModifyStat(UInt16 index, float amount)
{
    if (amount >= 0.0f)
        IncrementStat(index, amount);
    else
        DecrementStat(index, -amount);
}

void CStats::IncrementStat(UInt16 index, float amount)
{
    if (amount <= 0.0f)
        return;

    if (index <= 81)
    {
        StatTypesFloat[index] += amount;
        if (IsStatCapped(index))
            StatTypesFloat[index] = CMaths::Min(StatTypesFloat[index], 1000.0f);
    }
    else
    {
        CPlayerInfo *pPlayer = &CWorld::Players[CWorld::PlayerInFocus];

        if (index == 245)
        {
            Int32 healthNeeded = CWorld::Players[CWorld::PlayerInFocus].MaxHealth - pPlayer->pPed->m_nHealth;
            IncrementStat(335, amount);
            if (healthNeeded < amount)
                IncrementStat(21, (amount - healthNeeded) * 0.5f);
        }
        else if (index == 335)
        {
            pPlayer->TimeLastEaten = CMaths::Min(CMaths::Max(pPlayer->TimeLastEaten + amount * -0.5f, 0.0f), 36.0f);
            Int32 healthNeeded = pPlayer->MaxHealth - pPlayer->pPed->m_nHealth;
            if (amount >= healthNeeded)
            {
                amount = healthNeeded;
                pPlayer->TimeLastEaten = 0;
            }
            pPlayer->pPed->m_nHealth += amount;
            UpdateStatsAddToHealth(amount);
        }
        else
        {
            StatTypesInt[index - 120] += (Int32)amount;
            if (IsStatCapped(index))
                StatTypesInt[index - 120] = CMaths::Min(StatTypesInt[index - 120], 1000.0f);
        }
    }

    ProcessReactionStatsOnIncrement(index);
    CheckForStatsMessage(false);
}

void CStats::DecrementStat(UInt16 index, float amount)
{
    if (amount <= 0.0f)
        return;

    if (index <= 81)
    {
        StatTypesFloat[index] = CMaths::Max(StatTypesFloat[index] - amount, 0.0f);
    }
    else
    {
        StatTypesInt[index - 120] -= (Int32)amount;
        StatTypesInt[index - 120] = CMaths::Max(StatTypesInt[index - 120], 0.0f);
    }

    ProcessReactionStatsOnDecrement(index);
    CheckForStatsMessage(false);
}

void CStats::SetNewRecordStat(UInt16 index, float NewLevel)
{
    SetStatValue(index, CMaths::Max(GetStatValue(index), NewLevel));
}

void CStats::SetStatValue(UInt16 index, float NewValue)
{
    if (index <= 81)
    {
        StatTypesFloat[index] = NewValue;
        CheckForStatsMessage(false);
    }
    else
    {
        // Through Int16: where an integer reaches here inlined (RegisterFastestTime's first SetStatValue), the
        // original stores it sign-extended from 16 bits (sxth), which only an int16 conversion folds to.
        StatTypesInt[index - 120] = (Int16)NewValue;
        CheckForStatsMessage(false);
    }
}

uint8 CStats::GetTimesMissionAttempted(UInt8 MissionNumber)
{
    return TimesMissionAttempted[MissionNumber];
}

void CStats::RegisterMissionAttempted(UInt8 MissionNumber)
{
    if (TimesMissionAttempted[MissionNumber] != -1)
        TimesMissionAttempted[MissionNumber]++;
}

void CStats::RegisterMissionPassed(UInt8 MissionNumber)
{
    TimesMissionAttempted[MissionNumber] = -1;
}

void CStats::RegisterFastestTime(Int32 StatIndex, Int32 NewTime)
{
    if (!GetStatValue(StatIndex))
        SetStatValue(StatIndex, NewTime);
    else
        SetStatValue(StatIndex, CMaths::Min(GetStatValue(StatIndex), NewTime));
}

void CStats::RegisterBestPosition(Int32 StatIndex, Int32 NewPosition)
{
    if (!GetStatValue(StatIndex))
        SetStatValue(StatIndex, NewPosition);
    else
        SetStatValue(StatIndex, CMaths::Min(GetStatValue(StatIndex), NewPosition));
}

bool8 CStats::PopulateFavoriteRadioStationList()
{
    bool8 bStillZero = true;
    Int32 *pStationListenTimes = AudioEngine.GetRadioStationListenTimes();

    for (Int32 i = 0; i < 14; i++)
    {
        FavoriteRadioStationList[i] = pStationListenTimes[i];
        if (FavoriteRadioStationList[i] != 0)
            bStillZero = false;
    }

    return bStillZero;
}

float CStats::GetFavoriteRadioStationList(Int32 station)
{
    return 0.0f;
}

Int32 *CStats::GetFullFavoriteRadioStationList()
{
    return FavoriteRadioStationList;
}

Int32 CStats::FindMostFavoriteRadioStation()
{
    Int32 MaxListenTime = 0;
    Int32 FavouriteStation = 1;

    for (Int32 i = 1; i < 13; i++)
    {
        if (FavoriteRadioStationList[i] > MaxListenTime)
        {
            MaxListenTime = FavoriteRadioStationList[i];
            FavouriteStation = i;
        }
    }

    return FavouriteStation;
}

Int32 CStats::FindLeastFavoriteRadioStation()
{
    Int32 MinListenTime = FavoriteRadioStationList[1];
    Int32 LeastFavouriteStation = 1;

    for (Int32 i = 2; i < 12; i++)
    {
        if (FavoriteRadioStationList[i] < MinListenTime)
        {
            MinListenTime = FavoriteRadioStationList[i];
            LeastFavouriteStation = i;
        }
    }

    return LeastFavouriteStation;
}

GxtChar *CStats::FindCriminalRatingString()
{
    Int32 CriminalRating;

    CriminalRating = FindCriminalRatingNumber();

    if (CriminalRating < 0)
    {
        if (CriminalRating > -500)
            return TheText.Get("RATNG53");
        else if (CriminalRating > -2000)
            return TheText.Get("RATNG54");
        else if (CriminalRating > -4000)
            return TheText.Get("RATNG55");
        else if (CriminalRating > -6000)
            return TheText.Get("RATNG56");
        else
            return TheText.Get("RATNG57");
    }
    else
    {
        if (CriminalRating < 20)
            return TheText.Get("RATNG1");
        else if (CriminalRating < 50)
            return TheText.Get("RATNG2");
        else if (CriminalRating < 75)
            return TheText.Get("RATNG3");
        else if (CriminalRating < 100)
            return TheText.Get("RATNG4");
        else if (CriminalRating < 120)
            return TheText.Get("RATNG5");
        else if (CriminalRating < 150)
            return TheText.Get("RATNG6");
        else if (CriminalRating < 200)
            return TheText.Get("RATNG7");
        else if (CriminalRating < 240)
            return TheText.Get("RATNG8");
        else if (CriminalRating < 270)
            return TheText.Get("RATNG9");
        else if (CriminalRating < 300)
            return TheText.Get("RATNG10");
        else if (CriminalRating < 335)
            return TheText.Get("RATNG11");
        else if (CriminalRating < 370)
            return TheText.Get("RATNG12");
        else if (CriminalRating < 400)
            return TheText.Get("RATNG13");
        else if (CriminalRating < 450)
            return TheText.Get("RATNG14");
        else if (CriminalRating < 500)
            return TheText.Get("RATNG15");
        else if (CriminalRating < 550)
            return TheText.Get("RATNG16");
        else if (CriminalRating < 600)
            return TheText.Get("RATNG17");
        else if (CriminalRating < 610)
            return TheText.Get("RATNG18");
        else if (CriminalRating < 650)
            return TheText.Get("RATNG19");
        else if (CriminalRating < 700)
            return TheText.Get("RATNG20");
        else if (CriminalRating < 850)
            return TheText.Get("RATNG21");
        else if (CriminalRating < 1000)
            return TheText.Get("RATNG22");
        else if (CriminalRating < 1005)
            return TheText.Get("RATNG23");
        else if (CriminalRating < 1150)
            return TheText.Get("RATNG24");
        else if (CriminalRating < 1300)
        {
            if (GetStatValue(133) > 0)
                return TheText.Get("RATNG25");
            else
                return TheText.Get("RATNG24");
        }
        else if (CriminalRating < 1500)
            return TheText.Get("RATNG26");
        else if (CriminalRating < 1700)
            return TheText.Get("RATNG27");
        else if (CriminalRating < 2000)
            return TheText.Get("RATNG28");
        else if (CriminalRating < 2100)
            return TheText.Get("RATNG29");
        else if (CriminalRating < 2300)
            return TheText.Get("RATNG30");
        else if (CriminalRating < 2500)
            return TheText.Get("RATNG31");
        else if (CriminalRating < 2750)
            return TheText.Get("RATNG32");
        else if (CriminalRating < 3000)
            return TheText.Get("RATNG33");
        else if (CriminalRating < 3500)
            return TheText.Get("RATNG34");
        else if (CriminalRating < 4000)
            return TheText.Get("RATNG35");
        else if (CriminalRating < 5000)
            return TheText.Get("RATNG36");
        else if (CriminalRating < 7500)
            return TheText.Get("RATNG37");
        else if (CriminalRating < 10000)
            return TheText.Get("RATNG38");
        else if (CriminalRating < 20000)
            return TheText.Get("RATNG39");
        else if (CriminalRating < 30000)
            return TheText.Get("RATNG40");
        else if (CriminalRating < 40000)
            return TheText.Get("RATNG41");
        else if (CriminalRating < 50000)
            return TheText.Get("RATNG42");
        else if (CriminalRating < 65000)
            return TheText.Get("RATNG43");
        else if (CriminalRating < 80000)
            return TheText.Get("RATNG44");
        else if (CriminalRating < 100000)
            return TheText.Get("RATNG45");
        else if (CriminalRating < 150000)
            return TheText.Get("RATNG46");
        else if (CriminalRating < 200000)
            return TheText.Get("RATNG47");
        else if (CriminalRating < 300000)
            return TheText.Get("RATNG48");
        else if (CriminalRating < 375000)
            return TheText.Get("RATNG49");
        else if (CriminalRating < 500000)
        {
            Int32 FlightHours = GetStatValue(169) / 60000.0f / 60.0f;
            if (FlightHours > 10)
                return TheText.Get("RATNG50");
            else
                return TheText.Get("RATNG49");
        }
        else if (CriminalRating < 1000000)
            return TheText.Get("RATNG51");
        else if (CWorld::Players[CWorld::PlayerInFocus].DisplayScore > 10000000)
            return TheText.Get("RATNG52");
        else
            return TheText.Get("RATNG51");
    }
}

Int32 CStats::FindCriminalRatingNumber()
{
    Int32 rating = GetStatValue(177) - GetStatValue(133) * 3 - GetStatValue(135) * 3 + GetStatValue(124) * 30 +
                   GetStatValue(151) + GetStatValue(152) + GetStatValue(158) * 10 + GetStatValue(159) * 10 +
                   GetStatValue(153) + CWorld::Players[CWorld::PlayerInFocus].Score / 5000;

    if (CCheat::m_bHasPlayerCheated || GetStatValue(137) > 0)
    {
        rating -= GetStatValue(137) * 10;
        rating = MAX(rating, -10000);
    }
    else if (rating <= 0)
        rating = 0;

    if (GetStatValue(126) > 100)
        rating += GetStatValue(128) / GetStatValue(126) * 500.0f;

    if (GetStatValue(1) != 0)
        rating += GetStatValue(0) / GetStatValue(1) * 1000.0f;

    return rating;
}

float CStats::GetPercentageProgress()
{
    float Percentage;

    if (GetStatValue(1) == 0.0f)
        Percentage = 0.0f;
    else
        Percentage = GetStatValue(0) * 100.0f / GetStatValue(1);

    Percentage = MIN(Percentage, 100.0f);
    return Percentage;
}

// Each of ConstructStatLine's lines keeps its locals, its index check and its BuildStatLine on one source line in
// the original (they're macros there; the DWARF doesn't keep their names or bodies, these are reconstructions).
#define STAT_HEADING_LINE() \
    if (Index == LineID) \
    { \
        BuildStatLine(gString, NULL, 0, NULL, 0); \
        return 0; \
    } \
    Index++
#define STAT_TEXT_LINE(key) \
    if (Index == LineID) \
    { \
        gGxtString[0] = 0; \
        GxtCharStrcpy(gGxtString2, TheText.Get(key)); \
        return 0; \
    } \
    Index++
#define STAT_NUMBER_LINE(type, value, format) \
    if (Index == LineID) \
    { \
        type num = value; \
        BuildStatLine(gString, &num, format, NULL, 0); \
        return 0; \
    } \
    Index++
#define STAT_TWO_NUMBER_LINE(value1, value2, kind) \
    if (Index == LineID) \
    { \
        int32 num1 = value1; \
        int32 num2 = value2; \
        BuildStatLine(gString, &num1, 0, &num2, kind); \
        return 0; \
    } \
    Index++

Int32 CStats::ConstructStatLine(Int32 LineID, uint8 CurrentCategory)
{
    Int32 Index = 0;
    sStatStruct *pCurrent_category;

    switch (CurrentCategory)
    {
    case 0:
        pCurrent_category = StatsPlayerList;
        break;
    case 1:
        pCurrent_category = StatsMoneyList;
        break;
    case 2:
        pCurrent_category = StatsWeaponList;
        break;
    case 3:
        pCurrent_category = StatsCriminalList;
        break;
    case 4:
        pCurrent_category = StatsGangList;
        break;
    case 5:
        pCurrent_category = StatsAchievementList;
        break;
    case 6:
        pCurrent_category = StatsMissionList;
        break;
    default:
        pCurrent_category = StatsMiscList;
        break;
    }

    uint16 co = 0;
    while (pCurrent_category[co].stat_num != -99)
    {
        if (pCurrent_category[co].show || GetStatValue(pCurrent_category[co].stat_num) > 0.0f)
        {
            int stat_num = pCurrent_category[co].stat_num;

            if (stat_num < 10)
                sprintf(gString, "STAT00%d", stat_num);
            else if (stat_num < 100)
                sprintf(gString, "STAT0%d", stat_num);
            else
                sprintf(gString, "STAT%d", stat_num);

            if (SafeToShowThisStat(pCurrent_category[co].stat_num))
            {
                m_ThisStatIsABarChart = 0;

                if (!pCurrent_category[co].details)
                {
                    switch (pCurrent_category[co].type)
                    {
                    case 10:
                        m_ThisStatIsABarChart = stat_num;
                        STAT_NUMBER_LINE(int32, GetStatValue(stat_num), 0);
                        break;
                    case 5:
                        STAT_NUMBER_LINE(int32, GetStatValue(stat_num), 5);
                        break;
                    case 3:
                        STAT_NUMBER_LINE(float, GetStatValue(stat_num), 3);
                        break;
                    case 4:
                        STAT_NUMBER_LINE(int32, GetStatValue(stat_num), 4);
                        break;
                    case 9:
                        STAT_TWO_NUMBER_LINE(ConvertToMins(GetStatValue(stat_num)),
                                             ConvertToSecs(GetStatValue(stat_num)), 1);
                        break;
                    case 1:
                        STAT_NUMBER_LINE(float, GetStatValue(stat_num), 1);
                        break;
                    case 6:
                        STAT_NUMBER_LINE(float, GetStatValue(stat_num), 6);
                        break;
                    case 7:
                        if (CLocalisation::Metric())
                        {
                            STAT_NUMBER_LINE(float, GetStatValue(stat_num), 7);
                        }
                        else
                        {
                            STAT_NUMBER_LINE(float, GetStatValue(stat_num), 8);
                        }
                        break;
                    default:
                        STAT_NUMBER_LINE(int32, GetStatValue(stat_num), 0);
                        break;
                    }
                }
                else
                {
                    switch (stat_num)
                    {
                    case 252:
                    case 253:
                    case 254:
                    case 255:
                    case 256:
                    case 257:
                        if (GetStatValue(stat_num) > 0.0f)
                            STAT_NUMBER_LINE(float, GetStatValue(stat_num), 2);
                        break;
                    case 164:
                        STAT_NUMBER_LINE(int32, CWorld::Players[0].pPed->m_nArmour, 0);
                        break;
                    case 0:
                        STAT_NUMBER_LINE(float, GetPercentageProgress(), 2);
                        break;
                    case 322:
                        STAT_TWO_NUMBER_LINE(CTagManager::GetNumTagged(), CTagManager::GetNumTags(), 0);
                        break;
                    case 213:
                        STAT_TWO_NUMBER_LINE(GetStatValue(213), 30, 0);
                        break;
                    case 174:
                        STAT_TWO_NUMBER_LINE(GetStatValue(174), 12, 0);
                        break;
                    case 175:
                        STAT_TWO_NUMBER_LINE(GetStatValue(175), 25, 0);
                        break;
                    case 231:
                        STAT_TWO_NUMBER_LINE(GetStatValue(231), GetStatValue(232), 0);
                        break;
                    case 243:
                        STAT_TWO_NUMBER_LINE(GetStatValue(243), GetStatValue(244), 0);
                        break;
                    case 144:
                        STAT_TWO_NUMBER_LINE(GetStatValue(144), CStuntJumpManager::GetNumStuntJumps(), 0);
                        break;
                    case 145:
                        STAT_TWO_NUMBER_LINE(GetStatValue(145), CStuntJumpManager::GetNumStuntJumps(), 0);
                        break;
                    case 241:
                        STAT_TWO_NUMBER_LINE(GetStatValue(241), GetStatValue(242), 0);
                        break;
                    case 320:
                    {
                        Int32 Minutes, Hours;
                        Minutes = CTimer::GetTimeInMilliseconds() / 60000;
                        Hours = CTimer::GetTimeInMilliseconds() / 3600000;
                        Minutes = Minutes % 60;
                        STAT_TWO_NUMBER_LINE(Hours, Minutes, 1);
                        break;
                    }
                    case 334:
                    {
                        float MoneyLostGambling;
                        MoneyLostGambling = GetStatValue(35) - GetStatValue(37);
                        if (MoneyLostGambling < 0.0f)
                            MoneyLostGambling = 0.0f;
                        STAT_NUMBER_LINE(float, MoneyLostGambling, 3);
                        break;
                    }
                    case 323:
                    {
                        Int32 LeastFavoriteGang = 0;
                        Int32 LeastFavoriteGangCount = 0;
                        for (int32 C = PEDTYPE_GANG1; C <= PEDTYPE_GANG8; C++)
                        {
                            if (PedsKilledOfThisType[C] > LeastFavoriteGangCount)
                            {
                                LeastFavoriteGangCount = PedsKilledOfThisType[C];
                                LeastFavoriteGang = C;
                            }
                        }

                        if (LeastFavoriteGang != 0)
                        {
                            STAT_HEADING_LINE();

                            switch (LeastFavoriteGang)
                            {
                            case PEDTYPE_GANG1:
                                STAT_TEXT_LINE("ST_GNG0");
                                break;
                            case PEDTYPE_GANG2:
                                STAT_TEXT_LINE("ST_GNG1");
                                break;
                            case PEDTYPE_GANG3:
                                STAT_TEXT_LINE("ST_GNG2");
                                break;
                            case PEDTYPE_GANG4:
                                STAT_TEXT_LINE("ST_GNG3");
                                break;
                            case PEDTYPE_GANG5:
                                STAT_TEXT_LINE("ST_GNG4");
                                break;
                            case PEDTYPE_GANG6:
                                STAT_TEXT_LINE("ST_GNG5");
                                break;
                            case PEDTYPE_GANG7:
                                STAT_TEXT_LINE("ST_GNG6");
                                break;
                            case PEDTYPE_GANG8:
                                STAT_TEXT_LINE("ST_GNG7");
                                break;
                            }
                        }
                        break;
                    }
                    case 324:
                        STAT_NUMBER_LINE(int32,
                                         PedsKilledOfThisType[PEDTYPE_GANG1] + PedsKilledOfThisType[PEDTYPE_GANG2] +
                                             PedsKilledOfThisType[PEDTYPE_GANG3] + PedsKilledOfThisType[PEDTYPE_GANG4] +
                                             PedsKilledOfThisType[PEDTYPE_GANG5] + PedsKilledOfThisType[PEDTYPE_GANG6] +
                                             PedsKilledOfThisType[PEDTYPE_GANG7] + PedsKilledOfThisType[PEDTYPE_GANG8] +
                                             PedsKilledOfThisType[PEDTYPE_GANG9],
                                         0);
                        break;
                    case 337:
                        STAT_NUMBER_LINE(float, CGangWars::TerritoryUnderControlPercentage * 100.0f, 2);
                        break;
                    case 325:
                        STAT_NUMBER_LINE(int32, PedsKilledOfThisType[PEDTYPE_CRIMINAL], 0);
                        break;
                    case 143:
                        STAT_HEADING_LINE();
                        switch ((Int32)GetStatValue(143))
                        {
                        case 1:
                            STAT_TEXT_LINE("INSTUN");
                            break;
                        case 2:
                            STAT_TEXT_LINE("PRINST");
                            break;
                        case 3:
                            STAT_TEXT_LINE("DBINST");
                            break;
                        case 4:
                            STAT_TEXT_LINE("DBPINS");
                            break;
                        case 5:
                            STAT_TEXT_LINE("TRINST");
                            break;
                        case 6:
                            STAT_TEXT_LINE("PRTRST");
                            break;
                        case 7:
                            STAT_TEXT_LINE("QUINST");
                            break;
                        case 8:
                            STAT_TEXT_LINE("PQUINS");
                            break;
                        default:
                            STAT_TEXT_LINE("NOSTUC");
                            break;
                        }
                        break;
                    case 169:
                    {
                        Int32 FlightHours, FlightMinutes;
                        FlightMinutes = GetStatValue(169) / 60000.0f;
                        FlightHours = FlightMinutes / 60;
                        FlightMinutes = FlightMinutes % 60;
                        STAT_TWO_NUMBER_LINE(FlightHours, FlightMinutes, 1);
                        break;
                    }
                    case 173:
                    {
                        Int32 FlightMinutes, FlightHours;
                        FlightMinutes = GetStatValue(173) / 60000.0f;
                        FlightHours = FlightMinutes / 60;
                        FlightMinutes = FlightMinutes % 60;
                        if (FlightHours > 0 || FlightMinutes > 0)
                            STAT_TWO_NUMBER_LINE(FlightHours, FlightMinutes, 1);
                        break;
                    }
                    case 330:
                    {
                        Int32 FlightMinutes, FlightHours;
                        FlightMinutes = GetStatValue(169) / 60000.0f;
                        FlightHours = FlightMinutes / 60;
                        FlightMinutes = FlightMinutes % 60;

                        if (FlightHours > 0 || FlightMinutes >= 5)
                        {
                            STAT_HEADING_LINE();
                        }

                        if (FlightHours < 1 && FlightMinutes < 5)
                        {
                        }
                        else if (FlightHours < 1 && FlightMinutes < 10)
                        {
                            STAT_TEXT_LINE("ST_PR01");
                        }
                        else if (FlightHours < 1 && FlightMinutes < 20)
                        {
                            STAT_TEXT_LINE("ST_PR02");
                        }
                        else if (FlightHours < 1 && FlightMinutes < 30)
                        {
                            STAT_TEXT_LINE("ST_PR03");
                        }
                        else if (FlightHours < 2 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR04");
                        }
                        else if (FlightHours < 2 && FlightMinutes < 30)
                        {
                            STAT_TEXT_LINE("ST_PR05");
                        }
                        else if (FlightHours < 3 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR06");
                        }
                        else if (FlightHours < 3 && FlightMinutes < 30)
                        {
                            STAT_TEXT_LINE("ST_PR07");
                        }
                        else if (FlightHours < 4 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR08");
                        }
                        else if (FlightHours < 4 && FlightMinutes < 30)
                        {
                            STAT_TEXT_LINE("ST_PR09");
                        }
                        else if (FlightHours < 5 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR10");
                        }
                        else if (FlightHours < 6 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR11");
                        }
                        else if (FlightHours < 11 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR12");
                        }
                        else if (FlightHours < 21 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR13");
                        }
                        else if (FlightHours < 26 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR14");
                        }
                        else if (FlightHours < 31 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR15");
                        }
                        else if (FlightHours < 50 && FlightMinutes < 2)
                        {
                            STAT_TEXT_LINE("ST_PR16");
                        }
                        else if (FlightHours < 51 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR17");
                        }
                        else if (FlightHours < 101 && FlightMinutes < 0)
                        {
                            STAT_TEXT_LINE("ST_PR18");
                        }
                        else
                        {
                            STAT_TEXT_LINE("ST_PR19");
                        }
                        break;
                    }
                    case 326:
                    {
                        bool8 no_pref = PopulateFavoriteRadioStationList();
                        if (!no_pref)
                        {
                            STAT_HEADING_LINE();
                            {
                                char KeyName[8];
                                AudioEngine.GetRadioStationNameKey(FindMostFavoriteRadioStation(), KeyName);
                                STAT_TEXT_LINE(KeyName);
                            }
                        }
                        break;
                    }
                    case 327:
                    {
                        bool8 no_pref = PopulateFavoriteRadioStationList();
                        if (!no_pref)
                        {
                            STAT_HEADING_LINE();
                            {
                                char KeyName[8];
                                AudioEngine.GetRadioStationNameKey(FindLeastFavoriteRadioStation(), KeyName);
                                STAT_TEXT_LINE(KeyName);
                            }
                        }
                        break;
                    }
                    case 328:
                    {
                        uint16 CurrentWeaponType;
                        if (FindPlayerPed(-1))
                            CurrentWeaponType = FindPlayerPed(-1)->GetWeapon()->GetWeaponType();
                        else
                            CurrentWeaponType = 0;

                        if (CurrentWeaponType == WEAPONTYPE_TEC9)
                            CurrentWeaponType = WEAPONTYPE_MICRO_UZI;

                        if (CurrentWeaponType >= WEAPONTYPE_PISTOL && CurrentWeaponType <= WEAPONTYPE_TEC9)
                        {
                            uint8 CurrentWeaponTypeDisplay = CurrentWeaponType - WEAPONTYPE_PISTOL + 1;
                            STAT_NUMBER_LINE(int32, GetStatValue(CurrentWeaponTypeDisplay + 68), 0);

                            if (FindPlayerPed(-1) && FindPlayerPed(-1)->GetWeapon()->GetWeaponType() == WEAPONTYPE_TEC9)
                                CurrentWeaponTypeDisplay = 11;

                            if (CurrentWeaponTypeDisplay < 10)
                                sprintf(gString, "STWE00%d", CurrentWeaponTypeDisplay);
                            else if (CurrentWeaponTypeDisplay < 100)
                                sprintf(gString, "STWE0%d", CurrentWeaponTypeDisplay);
                            else
                                sprintf(gString, "STWE%d", CurrentWeaponTypeDisplay);
                            STAT_TEXT_LINE(gString);
                        }
                        break;
                    }
                    case 329:
                        STAT_HEADING_LINE();
                        for (uint16 lwt = 0; lwt < 10; lwt++)
                        {
                            if (lwt + 1 < 10)
                                sprintf(gString, "STWE00%d", lwt + 1);
                            else
                                sprintf(gString, "STWE0%d", lwt + 1);

                            if (FindPlayerPed(-1))
                            {
                                switch (FindPlayerPed(-1)->GetWeaponSkill((eWeaponType)(lwt + WEAPONTYPE_PISTOL)))
                                {
                                case WEAPONSKILL_STD:
                                    strcpy(gString2, "WS_STD");
                                    break;
                                case WEAPONSKILL_PRO:
                                    strcpy(gString2, "WS_PRO");
                                    break;
                                default:
                                    strcpy(gString2, "WS_POOR");
                                    break;
                                }
                            }

                            if (Index == LineID)
                            {
                                GxtCharStrcpy(gGxtString, TheText.Get(gString));
                                GxtCharStrcpy(gGxtString2, TheText.Get(gString2));
                                return 0;
                            }
                            Index++;
                        }
                        break;
                    case 331:
                    case 332:
                    case 333:
                    {
                        Int32 Gang = stat_num - 331;
                        Int32 GangStrength = CGangWars::GangRatingStrength[Gang];
                        if (CGangWars::GangRatings[Gang] >= 0)
                        {
                            sprintf(gString2, "ST_GNG%d", CGangWars::GangRatings[Gang]);
                            sprintf(gString, "ST_LAB%d", Gang);
                            {
                                GxtChar *LabelString = TheText.Get(gString);
                                if (Index == LineID)
                                {
                                    GxtCharStrcpy(gGxtString, LabelString);
                                    GxtCharStrcpy(gGxtString2, TheText.Get(gString2));
                                    return 0;
                                }
                                Index++;
                                sprintf(gString, "%d", GangStrength);
                                AsciiToGxtChar(gString, gGxtString2);
                                if (Index == LineID)
                                {
                                    gGxtString[0] = 0;
                                    GxtCharStrcpy(gGxtString2, gGxtString2);
                                    return 0;
                                }
                                Index++;
                            }
                        }
                        break;
                    }
                    }
                }
            }
        }
        co++;
    }

    return Index;
}

#undef STAT_HEADING_LINE
#undef STAT_TEXT_LINE
#undef STAT_NUMBER_LINE
#undef STAT_TWO_NUMBER_LINE

void CStats::BuildStatLine(char *TEXT, void *NumberPtr, Int32 bNumberIsFloat, void *NumberPtr2, int32 Type)
{
    Int32 inum1, inum2;
    float fnum1, fnum2;

    if (TEXT == NULL)
        return;

    gString2[0] = '\0';

    if (Type == 1)
    {
        Int32 n1 = *(Int32 *)NumberPtr;
        Int32 n2 = *(Int32 *)NumberPtr2;
        if (n2 < 10)
        {
            sprintf(gString2, "%d:0%d", n1, n2);
        }
        else
        {
            sprintf(gString2, "%d:%d", n1, n2);
        }
    }
    else if (NumberPtr2 != NULL)
    {
        switch (bNumberIsFloat)
        {
        case 0:
            inum1 = *(Int32 *)NumberPtr;
            inum2 = *(Int32 *)NumberPtr2;
            sprintf(gString2, " %d %s %d", inum1, GxtCharToAscii(TheText.Get("FEST_OO"), 0), inum2);
            break;
        case 1:
            fnum1 = *(float *)NumberPtr;
            fnum2 = *(float *)NumberPtr2;
            sprintf(gString2, "%.2f %s %.2f", fnum1, GxtCharToAscii(TheText.Get("FEST_OO"), 0), fnum2);
            break;
        case 3:
            fnum1 = *(float *)NumberPtr;
            fnum2 = *(float *)NumberPtr2;
            sprintf(gString2, "$%.2f %s $%.2f", fnum1, GxtCharToAscii(TheText.Get("FEST_OO"), 0), fnum2);
            break;
        }
    }
    else if (NumberPtr != NULL)
    {
        switch (bNumberIsFloat)
        {
        case 0:
            inum1 = *(Int32 *)NumberPtr;
            sprintf(gString2, "%d", inum1);
            break;
        case 1:
            fnum1 = *(float *)NumberPtr;
            sprintf(gString2, "%.2f", fnum1);
            break;
        case 2:
            fnum1 = *(float *)NumberPtr;
            sprintf(gString2, "%0.2f%%", fnum1);
            break;
        case 4:
            inum1 = *(Int32 *)NumberPtr;
            sprintf(gString2, "%d|", inum1);
            break;
        case 5:
            inum1 = *(Int32 *)NumberPtr;
            if (CLocalisation::Metric())
                sprintf(gString2, "%dkgs", (Int32)(inum1 * 0.4536f));
            else
                sprintf(gString2, "%dlbs", inum1);
            break;
        case 3:
            fnum1 = *(float *)NumberPtr;
            sprintf(gString2, "$%.2f", fnum1);
            break;
        case 7:
            fnum1 = *(float *)NumberPtr;
            sprintf(gString2, "%.2f m", fnum1);
            break;
        case 8:
            fnum1 = *(float *)NumberPtr;
            sprintf(gString2, "%.2f ft", fnum1 / 0.3f);
            break;
        case 6:
            fnum1 = *(float *)NumberPtr;
            sprintf(gString2, "%.2f %s", fnum1, GxtCharToAscii(TheText.Get("ST_MILE"), 0));
            break;
        case 9:
            inum1 = *(Int32 *)NumberPtr;
            sprintf(gString2, "%d %s", inum1, GxtCharToAscii(TheText.Get("ST_SECS"), 0));
            break;
        }
    }

    GxtCharStrcpy(gGxtString, TheText.Get(TEXT));

    CFont::FilterOutTokensFromString(gGxtString);

    AsciiToGxtChar(gString2, gGxtString2);
}

Int32 CStats::ConvertToMins(Int32 TimeInSecs)
{
    Int32 theCurrentTime = 0;

    while (TimeInSecs >= 60)
    {
        TimeInSecs -= 60;
        theCurrentTime++;
    }

    return theCurrentTime;
}

Int32 CStats::ConvertToSecs(Int32 TimeInSecs)
{
    while (TimeInSecs >= 60)
        TimeInSecs -= 60;

    return ABS(TimeInSecs);
}

bool8 CStats::SafeToShowThisStat(uint8 index)
{
    if (CLocalisation::GermanGame())
    {
        switch (index)
        {
        case 205:
        case 206:
        case 207:
        case 208:
        case 209:
        case 167:
        case 168:
        case 177:
            return false;
        }
    }
    return true;
}

void CStats::ProcessReactionStatsOnIncrement(UInt8 index)
{
    switch (index)
    {
    case 165:
        if (GetStatValue(165) > 1000.0f)
            IncrementStat(21, GetStatValue(165) - 1000.0f);
        break;
    case 22:
    case 225:
        if (GetStatValue(165) < 0.0f)
            DecrementStat(21, 23.0f);
        break;
    }
}

bool8 CStats::CheckForThreshold(float *stored_value, float new_value)
{
    if (*stored_value + 40.0f < new_value || *stored_value - 40.0f > new_value)
    {
        *stored_value = new_value;
        return true;
    }
    return false;
}

bool8 CStats::IsStatCapped(UInt16 index)
{
    switch (index)
    {
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 65:
    case 66:
    case 67:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 80:
    case 160:
    case 164:
    case 165:
    case 223:
    case 225:
    case 229:
    case 230:
    case 233:
    case 241:
    case 242:
    case 243:
    case 244:
        return true;
    }
    return false;
}

void CStats::ProcessReactionStatsOnDecrement(UInt8 index)
{
    switch (index)
    {
    case 165:
        if (GetStatValue(165) < 0.0f)
            DecrementStat(21, 23.0f);
        break;
    }
}

void CStats::DisplayScriptStatUpdateMessage(bool8 IncOrDec, UInt32 StatIndex, float fValue)
{
    if (!bShowUpdateStats)
        return;

    if (IsStatCapped(StatIndex) && GetStatValue(StatIndex) >= 1000.0f)
        return;

    switch (StatIndex)
    {
    case 64:
        CHud::SetHelpMessageStatUpdate(IncOrDec, StatIndex, fValue, 1000.0f);
        break;
    case 252:
    case 253:
    case 254:
    case 255:
    case 256:
    case 257:
        CHud::SetHelpMessageStatUpdate(IncOrDec, StatIndex, fValue, 100.0f);
        break;
    case 210:
        CHud::SetHelpMessageStatUpdate(IncOrDec, StatIndex, fValue, 10.0f);
        break;
    case 336:
        if (FindPlayerPed(-1))
            CHud::SetHelpMessageStatUpdate(
                IncOrDec, StatIndex, fValue,
                MIN(FindMaxNumberOfGroupMembers(), FindPlayerPed(-1)->GetPlayerData()->m_nScriptLimitToGangSize));
        break;
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 81:
    case 160:
    case 164:
    case 165:
    case 223:
    case 225:
    case 229:
    case 230:
    case 233:
        if (fValue > 1.0f)
            CHud::SetHelpMessageStatUpdate(IncOrDec, StatIndex, fValue, 1000.0f);
        break;
    }
}

void CStats::CheckForStatsMessage(bool bInitialize)
{
    if (!bShowUpdateStats)
        return;

    for (uint32 c = 0; c < 128 && c < TotalNumStatMessages; c++)
    {
        if (StatMessage[c].processed)
            continue;

        if (StatMessage[c].condition)
        {
            if (GetStatValue(StatMessage[c].stat_num) >= StatMessage[c].value)
            {
                StatMessage[c].processed = true;

                for (uint32 ndxToggle = 0; ndxToggle < 128 && ndxToggle < TotalNumStatMessages; ndxToggle++)
                {
                    if (c != ndxToggle && StatMessage[c].stat_num == StatMessage[ndxToggle].stat_num &&
                        StatMessage[c].value == StatMessage[ndxToggle].value)
                    {
                        if (StatMessage[c].condition != StatMessage[ndxToggle].condition)
                            StatMessage[ndxToggle].processed = false;
                    }
                }

                if (!bInitialize)
                    CHud::SetHelpMessage(StatMessage[c].TextLabel, TheText.Get(StatMessage[c].TextLabel), false, false,
                                         false, 0);
            }
        }
        else
        {
            if (GetStatValue(StatMessage[c].stat_num) <= StatMessage[c].value)
            {
                StatMessage[c].processed = true;

                for (uint32 ndxToggle = 0; ndxToggle < 128 && ndxToggle < TotalNumStatMessages; ndxToggle++)
                {
                    if (c != ndxToggle && StatMessage[c].stat_num == StatMessage[ndxToggle].stat_num &&
                        StatMessage[c].value == StatMessage[ndxToggle].value)
                    {
                        if (StatMessage[c].condition != StatMessage[ndxToggle].condition)
                            StatMessage[ndxToggle].processed = false;
                    }
                }

                if (!bInitialize)
                    CHud::SetHelpMessage(StatMessage[c].TextLabel, TheText.Get(StatMessage[c].TextLabel), false, false,
                                         false, 0);
            }
        }
    }
}

void CStats::LoadStatUpdateConditions()
{
    char name[80];
    char cond[9];
    char textid[8];
    float value = 0.0f;
    int32 num = 0;
    uint32 c;
    char *pLine;

    CFileMgr::SetDir("");
    u_native fid = CFileMgr::OpenFile("DATA\\STATDISP.DAT", "rb");

    TotalNumStatMessages = 0;
    c = 0;

    while ((pLine = CFileLoader::LoadLine(fid)) != NULL)
    {
        if (*pLine != '#' && *pLine != '\0')
        {
            sscanf(pLine, "%d %s %s %f %s", &num, name, cond, &value, textid);

            StatMessage[c].stat_num = num;

            if (!strcmp(cond, "lessthan"))
            {
                StatMessage[c].condition = 0;
                StatMessage[c].processed = true;
            }
            else if (!strcmp(cond, "morethan"))
            {
                StatMessage[c].condition = 1;
                StatMessage[c].processed = false;
            }

            StatMessage[c].value = value;
            strcpy(StatMessage[c].TextLabel, textid);

            c++;
        }
    }

    TotalNumStatMessages = c;

    CFileMgr::CloseFile(fid);
}

void CStats::LoadActionReactionStats()
{
    char name[80];
    float value = 0.0f;
    int32 num = 0;
    char *pLine;

    CFileMgr::SetDir("");
    u_native fid = CFileMgr::OpenFile("DATA\\AR_STATS.DAT", "rb");

    uint32 c_num = 0;
    while ((pLine = CFileLoader::LoadLine(fid)) != NULL)
    {
        // FAKEMATCH: the line table has one LoadLine call (line 2062) and the '#'/'\0' test on one line (2064),
        // but the original's '#' edge is an inner loop's (branch weights put '#' first and the body above the
        // test); a source variable whose value differs on the '\0' path (LoopSimplify's separateNestedLoop) is
        // the likely cause, not found (#675)
        while (*pLine == '#')
        {
            pLine = CFileLoader::LoadLine(fid);
            if (pLine == NULL)
                goto done;
        }
        if (*pLine == '\0')
            continue;
        sscanf(pLine, "%d %s %f", &num, name, &value);
        StatReactionValue[num] = value;
    }
done:
    CFileMgr::CloseFile(fid);
}

Int32 CStats::FindMaxNumberOfGroupMembers()
{
    if (GetStatValue(64) < 10.0f)
        return 0;
    if (GetStatValue(64) < 60.0f)
        return 2;
    if (GetStatValue(64) < 160.0f)
        return 3;
    if (GetStatValue(64) < 330.0f)
        return 4;
    if (GetStatValue(64) < 540.0f)
        return 5;
    if (GetStatValue(64) < 800.0f)
        return 6;
    return 7;
}

void CStats::UpdateRespectStat(bool8 reset)
{
    static float old_diff_value = -99.0f;
    static float oldRespect_Total = -99.0f;
    float Respect_Total = 0.0f;

    if (reset)
    {
        usingRespectCheat = false;
        oldRespect_Total = -99.0f;
        old_diff_value = -99.0f;
        return;
    }

    float Added_Running_Respect = GetStatValue(68);
    Respect_Total += Added_Running_Respect * 0.4f;

    float Added_Mission_Respect = GetStatValue(224) * 1000.0f / CMaths::Max(GetStatValue(228), 1.0f);
    Respect_Total += Added_Mission_Respect * 0.36f;

    float Added_Girlfriend = GetStatValue(65);
    Respect_Total += Added_Girlfriend * 0.03f;

    float Added_Territory = CMaths::Max(CGangWars::GetTerritoryUnderControlPercentage() - 0.2f, 0.0f) * 1000.0f / 0.8f;
    Respect_Total += Added_Territory * 0.05f;

    float Added_Money = CMaths::Min(CWorld::Players[CWorld::PlayerInFocus].Score / 10000000.0f, 1.0f) * 1000.0f;
    Respect_Total += Added_Money * 0.05f;

    float Added_Muscle = GetStatValue(23);
    Respect_Total += Added_Muscle * 0.03f;

    float Added_Clothes = GetStatValue(66);
    Respect_Total += Added_Clothes * 0.03f;

    float Added_Tags = CTagManager::GetPercentageTagged() * 10;
    Respect_Total += Added_Tags * 0.05f;

    Respect_Total = CMaths::Max(Respect_Total, 0.0f);

    if (!CLoadingScreen::IsActive())
    {
        float _RespectTotal;

        if (CCheat::IsCheatActive(CCheat::RESPECT_CHEAT))
        {
            Respect_Total = 1000.0f;
            usingRespectCheat = true;
        }
        else if (usingRespectCheat)
        {
            usingRespectCheat = false;
        }
    }

    if ((Int32)oldRespect_Total != (Int32)Respect_Total)
    {
        SetStatValue(64, Respect_Total);

        if (Respect_Total > old_diff_value || oldRespect_Total < 2.0f)
        {
            if (oldRespect_Total != -99.0f && old_diff_value != -99.0f)
            {
                if (CheckForThreshold(&old_diff_value, Respect_Total) || oldRespect_Total < 2.0f)
                    DisplayScriptStatUpdateMessage(1, 64, Respect_Total);
            }

            if (Respect_Total < oldRespect_Total)
                old_diff_value = Respect_Total;
        }
        else
        {
            if (oldRespect_Total != -99.0f && old_diff_value != -99.0f)
            {
                if (CheckForThreshold(&old_diff_value, Respect_Total) || Respect_Total < 2.0f)
                    DisplayScriptStatUpdateMessage(0, 64, Respect_Total);
            }

            if (Respect_Total > oldRespect_Total)
                old_diff_value = Respect_Total;
        }

        oldRespect_Total = Respect_Total;
    }
}

void CStats::UpdateSexAppealStat()
{
    static CVehicle *pLastVehicle;

    float Sex_Appeal_Total;
    float Added_Sex_Appeal_Clothes = GetStatValue(80) * 0.5f;
    Sex_Appeal_Total = 0.0f + Added_Sex_Appeal_Clothes;

    float Added_Car = 0.0f;
    if (FindPlayerVehicle(-1, false))
    {
        pLastVehicle = FindPlayerVehicle(-1, false);
        pLastVehicle->RegisterReference((CEntity **)&pLastVehicle);
    }

    if (pLastVehicle && (pLastVehicle->GetPosition() - FindPlayerCoors(-1)).Magnitude2D() < 35.0f)
    {
        Added_Car = CMaths::Max(CMaths::Min(pLastVehicle->m_nHealth * 2 - 1000.0f, 1000.0f), 0.0f);

        switch (((CVehicleModelInfo *)CModelInfo::GetModelInfo(pLastVehicle->GetModelIndex()))->GetVehicleList())
        {
        case 2:
        case 3:
        case 9:
            break;
        // a case label for the default: SimplifyCFG removes it and moves the last case into its slot, which gives the
        // original's 0.3/0.1 literal order (8, 0 or both: unconfirmed)
        case 8:
        default:
            Added_Car *= 0.5f;
            break;
        case 4:
        case 6:
        case 10:
            Added_Car *= 0.3f;
            break;
        case 1:
        case 5:
        case 7:
        case 11:
            Added_Car *= 0.1f;
            break;
        }
    }

    Sex_Appeal_Total = Sex_Appeal_Total + Added_Car * 0.5f;
    Sex_Appeal_Total = CMaths::Max(Sex_Appeal_Total, 0.0f);
    Sex_Appeal_Total = CMaths::Min(Sex_Appeal_Total, 1000.0f);

    if (!CLoadingScreen::IsActive())
    {
        // the else-if arm assigning Sex_Appeal_Total too is what lets SimplifyCFG sink both usingSexCheat stores
        float _SexAppealTotal = Sex_Appeal_Total;
        if (CCheat::IsCheatActive(CCheat::SEXAPPEAL_CHEAT))
        {
            usingSexCheat = true;
            Sex_Appeal_Total = 1000.0f;
        }
        else if (usingSexCheat)
        {
            usingSexCheat = false;
            Sex_Appeal_Total = _SexAppealTotal;
        }
    }

    SetStatValue(25, Sex_Appeal_Total);
}

void CStats::UpdateFatAndMuscleStats(uint32 nExerciseRate)
{
    static uint8 dispMessage;

    if (m_FatCounter > StatReactionValue[42] * 1000.0f)
    {
        m_FatCounter = 0;

        if (GetStatValue(21) > 0.0f)
        {
            DecrementStat(21, StatReactionValue[23]);
            IncrementStat(23, StatReactionValue[9]);

            if (dispMessage == 1)
                dispMessage = 2;
            else
                dispMessage = 1;

            if (dispMessage == 1)
                DisplayScriptStatUpdateMessage(0, 21, StatReactionValue[23]);
            else
                DisplayScriptStatUpdateMessage(1, 23, StatReactionValue[9]);
        }
        else
        {
            DecrementStat(23, StatReactionValue[24]);
            dispMessage = 3;
            DisplayScriptStatUpdateMessage(0, 23, StatReactionValue[24]);
        }
    }
    else
        m_FatCounter += CTimer::GetTimeElapsedInMilliseconds() * nExerciseRate / 10;

    if (m_MaxHealthCounter > StatReactionValue[45] * 1000.0f)
    {
        IncrementStat(24, StatReactionValue[11]);
        DisplayScriptStatUpdateMessage(1, 24, StatReactionValue[11]);
        m_MaxHealthCounter = 0;
    }
    else
        m_MaxHealthCounter += CTimer::GetTimeElapsedInMilliseconds();
}

void CStats::UpdateStatsWhenSprinting()
{
    UpdateFatAndMuscleStats(StatReactionValue[30]);

    if (m_SprintStaminaCounter > StatReactionValue[35] * 1000.0f)
    {
        m_SprintStaminaCounter = 0;
        IncrementStat(22, StatReactionValue[2]);
        DisplayScriptStatUpdateMessage(1, 22, StatReactionValue[2]);
    }
    else
        m_SprintStaminaCounter += CTimer::GetTimeElapsedInMilliseconds();
}

void CStats::UpdateStatsWhenRunning()
{
    UpdateFatAndMuscleStats(StatReactionValue[31]);

    if (m_RunningCounter > StatReactionValue[36] * 1000.0f)
    {
        m_RunningCounter = 0;
        IncrementStat(22, StatReactionValue[3]);
        DisplayScriptStatUpdateMessage(1, 22, StatReactionValue[3]);
    }
    else
        m_RunningCounter += CTimer::GetTimeElapsedInMilliseconds();
}

void CStats::UpdateStatsWhenCycling(bool bSprinting, CBmx *pBmx)
{
    if (pBmx->m_fGasPedal != 0.0f || bSprinting == true)
    {
        UpdateFatAndMuscleStats(bSprinting ? StatReactionValue[27] : StatReactionValue[26]);

        if (m_CycleStaminaCounter > StatReactionValue[33] * 1000.0f)
        {
            m_CycleStaminaCounter = 0;
            IncrementStat(22, StatReactionValue[0]);
            DisplayScriptStatUpdateMessage(1, 22, StatReactionValue[0]);
        }
        else
            m_CycleStaminaCounter += CTimer::GetTimeElapsedInMilliseconds();
    }

    if (m_CycleSkillCounter > StatReactionValue[39] * 1000.0f)
    {
        m_CycleSkillCounter = 0;
        IncrementStat(230, StatReactionValue[6]);
        DisplayScriptStatUpdateMessage(1, 230, StatReactionValue[6]);
    }
    else
    {
        float fIncMult;
        if (pBmx->nNoOfContactWheels < 2 && pBmx->m_vecMoveSpeed.MagnitudeSqr() > 0.05f * 0.05f)
            fIncMult = 3.0f;
        else if (pBmx->m_vecMoveSpeed.MagnitudeSqr() > 0.2f * 0.2f)
            fIncMult = bSprinting ? 1.5f : 1.0f;
        else
            return;

        m_CycleSkillCounter += (UInt32)ceilf(fIncMult * CTimer::GetTimeElapsedInMilliseconds());
    }
}

void CStats::UpdateStatsWhenSwimming(bool bUnderWater, bool bSprinting)
{
    UpdateFatAndMuscleStats((bUnderWater || bSprinting) ? StatReactionValue[29] : StatReactionValue[28]);

    if (m_SwimStaminaCounter > StatReactionValue[34] * 1000.0f)
    {
        m_SwimStaminaCounter = 0;
        IncrementStat(22, StatReactionValue[1]);
        DisplayScriptStatUpdateMessage(1, 22, StatReactionValue[1]);
    }
    else
        m_SwimStaminaCounter += CTimer::GetTimeElapsedInMilliseconds();

    if (bUnderWater == true)
    {
        if (m_SwimUnderWaterCounter > StatReactionValue[44] * 1000.0f)
        {
            m_SwimUnderWaterCounter = 0;
            IncrementStat(225, StatReactionValue[10]);
            DisplayScriptStatUpdateMessage(1, 225, StatReactionValue[10]);
        }
        else
            m_SwimUnderWaterCounter += CTimer::GetTimeElapsedInMilliseconds();
    }
}

void CStats::UpdateStatsWhenDriving(CVehicle *pVehicle)
{
    CAutomobile *pCar = NULL;
    if (pVehicle->GetBaseVehicleType() == 0)
        pCar = (CAutomobile *)pVehicle;

    if (m_DrivingCounter > StatReactionValue[37] * 1000.0f)
    {
        m_DrivingCounter = 0;
        IncrementStat(160, StatReactionValue[4]);
        DisplayScriptStatUpdateMessage(1, 160, StatReactionValue[4]);
    }
    else
    {
        float fSpeed = pVehicle->m_vecMoveSpeed.Magnitude();
        if (fSpeed > 0.8f || (pCar && pCar->nNoOfContactWheels == 0))
            m_DrivingCounter += 1.5f * CTimer::GetTimeElapsedInMilliseconds();
        else if (fSpeed > 0.2f)
            m_DrivingCounter += 0.5f * CTimer::GetTimeElapsedInMilliseconds();
    }
}

void CStats::UpdateStatsWhenFlying(CVehicle *pVehicle)
{
    if (pVehicle->GetBaseVehicleType() == 0)
    {
        if (m_FlyingCounter > StatReactionValue[38] * 1000.0f)
        {
            m_FlyingCounter = 0;
            IncrementStat(223, StatReactionValue[5]);
            DisplayScriptStatUpdateMessage(1, 223, StatReactionValue[5]);
        }
        else if (((CAutomobile *)pVehicle)->nNoOfContactWheels == 0)
        {
            float fSpeed = pVehicle->m_vecMoveSpeed.Magnitude();
            if (fSpeed > 1.3f || pVehicle->GetMatrix().GetUp().z < 0.0f)
                m_FlyingCounter += 1.5f * CTimer::GetTimeElapsedInMilliseconds();
            else if (fSpeed > 0.5f)
                m_FlyingCounter += 0.5f * CTimer::GetTimeElapsedInMilliseconds();
        }
    }
}

void CStats::UpdateStatsWhenOnMotorBike(CBike *pBike)
{
    if (m_BikeCounter > StatReactionValue[40] * 1000.0f)
    {
        m_BikeCounter = 0;
        IncrementStat(229, StatReactionValue[7]);
        DisplayScriptStatUpdateMessage(1, 229, StatReactionValue[7]);
    }
    else
    {
        float fSpeed = pBike->m_vecMoveSpeed.Magnitude();
        if (fSpeed > 0.6f || (fSpeed > 0.1f && pBike->nNoOfContactWheels < 3))
            m_BikeCounter += 1.5f * CTimer::GetTimeElapsedInMilliseconds();
        else if (fSpeed > 0.2f)
            m_BikeCounter += 0.5f * CTimer::GetTimeElapsedInMilliseconds();
    }
}

void CStats::UpdateStatsWhenWeaponHit(int32 nWeaponType)
{
    int32 nStatIndex = CWeaponInfo::GetSkillStatIndex((eWeaponType)nWeaponType);
    int32 nWeaponIndex = nStatIndex - 69;
    float fOldSkill = GetStatValue(nStatIndex);

    if (!CGameLogic::IsCoopGameGoingOn() && fOldSkill < 1000.0f)
    {
        IncrementStat(nStatIndex, StatReactionValue[nStatIndex - 57]);

        if (m_LastWeaponTypeFired == nWeaponIndex)
        {
            if (m_WeaponCounter > StatReactionValue[nStatIndex - 23])
            {
                DisplayScriptStatUpdateMessage(1, nStatIndex, StatReactionValue[nStatIndex - 57] * m_WeaponCounter);
                m_WeaponCounter = 0;
            }
            else
                m_WeaponCounter++;
        }
        else
        {
            m_WeaponCounter = 0;
            m_LastWeaponTypeFired = nWeaponIndex;
        }
    }
}

void CStats::UpdateStatsWhenFighting()
{
    UpdateFatAndMuscleStats(StatReactionValue[32]);
}

void CStats::UpdateStatsOnRespawn()
{
    if (m_DeathCounter > StatReactionValue[57])
    {
        if (GetStatValue(24) > 400.0f)
        {
            IncrementStat(24, StatReactionValue[25]);
            DisplayScriptStatUpdateMessage(0, 24, StatReactionValue[25]);
        }
        m_DeathCounter = 0;
    }
    else
        m_DeathCounter++;
}

void CStats::UpdateStatsAddToHealth(uint32 nAdd)
{
    m_AddToHealthCounter += nAdd;

    if (m_AddToHealthCounter > StatReactionValue[58])
    {
        IncrementStat(24, StatReactionValue[11]);
        DisplayScriptStatUpdateMessage(1, 24, StatReactionValue[11]);
        m_AddToHealthCounter = 0;
    }
}

float CStats::GetFatAndMuscleModifier(eStatModAbilities nAbility)
{
    // The tuning values are non-const function statics (the DWARF: plain float, no location, listed before
    // fModifier, no lexical blocks for the cases): GlobalOpt folds them only after the early SimplifyCFG, which
    // keeps the clamps as branches (tail-merged) instead of vmax/vmin. The negative jump and take-damage muscle/fat
    // values with += give the original's operand order
    static float BASE_FAT_LEVEL = 200.0f;
    static float BASE_MUSCLE_LEVEL = 50.0f;
    static float MAX_HEALTH_MULT = 220.0f;

    float fModifier = 1.0f;

    switch (nAbility)
    {
    case STAT_MODIFIER_CLIMB_HEIGHT:
        if (GetStatValue(21) > 800.0f)
            fModifier = 2.0f;
        else if (GetStatValue(21) > 400.0f)
            fModifier = 1.0f;
        else
            fModifier = 0.0f;
        break;
    case STAT_MODIFIER_CLIMB_SPEED:
        static float CLIMB_FAT_MULT = 0.4f;
        static float CLIMB_MUSCLE_MULT = 0.2f;
        fModifier = 1.0f - CLIMB_FAT_MULT * CMaths::Max((GetStatValue(21) - BASE_FAT_LEVEL) / 800.0f, 0.0f);
        fModifier += (GetStatValue(23) - BASE_MUSCLE_LEVEL) * CLIMB_MUSCLE_MULT / 950.0f;
        if (fModifier < 0.7f)
            fModifier = 0.7f;
        break;
    case STAT_MODIFIER_JUMP_SPEED:
        static float JUMP_FAT_MULT = 0.2f;
        static float JUMP_MUSCLE_MULT = -0.1f;
        fModifier = 1.0f - JUMP_FAT_MULT * CMaths::Max((GetStatValue(21) - BASE_FAT_LEVEL) / 800.0f, 0.0f);
        fModifier += JUMP_MUSCLE_MULT * (GetStatValue(23) - BASE_MUSCLE_LEVEL) / 950.0f;
        if (fModifier < 0.8f)
            fModifier = 0.8f;
        break;
    case STAT_MODIFIER_FIGHT_SPEED:
        static float FIGHT_FAT_MULT = 0.2f;
        static float FIGHT_MUSCLE_MULT = 0.1f;
        fModifier = 1.0f - (GetStatValue(21) - BASE_FAT_LEVEL) * FIGHT_FAT_MULT / 800.0f;
        fModifier -= (GetStatValue(23) - BASE_MUSCLE_LEVEL) * FIGHT_MUSCLE_MULT / 950.0f;
        if (fModifier < 0.8f)
            fModifier = 0.8f;
        break;
    case STAT_MODIFIER_FIGHT_DAMAGE:
        static float FIGHTDAM_FAT_MULT = 0.5f;
        static float FIGHTDAM_MUSCLE_MULT = 1.0f;
        fModifier = 1.0f + (GetStatValue(21) - BASE_FAT_LEVEL) * FIGHTDAM_FAT_MULT / 800.0f;
        fModifier += (GetStatValue(23) - BASE_MUSCLE_LEVEL) * FIGHTDAM_MUSCLE_MULT / 950.0f;
        if (fModifier > 2.0f)
            fModifier = 2.0f;
        break;
    case STAT_MODIFIER_BMX_SPRINT_SPEED:
        static float BMXSPRINT_FAT_MULT = 1.0f;
        static float BMXSPRINT_MUSCLE_MULT = 0.5f;
        static float BMXSPRINT_STAMINA_MULT = 0.5f;
        static float BMXSPRINT_SKILL_MULT = 1.0f;
        fModifier = 1.0f - (GetStatValue(21) - BASE_FAT_LEVEL) * BMXSPRINT_FAT_MULT / 800.0f;
        fModifier += (GetStatValue(23) - BASE_MUSCLE_LEVEL) * BMXSPRINT_MUSCLE_MULT / 950.0f;
        fModifier += GetStatValue(22) / 1000.0f * BMXSPRINT_STAMINA_MULT;
        fModifier += GetStatValue(230) / 1000.0f * BMXSPRINT_SKILL_MULT;
        if (fModifier > 2.0f)
            fModifier = 2.0f;
        else if (fModifier < 0.25f)
            fModifier = 0.25f;
        break;
    case STAT_MODIFIER_BMX_BUNNYHOP:
        static float BMXHOP_FAT_MULT = 0.5f;
        static float BMXHOP_SKILL_MULT = 1.0f;
        fModifier = 1.0f - (GetStatValue(21) - BASE_FAT_LEVEL) * BMXHOP_FAT_MULT / 800.0f;
        fModifier += GetStatValue(230) / 1000.0f * BMXHOP_SKILL_MULT;
        if (fModifier > 2.0f)
            fModifier = 2.0f;
        else if (fModifier < 0.5f)
            fModifier = 0.5f;
        break;
    case STAT_MODIFIER_SPRINT_ENERGY:
        static float SPRINT_MAX_TIME = 3000.0f;
        fModifier = GetStatValue(22) / 1000.0f * SPRINT_MAX_TIME + 150.0f;
        break;
    case STAT_MODIFIER_BREATH_UNDERWATER:
        static float BREATH_MAX_TIME = 3000.0f;
        fModifier = (GetStatValue(22) + GetStatValue(225)) / 2000.0f * BREATH_MAX_TIME + 1000.0f;
        break;
    case STAT_MODIFIER_MAX_HEALTH:
        fModifier = GetStatValue(24) / 1000.0f * MAX_HEALTH_MULT;
        break;
    case STAT_MODIFIER_MAX_HEALTH_LIMIT:
        fModifier = MAX_HEALTH_MULT;
        break;
    case STAT_MODIFIER_BIKE_WHEELIE_MULT:
        static float BIKE_WHEELIE_FORCE_MULT = 0.5f;
        fModifier = 1.0f + CMaths::Min(GetStatValue(229) / 1000.0f, 1.0f) * BIKE_WHEELIE_FORCE_MULT;
        break;
    case STAT_MODIFIER_BIKE_BALANCE_FORCE:
        static float BIKE_BALANCE_FORCE_MULT = 0.3f;
        fModifier = 1.0f + CMaths::Min(GetStatValue(229) / 1000.0f, 1.0f) * BIKE_BALANCE_FORCE_MULT;
        break;
    case STAT_MODIFIER_BIKE_BALANCE_DAMPING:
        static float BIKE_BALANCE_DAMP_MULT = 0.25f;
        fModifier = 1.0f + CMaths::Min(GetStatValue(229) / 1000.0f, 1.0f) * BIKE_BALANCE_DAMP_MULT;
        break;
    case STAT_MODIFIER_CAR_INAIR_BALANCE:
        static float INAIR_DRIVING_SKILL_MULT = 0.5f;
        static float INAIR_FAT_MULT = 0.5f;
        fModifier = 1.0f + GetStatValue(160) / 1000.0f * INAIR_DRIVING_SKILL_MULT;
        fModifier += (GetStatValue(21) - BASE_FAT_LEVEL) * INAIR_FAT_MULT / 800.0f;
        if (fModifier > 1.0f)
            fModifier = 1.0f;
        break;
    case STAT_MODIFIER_TAKE_DAMAGE_MULT:
        static float TAKE_DAMAGE_FAT_MULT = -0.5f;
        static float TAKE_DAMAGE_MUSCLE_MULT = -0.25f;
        fModifier += TAKE_DAMAGE_FAT_MULT * (GetStatValue(21) - BASE_FAT_LEVEL) / 800.0f;
        fModifier += TAKE_DAMAGE_MUSCLE_MULT * (GetStatValue(23) - BASE_MUSCLE_LEVEL) / 950.0f;
        static float TAKE_DAMAGE_MIN_MOD = 0.5f;
        if (fModifier < TAKE_DAMAGE_MIN_MOD)
            fModifier = TAKE_DAMAGE_MIN_MOD;
        break;
    }

    return fModifier;
}
