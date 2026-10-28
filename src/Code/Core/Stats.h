// From the DWARF (tools/dwarf2h.py's reference). Stats.cpp defines all of it.
#pragma once

#include "Endianness.h"
#include "dma.h"

class CBike;
class CBmx;
class CVehicle;

// Stat indices: their names aren't in the DWARF (defines, or an enum no unit uses); these are gta-reversed's
#define STAT_DAYS_PASSED_IN_GAME 134

typedef struct
{
    uint16 stat_num;  // 0x0
    bool8 processed;  // 0x2
    uint8 condition;  // 0x3
    float value;  // 0x4
    char TextLabel[8];  // 0x8
} sStatMessageStruct;

typedef struct
{
    int16 stat_num;  // 0x0
    uint8 type;  // 0x2
    bool8 show;  // 0x3
    bool8 details;  // 0x4
} sStatStruct;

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

class CStats
{
public:
    static sStatMessageStruct StatMessage[128];
    static uint32 TotalNumStatMessages;
    static bool usingSexCheat;
    static bool usingRespectCheat;
    static UInt32 DebugStatValue;
    static float StatTypesFloat[82];
    static Int32 StatTypesInt[223];
    static float StatReactionValue[59];
    static UInt32 PedsKilledOfThisType[32];
    static Int32 FavoriteRadioStationList[14];
    static Int32 TimesMissionAttempted[100];
    static Int32 FavouriteVehicle[100];
    static Int32 FavouriteWeapon[57];
    static float MoneySpent[4];
    static float MoneyLost[4];
    static float BiggestWin[4];
    static float BiggestLoss[4];
    static bool bShowRespectStat;
    static bool bShowSexAppealStat;
    static bool8 bShowUpdateStats;
    static bool8 ShowChaseStatOnScreen;
    static Char LastMissionPassedName[8];
    static UInt32 m_SprintStaminaCounter;
    static UInt32 m_CycleStaminaCounter;
    static UInt32 m_CycleSkillCounter;
    static UInt32 m_SwimStaminaCounter;
    static UInt32 m_SwimUnderWaterCounter;
    static UInt32 m_DrivingCounter;
    static UInt32 m_FlyingCounter;
    static UInt32 m_BoatCounter;
    static UInt32 m_BikeCounter;
    static UInt32 m_FatCounter;
    static UInt32 m_RunningCounter;
    static UInt32 m_WeaponCounter;
    static UInt32 m_DeathCounter;
    static UInt32 m_MaxHealthCounter;
    static UInt32 m_AddToHealthCounter;
    static int32 m_LastWeaponTypeFired;
    static uint16 m_ThisStatIsABarChart;
    static char *GetStatID(UInt16 index);
    static bool8 GetStatType(UInt16 index);
    static float GetStatValue(UInt16 index);
    static void ModifyStat(UInt16 index, float amount);
    static void IncrementStat(UInt16 index, float amount);
    static void DecrementStat(UInt16 index, float amount);
    static void SetNewRecordStat(UInt16 index, float NewLevel);
    static void SetStatValue(UInt16 index, float NewValue);
    static uint8 GetTimesMissionAttempted(UInt8 MissionNumber);
    static void RegisterMissionAttempted(UInt8 MissionNumber);
    static void RegisterMissionPassed(UInt8 MissionNumber);
    static void RegisterFastestTime(Int32 StatIndex, Int32 NewTime);
    static void RegisterHighestScore(Int32, Int32);
    static void RegisterBestPosition(Int32 StatIndex, Int32 NewPosition);
    static float GetPercentageProgress();
    static bool8 PopulateFavoriteRadioStationList();
    static float GetFavoriteRadioStationList(Int32 station);
    static Int32 *GetFullFavoriteRadioStationList();
    static Int32 FindMostFavoriteRadioStation();
    static Int32 FindLeastFavoriteRadioStation();
    static void Init();
    static Int32 ConstructStatLine(Int32 LineID, uint8 CurrentCategory);
    static Int32 ProcessStatDetails(uint16, Int32, Int32);
    static void BuildStatLine(char *TEXT, void *NumberPtr, Int32 bNumberIsFloat, void *NumberPtr2, int32 Type);
    static GxtChar *FindCriminalRatingString();
    static Int32 FindCriminalRatingNumber();
    static bool Save();
    static bool Load();
    static bool8 CheckForThreshold(float *stored_value, float new_value);
    static bool8 IsStatCapped(UInt16 index);
    static Int32 ConvertToMins(Int32 TimeInSecs);
    static Int32 ConvertToSecs(Int32 TimeInSecs);
    static bool8 SafeToShowThisStat(uint8 index);
    static void ProcessReactionStatsOnIncrement(UInt8 index);
    static void ProcessReactionStatsOnDecrement(UInt8 index);
    static void DisplayScriptStatUpdateMessage(bool8 IncOrDec, UInt32 StatIndex, float fValue);
    static void CheckForStatsMessage(bool bInitialize);
    static void LoadStatUpdateConditions();
    static void LoadActionReactionStats();
    static Int32 FindMaxNumberOfGroupMembers();
    static void UpdateRespectStat(bool8 reset);
    static void UpdateSexAppealStat();
    static void UpdateFatAndMuscleStats(uint32 nExerciseRate);
    static void UpdateStatsWhenSprinting();
    static void UpdateStatsWhenRunning();
    static void UpdateStatsWhenCycling(bool bSprinting, CBmx *pBmx);
    static void UpdateStatsWhenSwimming(bool bUnderWater, bool bSprinting);
    static void UpdateStatsWhenDriving(CVehicle *pVehicle);
    static void UpdateStatsWhenFlying(CVehicle *pVehicle);
    static void UpdateStatsWhenOnMotorBike(CBike *pBike);
    static void UpdateStatsWhenWeaponHit(int32 nWeaponType);
    static void UpdateStatsWhenFighting();
    static void UpdateStatsOnRespawn();
    static void UpdateStatsAddToHealth(uint32 nAdd);
    static float GetFatAndMuscleModifier(eStatModAbilities nAbility);
};
