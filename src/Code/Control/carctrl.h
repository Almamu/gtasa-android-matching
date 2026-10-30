// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CAutomobile;
class CNodeAddress;
class CVector;
class CVehicle;

class CCarCtrl
{
public:
    static void Init();
    static void UpdateCarCount(CVehicle *pVehicle, uint8 bRemove);
    static void GenerateRandomCars();
    static void RemoveDistantCars();
    static void RemoveCarsIfThePoolGetsFull();
    static void ReInit();
    static void PruneVehiclesOfInterest();
    static int32 NumRandomCars;
    static int32 NumLawEnforcerCars;
    static int32 NumMissionCars;
    static UInt8 CountDownToCarsAtStart;
    static bool bCarsGeneratedAroundCamera;
    static void ClearInterestingVehicleList();
    static int32 NumParkedCars;
    static float CarDensityMultiplier;
    static int32 NumAmbulancesOnDuty;
    static int32 NumFireTrucksOnDuty;
    static void RegisterVehicleOfInterest(CVehicle *pVehicle);
    static void SteerAICarWithPhysics(CVehicle *pVehicle);
    static void ReconsiderRoute(CVehicle *pVehicle);
    static void UpdateCarOnRails(CVehicle *pVehicle);
    static Int32 MaxNumberOfCarsInUse;
    static void InitSequence(Int32 NumElements);
    static Int32 FindSequenceElement(Int32 Element);
    static bool bCarIsBeingCreated;
    static void JoinCarWithRoadSystem(CVehicle *pVehicle);
    static float FindMaxSteerAngle(CVehicle *pVehicle);
    static int32 ChooseCarModelToLoad(int32 CarGroup);
    static void SwitchVehicleToRealPhysics(CVehicle *pVeh);
    static UInt8 JoinCarWithRoadSystemGotoCoors(CVehicle *pVehicle, const CVector &TargetCoors, bool bUseClosestLane,
                                                bool bBoat);
    static float FindSpeedMultiplierWithSpeedFromNodes(Int8 SpeedFromNodes);
    static void SetUpDriverAndPassengersForVehicle(CVehicle *pNewVehicle, Int32 CarRating, Int32 MinPassengers,
                                                   bool bMustBeMale, bool bCriminal, Int32 MaxPassengers);
    static CVehicle *CreateCarForScript(Int32 ModelIndex, CVector vecPosition, Bool8 bAddToMissionCleanup);
    static void SetCoordsOfScriptCar(CVehicle *pVehicle, float NewX, float NewY, float NewZ, Bool8 bClearCarOrientation,
                                     Bool8 bAddOffset);
    static CAutomobile *GenerateOneEmergencyServicesCar(UInt32 ModelIndex, CVector TargetCoors);
    static void RemoveFromInterestingVehicleList(CVehicle *pVeh);
    static bool IsThisVehicleInteresting(CVehicle *pVeh);
    static void PossiblyRemoveVehicle(CVehicle *pVehicle);
    static bool GenerateCarCreationCoors2(CVector Center, float DirectionX, float DirectionY, float RequiredDotProduct,
                                          bool bRequiredInside, float CreationDistOnScreen, float CreationDistOffScreen,
                                          CVector *pResult, CNodeAddress *pFromNode, CNodeAddress *pToNode,
                                          float *pFraction, bool bIgnoreSwitchedOff, bool bNoWater);
    static void ScanForPedDanger(CVehicle *pVehicle);
    static bool MapCouldMoveInThisArea(float TestX, float TestY);
};
