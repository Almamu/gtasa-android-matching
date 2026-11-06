// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CEntity;
struct CRegisteredPointLight;
class CVector;

struct CRegisteredPointLight
{
    CVector Coors;
    CVector Dir;
    float Range;
    float Red;
    float Green;
    float Blue;
    CEntity *pCastingEntity;
    UInt8 Type;
    UInt8 FogEffect;
    bool bCastsShadowFromPlayerCarAndPed;
};

// Names ours, not the original's (unconfirmed)
#define NUM_POINTLIGHTS 32
#define NUM_CACHED_MAP_READS 32  // ProcessVerticalLineUsingCache's ring of ground heights

class CPointLights
{
public:
    // light types and fog effects (CRegisteredPointLight's Type and FogEffect): anonymous enums the DWARF declares in
    // CPointLights (pointlights.h lines 40 and 41)
    enum
    {
        PLTYPE_POINTLIGHT,
        PLTYPE_DIRECTIONAL,
        PLTYPE_ANTILIGHT,
        PLTYPE_ONLYFOGEFFECT_ALWAYS,
        PLTYPE_ONLYFOGEFFECT,
        PLTYPE_SMOG,
    };
    enum
    {
        FOGEFF_OFF,
        FOGEFF_ON,
        FOGEFF_ALWAYS,
    };

    static CRegisteredPointLight aLights[NUM_POINTLIGHTS];
    static Int32 NumLights;
    static CVector aCachedMapReads[NUM_CACHED_MAP_READS];
    static float aCachedMapReadResults[NUM_CACHED_MAP_READS];
    static Int32 NextCachedValue;
    static void Init();
    static void InitForFrame() { NumLights = 0; }
    static void AddLight(UInt8 Type, CVector Coors, CVector Dir, float Range, float Red, float Green, float Blue,
                         UInt8 FogEffect, bool bCastsShadowFromPlayerCarAndPed, CEntity *pArgCastingEntity);
    static float GenerateLightsAffectingObject(const CVector *pCoors, float *pPointLightsTotal, CEntity *pEntity);
    static void RemoveLightsAffectingObject();
    static float GetLightMultiplier(const CVector *pCoors);
    static void RenderFogEffect();
    static void RenderSmogEffect();
    static bool ProcessVerticalLineUsingCache(CVector Coors, float *pResult);
};

// old names, kept while users move to CPointLights::NAME (remove once none is left)
#define PLTYPE_POINTLIGHT CPointLights::PLTYPE_POINTLIGHT
#define PLTYPE_DIRECTIONAL CPointLights::PLTYPE_DIRECTIONAL
#define PLTYPE_ANTILIGHT CPointLights::PLTYPE_ANTILIGHT
#define PLTYPE_ONLYFOGEFFECT_ALWAYS CPointLights::PLTYPE_ONLYFOGEFFECT_ALWAYS
#define PLTYPE_ONLYFOGEFFECT CPointLights::PLTYPE_ONLYFOGEFFECT
#define PLTYPE_SMOG CPointLights::PLTYPE_SMOG
#define FOGEFF_OFF CPointLights::FOGEFF_OFF
#define FOGEFF_ON CPointLights::FOGEFF_ON
#define FOGEFF_ALWAYS CPointLights::FOGEFF_ALWAYS
