// Partial: declarations are added as decompiled units need them.
#pragma once

#include "Endianness.h"
#include "dma.h"

class CVector;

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
};
