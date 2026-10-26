// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Weapons/WeaponInfo.h"

class CObject;

class CPickup
{
public:
    float CurrentValue;
    CObject *pObject;
    Int32 MonetaryValue;
    UInt32 RegenerationTime;
    Int16 CoorsX;
    Int16 CoorsY;
    Int16 CoorsZ;
    UInt16 MoneyPerDay;
    UInt16 MI;
    UInt16 ReferenceIndex;
    UInt8 Type;
    UInt8 State : 1;
    UInt8 bNoAmmo : 1;
    UInt8 bHelpMessageDisplayed : 1;
    UInt8 bIsPickupNearby : 1;
    UInt8 TextIndex : 3;
    CVector GetCoors() { return CVector(CoorsX / 8.0f, CoorsY / 8.0f, CoorsZ / 8.0f); }
};

class CPickups
{
public:
    static CPickup aPickUps[620];
    static void PassTime(UInt32 Time);
    static bool Save();
    static bool GivePlayerGoodiesWithPickUpMI(UInt16 MI, Int32 Player);
    static bool Load();
    static void RemovePickupObjects();
    static void RemovePickUpsInArea(float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
    static void UpdateMoneyPerDay(Int32 PickUpNum, UInt16 NewVal);
    static Int32 GenerateNewOne(CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate,
                                bool highPriority, char *pMessage);
    static Int32 GenerateNewOne_WeaponType(CVector pos, eWeaponType weaponType, uint8 type, uint32 ammo,
                                           bool highPriority, char *pMessage);
    static bool IsPickUpPickedUp(Int32 PickUpNum);
    static Int32 ModelForWeapon(eWeaponType WeaponType);
    static void RemovePickUp(Int32 PickUpNum);
    static int32 GetActualPickupIndex(int32 Index);
};
