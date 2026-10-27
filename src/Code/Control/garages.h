// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Audio/AEDoorAudioEntity.h"
#include "../Core/dma.h"

class CAutomobile;

struct CGarageFlags
{
    UInt8 bClosingEmpty : 1;
    UInt8 bDeActivated : 1;
    UInt8 bResprayHappened : 1;
    UInt8 bRotatyDoor : 1;
    UInt8 bInvertRotation : 1;
    UInt8 bLeaveCameraAlone : 1;
    UInt8 bShouldDoorsHaveCollision : 1;
    UInt8 bFreeResprays : 1;
};

class CGarage
{
public:
    float BaseX;
    float BaseY;
    float BaseZ;
    float Delta1X;
    float Delta1Y;
    float Delta2X;
    float Delta2Y;
    float CeilingZ;
    float Delta1Length;
    float Delta2Length;
    float MinX;
    float MaxX;
    float MinY;
    float MaxY;
    float Openness;
    UInt32 TimeOfNextEvent;
    CAutomobile *pCarToCollect;
    char Name[8];
    UInt8 Type;
    UInt8 State;
    CGarageFlags Flags;
    UInt8 OriginalType;
    CAEDoorAudioEntity m_DoorAudioEntity;
    void OpenThisGarage();
    void CloseThisGarage();
};

class CGarages
{
public:
    static void Init();
    static void Init_AfterRestart();
    static Int16 AddOne(float x1, float y1, float z1, float x2, float y2, float x3, float y3, float ztop, UInt8 type,
                        UInt32 targetModel, char *pName, UInt32 flag);
    static CGarage aGarages[50];
    static bool RespraysAreFree;
    static void TriggerMessage(char *pMessageID, Int16 NumberInString, UInt16 Duration, Int16 NumberInString2);
    static bool IsModelIndexADoor(Int32 MI);
    static void CloseHideOutGaragesBeforeSave();
    static void PlayerArrestedOrDied();
    static char MessageIDString[8];
    static bool Save();
    static bool Load();
    static Int16 FindGarageIndex(char *pName);
    static bool IsGarageOpen(Int16 NumGarage);
    static bool IsGarageClosed(Int16 NumGarage);
    static void SetTargetCarForMissionGarage(Int16 NumGarage, CAutomobile *pCar);
    static void DeActivateGarage(Int16 NumGarage);
    static void ActivateGarage(Int16 NumGarage);
    static void ChangeGarageType(Int16 NumGarage, UInt8 NewType, UInt32 ModelIndexToBeCollected);
    static bool NoResprays;
    static void AllRespraysCloseOrOpen(bool bOpen);
};
