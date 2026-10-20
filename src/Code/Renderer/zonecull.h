#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CZoneDef
{
public:
    Int16 CornerX;  // 0x0
    Int16 CornerY;  // 0x2
    Int16 Vec1X;  // 0x4
    Int16 Vec1Y;  // 0x6
    Int16 Vec2X;  // 0x8
    Int16 Vec2Y;  // 0xa
    Int16 MinZ;  // 0xc
    Int16 MaxZ;  // 0xe

    bool IsPointWithin(CVector TestCoors);
    CVector FindCenter();
    void FindBoundingBox(CVector *pMin, CVector *pMax);
};

class CAttributeZone
{
public:
    CZoneDef ZoneDef;  // 0x0
    Int16 Flags;  // 0x10
};

class CMirrorAttributeZone
{
public:
    CZoneDef ZoneDef;  // 0x0
    float MirrorV;  // 0x10
    Int8 MirrorNormalX;  // 0x14
    Int8 MirrorNormalY;  // 0x15
    Int8 MirrorNormalZ;  // 0x16
    Int8 Flags;  // 0x17
};

class CCullZones
{
public:
    static Int32 NumAttributeZones;
    static Int32 NumMirrorAttributeZones;
    static Int32 NumTunnelAttributeZones;
    static Int32 CurrentFlags_Camera;
    static Int32 CurrentFlags_Player;
    static bool bMilitaryZonesDisabled;
    static CAttributeZone aAttributeZones[1300];
    static CAttributeZone aTunnelAttributeZones[40];
    static CMirrorAttributeZone aMirrorAttributeZones[72];
    static bool bRenderCullzones;

    static void Init();
    static void Update();
    static Int32 FindAttributesForCoors(CVector TestCoors);
    static Int32 FindTunnelAttributesForCoors(CVector TestCoors);
    static CMirrorAttributeZone *FindMirrorAttributesForCoors(CVector TestCoors);
    static CAttributeZone *FindZoneWithStairsAttributeForPlayer();
    static void AddCullZone(const CVector &posn, float ArgVec1X, float ArgVec1Y, float ArgMinZ, float ArgVec2X,
                            float ArgVec2Y, float ArgMaxZ, UInt16 ArgFlags, Int16 ArgWantedLevelDrop);
    static void AddMirrorAttributeZone(const CVector &posn, float ArgVec1X, float ArgVec1Y, float ArgMinZ,
                                       float ArgVec2X, float ArgVec2Y, float ArgMaxZ, UInt16 ArgFlags,
                                       float ArgMirrorV, float ArgMirrorNormalX, float ArgMirrorNormalY,
                                       float ArgMirrorNormalZ);
    static void AddTunnelAttributeZone(const CVector &posn, float ArgVec1X, float ArgVec1Y, float ArgMinZ,
                                       float ArgVec2X, float ArgVec2Y, float ArgMaxZ, UInt16 ArgFlags);
    static bool CamCloseInForPlayer();
    static bool CamStairsForPlayer();
    static bool Cam1stPersonForPlayer();
    static bool NoPolice();
    static bool PoliceAbandonCars();
    static bool InRoomForAudio();
    static bool FewerCars();
    static bool FewerPeds();
    static bool CamNoRain();
    static bool PlayerNoRain();
    static bool DoINeedToLoadCollision();
    static bool DoExtraAirResistanceForPlayer();
};
