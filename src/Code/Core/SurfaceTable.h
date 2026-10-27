// Partial: declarations are added as decompiled units need them.
#pragma once

#include "dma.h"
#include "../Renderer/skidmarks.h"

class CColPoint;

typedef struct
{
    int8 tyreGrip;
    int8 wetMult;
    uint32 adhesionGroup : 3;
    uint32 skidmarkType : 2;
    uint32 frictionEffect : 3;
    uint32 bulletFx : 3;
    uint32 isSoftLanding : 1;
    uint32 isSeeThrough : 1;
    uint32 isShootThrough : 1;
    uint32 isSand : 1;
    uint32 isWater : 1;
    uint32 isShallowWater : 1;
    uint32 isBeach : 1;
    uint32 isSteepSlope : 1;
    uint32 isGlass : 1;
    uint32 isStairs : 1;
    uint32 isSkateable : 1;
    uint32 isPavement : 1;
    uint32 roughness : 2;
    uint32 flammability : 2;
    uint32 createsSparks : 1;
    uint32 cantSprintOn : 1;
    uint32 leavesFootsteps : 1;
    uint32 producesFootDust : 1;
    uint32 makesCarDirty : 1;
    uint32 makesCarClean : 1;
    uint32 createsWheelGrass : 1;
    uint32 createsWheelGravel : 1;
    uint32 createsWheelMud : 1;
    uint32 createsWheelDust : 1;
    uint32 createsWheelSand : 1;
    uint32 createsWheelSpray : 1;
    uint32 createsPlants : 1;
    uint32 createsObjects : 1;
    uint32 canClimb : 1;
    uint32 isAudioConcrete : 1;
    uint32 isAudioGrass : 1;
    uint32 isAudioSand : 1;
    uint32 isAudioGravel : 1;
    uint32 isAudioWood : 1;
    uint32 isAudioWater : 1;
    uint32 isAudioMetal : 1;
    uint32 isAudioLongGrass : 1;
    uint32 isAudioTile : 1;
} SurfaceInfo_t;

class SurfaceInfos_c
{
    float m_adhesiveLimitTable[36];
    SurfaceInfo_t m_surfaceInfos[209];
public:
    SurfaceInfos_c();
    ~SurfaceInfos_c();
    void Init();
    uint32 GetSurfaceIdFromName(char *surfaceName);
    int32 GetAdhesionGroup(uint32 surfaceId);
    float GetTyreGrip(uint32 surfaceId);
    float GetWetMultiplier(uint32 surfaceId);
    eSkidmarkType GetSkidmarkType(uint32 surfaceId);
    int32 GetFrictionEffect(uint32 surfaceId);
    int32 GetBulletFx(uint32 surfaceId);
    bool8 IsSoftLanding(uint32 surfaceId);
    bool8 IsSeeThrough(uint32 surfaceId);
    bool8 IsShootThrough(uint32 surfaceId);
    bool8 IsSand(uint32 surfaceId);
    bool8 IsWater(uint32 surfaceId);
    bool8 IsShallowWater(uint32 surfaceId);
    bool8 IsBeach(uint32 surfaceId);
    bool8 IsSteepSlope(uint32 surfaceId);
    bool8 IsGlass(uint32 surfaceId);
    bool8 IsStairs(uint32 surfaceId);
    bool8 IsSkateable(uint32 surfaceId);
    bool8 IsPavement(uint32 surfaceId);
    int32 GetRoughness(uint32 surfaceId);
    int32 GetFlammability(uint32 surfaceId);
    bool8 CreatesSparks(uint32 surfaceId);
    bool8 CantSprintOn(uint32 surfaceId);
    bool8 LeavesFootsteps(uint32 surfaceId);
    bool8 ProducesFootDust(uint32 surfaceId);
    bool8 MakesCarDirty(uint32 surfaceId);
    bool8 MakesCarClean(uint32 surfaceId);
    bool8 CreatesWheelGrass(uint32 surfaceId);
    bool8 CreatesWheelGravel(uint32 surfaceId);
    bool8 CreatesWheelMud(uint32 surfaceId);
    bool8 CreatesWheelDust(uint32 surfaceId);
    bool8 CreatesWheelSand(uint32 surfaceId);
    bool8 CreatesWheelSpray(uint32 surfaceId);
    bool8 CreatesPlants(uint32 surfaceId);
    bool8 CreatesObjects(uint32 surfaceId);
    bool8 CanClimb(uint32 surfaceId);
    bool8 IsAudioConcrete(uint32 surfaceId);
    bool8 IsAudioGrass(uint32 surfaceId);
    bool8 IsAudioSand(uint32 surfaceId);
    bool8 IsAudioGravel(uint32 surfaceId);
    bool8 IsAudioWood(uint32 surfaceId);
    bool8 IsAudioWater(uint32 surfaceId);
    bool8 IsAudioMetal(uint32 surfaceId);
    bool8 IsAudioLongGrass(uint32 surfaceId);
    bool8 IsAudioTile(uint32 surfaceId);
    float GetAdhesiveLimit(CColPoint &colPoint);
private:
    void LoadAdhesiveLimits();
    void LoadSurfaceInfos();
    void LoadSurfaceAudioInfos();
};

// Defined in SurfaceTable.cpp; that this header declares it is unconfirmed
extern SurfaceInfos_c g_surfaceInfos;
