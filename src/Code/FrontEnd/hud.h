// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"

class CHud
{
public:
    static GxtChar *m_pLastZoneName;
    static Int32 m_ZoneState;
    static bool8 bDrawingVitalStats;
    static void SetZoneName(GxtChar *pZoneName, bool8 forced);
    static void SetVehicleName(GxtChar *pVehName);
    static void SetHelpMessage(const char *helpLabel, GxtChar *pHelpMsg, bool bQuick, bool bDisplayForever, bool bAddToBrief, unsigned int nConditionFlag);
};
