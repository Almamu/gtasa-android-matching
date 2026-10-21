// Partial: declarations are added as decompiled units need them.
#pragma once

class CGangWars
{
public:
    static bool Save();
    static bool Load();
    static bool bGangWarsActive;
    static bool bTrainingMission;
    static bool GangWarFightingGoingOn();
    static void EndGangWar(const bool bMakePedsWanderAway);
    static void ClearSpecificZonesToTriggerGangWar();
};
