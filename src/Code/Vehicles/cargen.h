// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"

class CCarGenerator
{
    Int16 VisibleModel;
    uint8 car_remap1;
    uint8 car_remap2;
    Int16 nX;
    Int16 nY;
    Int16 nZ;
    UInt8 rot;
    UInt8 ChanceOfCarAlarm;
    UInt8 ChanceOfCarLocked;
    UInt8 bWaitUntilFarFromPlayer : 1;
    UInt8 bHighPriority : 1;
    UInt8 bActive : 1;
    UInt8 bPlayerHasAlreadyOwnedCar : 1;
    UInt8 bIgnorePopulationLimit : 1;
    UInt16 MinDelay;
    UInt16 MaxDelay;
    UInt32 NextGen;
    Int16 LatestCarID;
    UInt16 GenerateCount;
    uint8 m_level;
    uint8 m_used;
public:
    void SwitchOn();
};

class CTheCarGenerators
{
    static CCarGenerator CarGeneratorArray[500];
public:
    static CCarGenerator *GetCarGenerator(UInt16 Index) { return &CarGeneratorArray[Index]; }
    static Int32 CreateCarGenerator(const float x, const float y, const float z, const float rot, const int VisMod,
                                    const Int16 car_rmap1, const Int16 car_rmap2, const Bool8 high_priority,
                                    const UInt8 chance_of_alarm, const UInt8 chance_of_locked, const UInt16 imin_delay,
                                    const UInt16 imax_delay, const uint8 level, const Bool8 ignore_population_limit);
    static void RemoveCarGenerators(uint8 level);
    static bool Save();
    static bool Load();
};
