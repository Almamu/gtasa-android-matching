// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CZoneInfo;

class CGangWars
{
public:
    static bool Save();
    static bool Load();
    static bool bGangWarsActive;
    static bool bTrainingMission;
    static bool GangWarFightingGoingOn();
    static void AddKillToProvocation(Int32 PedType);
    static void EndGangWar(const bool bMakePedsWanderAway);
    static void ClearSpecificZonesToTriggerGangWar();
    static bool CanPlayerStartAGangWarHere(CZoneInfo *pZoneToTest);
};
