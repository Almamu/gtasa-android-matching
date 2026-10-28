// Not matching yet (chunk #133): 32 of the 45 functions drafted so far match (tools/funcdiff.py against the piece);
// 7 functions aren't drafted. Left:
// - Not drafted: FindCriminalRatingString (1232 bytes), ConstructStatLine (11920; a huge switch: tools/switchcases.py),
//   BuildStatLine (840), UpdateRespectStat (892), UpdateStatsWhenCycling (840), GetFatAndMuscleModifier (1288; a
//   16-case switch of clamped formulas over stats 21, 22, 23 and the bike/BMX skills) and the static table of the
//   seven list pointers in .data.rel.ro (ConstructStatLine's, presumably).
// - Only a tail call's or branch's offset differs (layout; they should match once the undrafted functions are in):
//   ModifyStat, SetStatValue, DecrementStat, IncrementStat, SetNewRecordStat, ProcessReactionStatsOnIncrement,
//   ProcessReactionStatsOnDecrement, UpdateStatsWhenFighting.
// - RegisterFastestTime / RegisterBestPosition: same size; the original places the "stat is 0" SetStatValue after
//   the Min one and stores (Int16)NewTime (sxth) on the integer path.
// - CheckForStatsMessage: 500 bytes against 504; the original loads the message's condition byte before
//   GetStatValue (as if line 1927 read it first).
// - LoadActionReactionStats: 196 against 200; the original places the '#'/'\0' check after the loop body.
// - UpdateSexAppealStat: 436 against 428; the original sinks the two usingSexCheat stores into one block.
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
#include "../Weapons/WeaponInfo.h"
#include "../Control/gamelogic.h"
#include "../Control/cheat.h"
#include "../FrontEnd/loadingscreen.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "fileMgr.h"
#include "FileLoader.h"
#include "../FrontEnd/hud.h"
#include "../Text/text.h"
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
        StatTypesInt[index - 120] = NewValue;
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
    if (GetStatValue(StatIndex) == 0.0f)
        SetStatValue(StatIndex, NewTime);
    else
        SetStatValue(StatIndex, CMaths::Min(GetStatValue(StatIndex), NewTime));
}

void CStats::RegisterBestPosition(Int32 StatIndex, Int32 NewPosition)
{
    if (GetStatValue(StatIndex) == 0.0f)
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
    Int32 mostFavourite = 1;
    Int32 mostTime = 0;

    for (Int32 i = 1; i < 13; i++)
    {
        if (FavoriteRadioStationList[i] > mostTime)
        {
            mostTime = FavoriteRadioStationList[i];
            mostFavourite = i;
        }
    }

    return mostFavourite;
}

Int32 CStats::FindLeastFavoriteRadioStation()
{
    Int32 leastFavourite = 1;
    Int32 leastTime = FavoriteRadioStationList[1];

    for (Int32 i = 2; i < 12; i++)
    {
        if (FavoriteRadioStationList[i] < leastTime)
        {
            leastTime = FavoriteRadioStationList[i];
            leastFavourite = i;
        }
    }

    return leastFavourite;
}

// FindCriminalRatingString (line 666) goes here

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
    float percentDone;

    if (GetStatValue(1) == 0.0f)
        percentDone = 0.0f;
    else
        percentDone = GetStatValue(0) * 100.0f / GetStatValue(1);

    return CMaths::Min(percentDone, 100.0f);
}

// ConstructStatLine and BuildStatLine (lines 886-1448) go here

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

        float value = GetStatValue(StatMessage[c].stat_num);

        if (StatMessage[c].condition)
        {
            if (value >= StatMessage[c].value)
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
            if (value <= StatMessage[c].value)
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

    uint32 c_num;
    while ((pLine = CFileLoader::LoadLine(fid)) != NULL)
    {
        if (*pLine != '#' && *pLine != '\0')
        {
            sscanf(pLine, "%d %s %f", &num, name, &value);
            c_num = num;
            StatReactionValue[c_num] = value;
        }
    }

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

// UpdateRespectStat (line 2122) goes here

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
        if (CCheat::IsCheatActive(CCheat::SEXAPPEAL_CHEAT))
        {
            usingSexCheat = true;
            Sex_Appeal_Total = 1000.0f;
        }
        else if (usingSexCheat)
            usingSexCheat = false;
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

// UpdateStatsWhenCycling (line 2581) goes here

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
