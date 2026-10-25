// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CAutomobile;

class CGarages
{
public:
    static void TriggerMessage(char *pMessageID, Int16 NumberInString, UInt16 Duration, Int16 NumberInString2);
    static bool IsModelIndexADoor(Int32 MI);
    static void CloseHideOutGaragesBeforeSave();
    static char MessageIDString[8];
    static bool Save();
    static bool Load();
    static Int16 FindGarageIndex(char *pName);
    static void SetTargetCarForMissionGarage(Int16 NumGarage, CAutomobile *pCar);
    static void DeActivateGarage(Int16 NumGarage);
    static void ActivateGarage(Int16 NumGarage);
    static void ChangeGarageType(Int16 NumGarage, UInt8 NewType, UInt32 ModelIndexToBeCollected);
    static bool NoResprays;
    static void AllRespraysCloseOrOpen(bool bOpen);
};
