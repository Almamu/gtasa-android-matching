// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CBird
{
public:
    CVector Coors;
    CVector Speed;
    CVector DesiredSpeed;
    float Orientation;
    UInt32 StartMovementTime;
    UInt32 FlapTime;
    float Scale;
    float Range;
    UInt8 Activity;
    UInt8 R;
    UInt8 G;
    UInt8 B;
    UInt8 WingR;
    UInt8 WingG;
    UInt8 WingB;
    bool bActive;
    bool bCircle;
};

class CBirds
{
public:
    // The DWARF's anonymous enum in CBirds (birds.h:117): the bird types
    enum
    {
        SEAGULL,
        VULTURE,
        PIGEON,
    };
    static Int32 NumberOfBirds;
    static bool bHasBirdBeenShot;
    static CVector BirdShotAt;
    static CBird aBirds[6];
    static void Init();
    static void Update();
    static void CreateNumberOfBirds(CVector CreationCoors, CVector TargetCoors, Int32 NumBirdsToBeCreated, Int32 Type,
                                    bool bLineTest);
    static void Render();
    static void Shutdown();
    static void HandleGunShot(const CVector *pShotStart, const CVector *pShotEnd);
};
