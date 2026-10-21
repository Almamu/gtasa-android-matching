// Partial: declarations are added as decompiled units need them.
#pragma once

#include "Endianness.h"
#include "dma.h"
#include "Game.h"

class CVector;

class CZoneInfo
{
public:
    UInt8 aGangStrengths[10];
    UInt8 DealerStrength;
    UInt8 RadarRed;
    UInt8 RadarGreen;
    UInt8 RadarBlue;
    UInt8 RadarAlpha;
    UInt8 ZonePopulationType : 5;
    UInt8 RadarMode : 2;
    UInt8 bNoCops : 1;
    UInt8 ZonePopulationRace : 4;
};

class CZone
{
public:
    UInt64 InfoLabel;
    UInt64 TextLabel;
    Int16 x1;
    Int16 y1;
    Int16 z1;
    Int16 x2;
    Int16 y2;
    Int16 z2;
    UInt16 ZoneInfoIndex;
    UInt8 ZoneType;
    UInt8 Level;
    GxtChar *GetTranslatedName();
};

class CTheZones
{
public:
    static bool Save();
    static bool Load();
    static void FillZonesWithGangColours(bool bSwitchOff);
    static CZone *FindSmallestZoneForPosition(const CVector *pPoint, Bool8 bCheckForNavigationZonesOnly);
    static eLevelName GetLevelFromPosition(const CVector *pPoint);
    static CZoneInfo ZoneInfoArray[380];
    static UInt16 TotalNumberOfZoneInfos;
    static eLevelName m_CurrLevel;
    // inline: shopping.cpp's copies are at zones.h:169
    static eLevelName GetLevelPlayerIsIn() { return m_CurrLevel; }
    static CZoneInfo *GetZoneInfo(const CVector *pPoint, CZone **ppZoneReturn);
};
