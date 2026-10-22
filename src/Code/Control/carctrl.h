// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CVector;
class CVehicle;

class CCarCtrl
{
public:
    static int32 NumParkedCars;
    static int32 NumAmbulancesOnDuty;
    static int32 NumFireTrucksOnDuty;
    static void SteerAICarWithPhysics(CVehicle *pVehicle);
    static Int32 MaxNumberOfCarsInUse;
    static void InitSequence(Int32 NumElements);
    static Int32 FindSequenceElement(Int32 Element);
    static void JoinCarWithRoadSystem(CVehicle *pVehicle);
    static float FindMaxSteerAngle(CVehicle *pVehicle);
    static void SwitchVehicleToRealPhysics(CVehicle *pVeh);
    static UInt8 JoinCarWithRoadSystemGotoCoors(CVehicle *pVehicle, const CVector &TargetCoors, bool bUseClosestLane,
                                                bool bBoat);
    static float FindSpeedMultiplierWithSpeedFromNodes(Int8 SpeedFromNodes);
    static void SetUpDriverAndPassengersForVehicle(CVehicle *pNewVehicle, Int32 CarRating, Int32 MinPassengers,
                                                   bool bMustBeMale, bool bCriminal, Int32 MaxPassengers);
};
