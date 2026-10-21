// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CVehicle;

class CCarAI
{
public:
    static void AddPoliceCarOccupants(CVehicle *pVehicle, bool bAlwaysCreatePassenger);
    static void UpdateCarAI(CVehicle *pVehicle);
};
