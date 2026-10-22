// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Rect.h"

class CVector;

class CEntryExit
{
public:
    char cTitle[8];
    CRect rect;
    float pz;
    float prot;
    float spawnx;
    float spawny;
    float spawnz;
    float spawnrot;
    uint16 flags;
    uint8 areacode;
    uint8 extracol;
    uint8 openTime;
    uint8 shutTime;
    int8 NumRandomPedsToCreate;
    CEntryExit *pLink;
};

class CEntryExitManager
{
public:
    static int32 ms_exitEnterState;
    static bool Save();
    static bool Load();
    static void GetPositionRelativeToOutsideWorld(CVector &posn);
    static int32 GetEnterState() { return ms_exitEnterState; }
};
