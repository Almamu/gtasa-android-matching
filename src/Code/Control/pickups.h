// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Weapons/WeaponInfo.h"

class CPickups
{
public:
    static bool Save();
    static bool GivePlayerGoodiesWithPickUpMI(UInt16 MI, Int32 Player);
    static bool Load();
    static void RemovePickupObjects();
    static void RemovePickUpsInArea(float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
    static Int32 GenerateNewOne(CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate,
                                bool highPriority, char *pMessage);
    static Int32 GenerateNewOne_WeaponType(CVector pos, eWeaponType weaponType, uint8 type, uint32 ammo,
                                           bool highPriority, char *pMessage);
    static bool IsPickUpPickedUp(Int32 PickUpNum);
    static void RemovePickUp(Int32 PickUpNum);
    static int32 GetActualPickupIndex(int32 Index);
};
