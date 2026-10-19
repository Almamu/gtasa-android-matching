// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CEntity;
class CVehicle;

class CTrafficLights
{
public:
    static void ScanForLightsOnMap_JustCrossings();
    static UInt8 ShouldCarStopForLight(CVehicle *pCar, bool bDontCheckLights);
    static UInt8 LightForCars1();
    static UInt8 LightForCars2();
    static UInt8 LightForCars1_Visual();
    static UInt8 LightForCars2_Visual();
    static UInt8 LightForPeds();
    static void DisplayActualLight(CEntity *pEntity);
    static bool ShouldCarStopForBridge(CVehicle *pCar);
    static Int32 FindTrafficLightTypeFromOrientation(float Orientation);
    static float FindOrientationForTrafficLightType(CEntity *pEntity);
    static Int32 FindTrafficLightType(CEntity *pEntity);
    static bool IsMITrafficLight(Int32 MI);
};
