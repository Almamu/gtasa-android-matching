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

// light types and fog effects (anonymous in the DWARF, pointlights.h lines 40 and 41)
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

class CPointLights
{
public:
    static CRegisteredPointLight aLights[32];
    static Int32 NumLights;
    static CVector aCachedMapReads[32];
    static float aCachedMapReadResults[32];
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
