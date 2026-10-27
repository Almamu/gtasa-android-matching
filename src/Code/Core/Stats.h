// Partial: declarations are added as decompiled units need them.
#pragma once

#include "Endianness.h"
#include "dma.h"

enum eStatModAbilities
{
    STAT_MODIFIER_CLIMB_HEIGHT,
    STAT_MODIFIER_CLIMB_SPEED,
    STAT_MODIFIER_JUMP_SPEED,
    STAT_MODIFIER_FIGHT_SPEED,
    STAT_MODIFIER_FIGHT_DAMAGE,
    STAT_MODIFIER_BMX_SPRINT_SPEED,
    STAT_MODIFIER_BMX_BUNNYHOP,
    STAT_MODIFIER_SPRINT_ENERGY,
    STAT_MODIFIER_BREATH_UNDERWATER,
    STAT_MODIFIER_MAX_HEALTH,
    STAT_MODIFIER_MAX_HEALTH_LIMIT,
    STAT_MODIFIER_BIKE_WHEELIE_MULT,
    STAT_MODIFIER_BIKE_BALANCE_FORCE,
    STAT_MODIFIER_BIKE_BALANCE_DAMPING,
    STAT_MODIFIER_CAR_INAIR_BALANCE,
    STAT_MODIFIER_TAKE_DAMAGE_MULT,
};

// Stat indices: their names aren't in the DWARF (defines, or an enum no unit uses); these are gta-reversed's
#define STAT_DAYS_PASSED_IN_GAME 134

class CBike;
class CVehicle;

class CStats
{
public:
    static void Init();
    static float StatReactionValue[59];
    static Int32 FavoriteRadioStationList[14];
    static void UpdateRespectStat(bool8 reset);
    static void UpdateSexAppealStat();
    static void UpdateStatsOnRespawn();
    static void UpdateStatsAddToHealth(UInt32 nAmount);
    static uint8 GetTimesMissionAttempted(UInt8 MissionNumber);
    static void RegisterFastestTime(Int32 StatIndex, Int32 NewTime);
    static void RegisterBestPosition(Int32 StatIndex, Int32 NewPosition);
    static float GetPercentageProgress();
    static Char LastMissionPassedName[8];
    static uint16 m_ThisStatIsABarChart;
    static Int32 ConstructStatLine(Int32 LineID, uint8 CurrentCategory);
    static GxtChar *FindCriminalRatingString();
    static Int32 FindCriminalRatingNumber();
    static bool Save();
    static bool Load();
    static void IncrementStat(UInt16 index, float amount);
    static void UpdateStatsWhenDriving(CVehicle *pVehicle);
    static void UpdateStatsWhenFlying(CVehicle *pVehicle);
    static void UpdateStatsWhenOnMotorBike(CBike *pBike);
    static void UpdateStatsWhenSwimming(bool bUnderWater, bool bSwimmingFast);
    static void DecrementStat(UInt16 index, float amount);
    static void DisplayScriptStatUpdateMessage(bool8 IncOrDec, UInt32 StatIndex, float fValue);
    static UInt32 PedsKilledOfThisType[32];
    static void ModifyStat(UInt16 index, float amount);
    static float GetFatAndMuscleModifier(eStatModAbilities nAbility);
    static float GetStatValue(UInt16 StatIndex);
    static void SetStatValue(UInt16 index, float NewValue);
    static void SetNewRecordStat(UInt16 index, float NewValue);
    static Int32 *GetFullFavoriteRadioStationList();
    static Int32 FindMostFavoriteRadioStation();
    static bool8 bShowUpdateStats;
    static Int32 FindMaxNumberOfGroupMembers();
};
