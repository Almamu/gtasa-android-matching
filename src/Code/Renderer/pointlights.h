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
