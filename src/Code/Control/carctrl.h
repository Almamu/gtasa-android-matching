// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CVehicle;

class CCarCtrl
{
public:
    static Int32 MaxNumberOfCarsInUse;
    static void InitSequence(Int32 NumElements);
    static Int32 FindSequenceElement(Int32 Element);
    static void JoinCarWithRoadSystem(CVehicle *pVehicle);
};
