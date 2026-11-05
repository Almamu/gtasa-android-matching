#include <strings.h>
#include "WeaponInfo.h"

CWeaponInfo aWeaponInfo[80];

tAnimAimOffsets CWeaponInfo::ms_aWeaponAimOffsets[21];

char *CWeaponInfo::ms_aWeaponNames[] = {
    "UNARMED",      "BRASSKNUCKLE", "GOLFCLUB",    "NIGHTSTICK",     "KNIFE",       "BASEBALLBAT",
    "SHOVEL",       "POOLCUE",      "KATANA",      "CHAINSAW",       "DILDO1",      "DILDO2",
    "VIBE1",        "VIBE2",        "FLOWERS",     "CANE",           "GRENADE",     "TEARGAS",
    "MOLOTOV",      "ROCKET",       "ROCKET_HS",   "FREEFALL_BOMB",  "PISTOL",      "PISTOL_SILENCED",
    "DESERT_EAGLE", "SHOTGUN",      "SAWNOFF",     "SPAS12",         "MICRO_UZI",   "MP5",
    "AK47",         "M4",           "TEC9",        "COUNTRYRIFLE",   "SNIPERRIFLE", "RLAUNCHER",
    "RLAUNCHER_HS", "FTHROWER",     "MINIGUN",     "SATCHEL_CHARGE", "DETONATOR",   "SPRAYCAN",
    "EXTINGUISHER", "CAMERA",       "NIGHTVISION", "INFRARED",       "PARACHUTE",   "",
    "ARMOUR",
};

void CWeaponInfo::Shutdown()
{
}

CWeaponInfo *CWeaponInfo::GetWeaponInfo(eWeaponType WeaponType, int8 nSkillLevel)
{
    // the skill levels' entries follow the standard ones: poor, pro and special for the 11 weapons from the pistol
    int16 WeaponTypeSlot = WEAPONTYPE_LAST_WEAPONTYPE;

    switch ((uint8)nSkillLevel)
    {
    case WEAPONSKILL_POOR:
        WeaponTypeSlot = WeaponType + WEAPONTYPE_LAST_WEAPONTYPE - WEAPONTYPE_PISTOL;
        break;
    case WEAPONSKILL_STD:
        WeaponTypeSlot = WeaponType;
        break;
    case WEAPONSKILL_PRO:
        WeaponTypeSlot = WeaponType + WEAPONTYPE_LAST_WEAPONTYPE - WEAPONTYPE_PISTOL + NUM_WEAPON_TYPES_WITH_SKILL;
        break;
    case WEAPONSKILL_SPECIAL:
        WeaponTypeSlot = WeaponType + WEAPONTYPE_LAST_WEAPONTYPE - WEAPONTYPE_PISTOL + 2 * NUM_WEAPON_TYPES_WITH_SKILL;
        break;
    }

    return &aWeaponInfo[WeaponTypeSlot];
}

int32 CWeaponInfo::GetSkillStatIndex(eWeaponType WeaponType)
{
    // only this order matches: the range check reuses the subtraction. The original declares nWeaponIndex after the
    // check (line 148, the check on 145, `return -1` on 168), so its exact form is unconfirmed
    int32 nWeaponIndex = WeaponType - WEAPONTYPE_PISTOL;

    if (WeaponType < WEAPONTYPE_PISTOL || WeaponType > WEAPONTYPE_TEC9)
        return -1;

    // 69 and 75: the pistol and micro uzi skill stats (defines, not in the DWARF); the TEC9 shares the micro uzi's
    if (WeaponType > WEAPONTYPE_M4)
        return 75;

    return nWeaponIndex + 69;
}

eWeaponType CWeaponInfo::FindWeaponType(const char *pString)
{
    for (int32 i = 0; i <= WEAPONTYPE_ARMOUR; i++)
    {
        if (!strcasecmp(pString, ms_aWeaponNames[i]))
            return (eWeaponType)i;
    }

    return WEAPONTYPE_UNARMED;
}

float CWeaponInfo::GetTargetHeadRange()
{
    return m_fWeaponRange * 0.04f * (m_SkillLevel + 2);
}

int32 CWeaponInfo::GetWeaponReloadTime()
{
    if (IsWeaponFlagSet(WEAPONINFO_RELOAD))
        return IsWeaponFlagSet(WEAPONINFO_TWIN_PISTOL) ? 2000 : 1000;

    if (IsWeaponFlagSet(WEAPONINFO_LONG_RELOAD))
        return 1000;

    if (GetReloadSampleTimeA(false) + 100 > 400)
        return GetReloadSampleTimeA(false) + 100;
    if (GetReloadSampleTimeA(true) + 100 > 400)
        return GetReloadSampleTimeA(true) + 100;
    if (GetReloadSampleTimeB(false) + 100 > 400)
        return GetReloadSampleTimeB(false) + 100;
    if (GetReloadSampleTimeB(true) + 100 > 400)
        return GetReloadSampleTimeB(true) + 100;

    return 400;
}
