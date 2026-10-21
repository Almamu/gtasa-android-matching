// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CVehicle;

class CDarkel
{
public:
    static UInt16 Status;
    static void RegisterCarBlownUpByPlayer(CVehicle *pVehicle, int32 PlayerIndex);
    static bool FrenzyOnGoing();
};
