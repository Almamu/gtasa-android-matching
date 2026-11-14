#include "pointlights.h"
#include "Sprite.h"
#include "clouds.h"
#include "weather.h"
#include "../Animation/CutsceneMgr.h"
#include "../Collision/ColPoint.h"
#include "../Core/Camera.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Maths/Maths.h"
#include "../RwStuff/lights.h"
#include "../RwStuff/setup.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"

Int32 CPointLights::NumLights;
CRegisteredPointLight CPointLights::aLights[NUM_POINTLIGHTS];
CVector CPointLights::aCachedMapReads[NUM_CACHED_MAP_READS];
float CPointLights::aCachedMapReadResults[NUM_CACHED_MAP_READS];
Int32 CPointLights::NextCachedValue;

static const float FogSizes[8] = {1.3f, 2.0f, 1.7f, 2.0f, 1.4f, 2.1f, 1.5f, 2.3f};

void CPointLights::Init()
{
    Int32 C;

    for (C = 0; C < NUM_CACHED_MAP_READS; C++)
    {
        aCachedMapReads[C] = CVector(0.0f, 0.0f, 0.0f);
        aCachedMapReadResults[C] = 0.0f;
    }
    NextCachedValue = 0;
}

void CPointLights::AddLight(UInt8 Type, CVector Coors, CVector Dir, float Range, float Red, float Green, float Blue,
                            UInt8 FogEffect, bool bCastsShadowFromPlayerCarAndPed, CEntity *pArgCastingEntity)
{
    float DiffX, DiffY, Distance, Mult;

    DiffX = Coors.x - TheCamera.GetPosition().x;
    if (DiffX < Range + 15.0f && DiffX > -(Range + 15.0f))
    {
        DiffY = Coors.y - TheCamera.GetPosition().y;
        if (DiffY < Range + 15.0f && DiffY > -(Range + 15.0f))
        {
            if (NumLights < NUM_POINTLIGHTS)
            {
                Distance = CMaths::Sqrt(DiffX * DiffX + DiffY * DiffY +
                                        (Coors.z - TheCamera.GetPosition().z) * (Coors.z - TheCamera.GetPosition().z));
                if (Distance < Range + 15.0f)
                {
                    aLights[NumLights].Type = Type;
                    aLights[NumLights].FogEffect = FogEffect;
                    aLights[NumLights].Coors = Coors;
                    aLights[NumLights].Dir = Dir;
                    aLights[NumLights].Range = Range;
                    aLights[NumLights].bCastsShadowFromPlayerCarAndPed = bCastsShadowFromPlayerCarAndPed;
                    aLights[NumLights].pCastingEntity = pArgCastingEntity;

                    if (Distance < (Range + 15.0f) * 0.75f)
                    {
                        aLights[NumLights].Red = Red;
                        aLights[NumLights].Green = Green;
                        aLights[NumLights].Blue = Blue;
                    }
                    else
                    {
                        Mult = 1.0f - (Distance / (Range + 15.0f) - 0.75f) * 4.0f;
                        aLights[NumLights].Red = Mult * Red;
                        aLights[NumLights].Green = Mult * Green;
                        aLights[NumLights].Blue = Mult * Blue;
                    }
                    NumLights++;
                }
            }
        }
    }
}

float CPointLights::GenerateLightsAffectingObject(const CVector *pCoors, float *pPointLightsTotal, CEntity *pEntity)
{
    float Range, DeltaX, DeltaY, DeltaZ, Distance, Multiplier;
    float LightMult, DistScaled, RDistance, DirX, DirY, DirZ, DotPr;
    Int16 Light;

    LightMult = 1.0f;

    for (Light = 0; Light < NumLights; Light++)
    {
        if (aLights[Light].Type != PLTYPE_ONLYFOGEFFECT_ALWAYS && aLights[Light].Type != PLTYPE_ONLYFOGEFFECT)
        {
            Range = aLights[Light].Range;
            DeltaX = aLights[Light].Coors.x - pCoors->x;
            if (DeltaX > -Range && DeltaX < Range)
            {
                DeltaY = aLights[Light].Coors.y - pCoors->y;
                if (DeltaY > -Range && DeltaY < Range)
                {
                    DeltaZ = aLights[Light].Coors.z - pCoors->z;
                    if (DeltaZ > -Range && DeltaZ < Range)
                    {
                        Distance = CMaths::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY + DeltaZ * DeltaZ);
                        if (Distance < Range)
                        {
                            if (aLights[Light].Type == PLTYPE_ANTILIGHT)
                            {
                                LightMult *= Distance / Range;
                            }
                            else
                            {
                                DistScaled = Distance / Range;
                                Multiplier = 1.0f - DistScaled;

                                if (pPointLightsTotal)
                                {
                                    const float inv3 = 1.0f / 3.0f;
                                    *pPointLightsTotal += CMaths::MultNorm(Multiplier, aLights[Light].Red) * inv3;
                                    *pPointLightsTotal += CMaths::MultNorm(Multiplier, aLights[Light].Green) * inv3;
                                    *pPointLightsTotal += CMaths::MultNorm(Multiplier, aLights[Light].Blue) * inv3;
                                }

                                Multiplier = CMaths::MultNorm(Multiplier, Multiplier);

                                if (Distance != 0.0f)
                                {
                                    RDistance = 1.0f / Distance;
                                    DirX = CMaths::MultNorm(DeltaX, RDistance);
                                    DirY = CMaths::MultNorm(DeltaY, RDistance);
                                    DirZ = CMaths::MultNorm(DeltaZ, RDistance);

                                    if (aLights[Light].Type == PLTYPE_DIRECTIONAL &&
                                        aLights[Light].pCastingEntity != pEntity)
                                    {
                                        DotPr = CMaths::MultNorm(DirX, aLights[Light].Dir.x) +
                                                CMaths::MultNorm(DirY, aLights[Light].Dir.y) +
                                                CMaths::MultNorm(DirZ, aLights[Light].Dir.z);
                                        Multiplier *= CMaths::Max((-0.5f - DotPr) * 2.0f, 0.0f);
                                    }

                                    if (Multiplier > 0.0f)
                                    {
                                        AddAnExtraDirectionalLight(Scene.world, DirX, DirY, DirZ,
                                                                   CMaths::MultNorm(Multiplier, aLights[Light].Red),
                                                                   CMaths::MultNorm(Multiplier, aLights[Light].Green),
                                                                   CMaths::MultNorm(Multiplier, aLights[Light].Blue));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return LightMult;
}

float CPointLights::GetLightMultiplier(const CVector *pCoors)
{
    float DeltaX, DeltaY, DeltaZ;
    float Range, Multiplier;
    float Distance, DistScaled;
    float lightMult = 1.0f;
    float lightTotal = 0.0f;
    Int16 Light;

    for (Light = 0; Light < NumLights; Light++)
    {
        if (aLights[Light].Type != PLTYPE_ONLYFOGEFFECT_ALWAYS && aLights[Light].Type != PLTYPE_ONLYFOGEFFECT)
        {
            Range = aLights[Light].Range;
            DeltaX = aLights[Light].Coors.x - pCoors->x;
            if (DeltaX > -Range && DeltaX < Range)
            {
                DeltaY = aLights[Light].Coors.y - pCoors->y;
                if (DeltaY > -Range && DeltaY < Range)
                {
                    DeltaZ = aLights[Light].Coors.z - pCoors->z;
                    if (DeltaZ > -Range && DeltaZ < Range)
                    {
                        Distance = CMaths::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY + DeltaZ * DeltaZ);
                        if (Distance < Range)
                        {
                            DistScaled = Distance / Range;
                            if (aLights[Light].Type == PLTYPE_ANTILIGHT)
                            {
                                lightMult *= DistScaled;
                            }
                            else
                            {
                                Multiplier = 1.0f - DistScaled;

                                const float inv3 = 1.0f / 3.0f;
                                lightTotal += CMaths::MultNorm(Multiplier, aLights[Light].Red) * inv3;
                                lightTotal += CMaths::MultNorm(Multiplier, aLights[Light].Green) * inv3;
                                lightTotal += CMaths::MultNorm(Multiplier, aLights[Light].Blue) * inv3;
                            }
                        }
                    }
                }
            }
        }
    }

    return lightTotal + lightMult;
}

void CPointLights::RemoveLightsAffectingObject()
{
    RemoveExtraDirectionalLights(Scene.world);
}

void CPointLights::RenderFogEffect()
{
    Int32 Light, X, Y;
    Int16 Index;
    // The DWARF declares the original's temporaries at function scope (lines 367-371), before Strength (372) and Size
    // (378), so they're early in mem2reg's list: the first SROA then processes Size before Strength, and Strength's phi
    // comes first (arm64's select order). Declared in the inner scopes, they pull Strength ahead of Size (#1961).
    RwV3d ScreenPos;
    float MinX, MaxX, MinY, MaxY;
    float DiffX, DiffY, DotP, DistSq, DiffX2, DiffY2, DiffZ2, DotP2, LenSq, PerpSq, Dist, CamDist;
    float Intensity, LengthRel;
    float Strength;
    CColPoint TestColPoint;
    CEntity *TestEntity;
    float Size;

    if (CCutsceneMgr::IsCutsceneRunning())
        return;

    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCloudTex[0]));

    CSprite::InitSpriteBuffer();

    for (Light = 0; Light < NumLights; Light++)
    {
        if (aLights[Light].FogEffect == FOGEFF_ON || aLights[Light].FogEffect == FOGEFF_ALWAYS)
        {
            if (aLights[Light].FogEffect == FOGEFF_ON)
            {
                Strength = CWeather::Foggyness;
                Size = 9.0f;
            }
            else
            {
                Strength = 0.4f;
                Size = 3.0f;
            }

            if (Strength != 0.0f)
            {
                switch (aLights[Light].Type)
                {
                case PLTYPE_DIRECTIONAL:
                {
                    CVector LightEnd = aLights[Light].Coors + aLights[Light].Dir * 12.0f;

                    if (LightEnd.x < aLights[Light].Coors.x)
                    {
                        MinX = LightEnd.x;
                        MaxX = aLights[Light].Coors.x;
                    }
                    else
                    {
                        MinX = aLights[Light].Coors.x;
                        MaxX = LightEnd.x;
                    }
                    if (LightEnd.y < aLights[Light].Coors.y)
                    {
                        MinY = LightEnd.y;
                        MaxY = aLights[Light].Coors.y;
                    }
                    else
                    {
                        MinY = aLights[Light].Coors.y;
                        MaxY = LightEnd.y;
                    }

                    MinX -= 5.0f;
                    MaxX += 5.0f;
                    MinY -= 5.0f;
                    MaxY += 5.0f;

                    for (X = (Int32)MinX / 4 * 4; X <= (Int32)MaxX + 4; X += 4)
                    {
                        for (Y = (Int32)MinY / 4 * 4; Y <= (Int32)MaxY + 4; Y += 4)
                        {
                            if ((X ^ Y) & 4)
                            {
                                Index = ((X ^ Y) >> 3) & 7;

                                DiffX = X - aLights[Light].Coors.x;
                                DiffY = Y - aLights[Light].Coors.y;
                                DotP = DiffX * aLights[Light].Dir.x + DiffY * aLights[Light].Dir.y;
                                if (DotP > 0.0f && DotP < 12.0f)
                                {
                                    DistSq = DiffX * DiffX + DiffY * DiffY;
                                    DistSq -= DotP * DotP;

                                    if (DistSq < 25.0f)
                                    {
                                        CVector FogPos(X, Y, aLights[Light].Coors.z + 10.0f);
                                        if (CWorld::ProcessVerticalLine(FogPos, FogPos.z - 20.0f, TestColPoint,
                                                                        TestEntity, true, false, false, false, true,
                                                                        false, NULL))
                                        {
                                            FogPos.z = TestColPoint.GetPosition().z + 1.3f;

                                            DiffX2 = X - aLights[Light].Coors.x;
                                            DiffY2 = Y - aLights[Light].Coors.y;
                                            DiffZ2 = FogPos.z - aLights[Light].Coors.z;
                                            DotP2 = DiffX2 * aLights[Light].Dir.x + DiffY2 * aLights[Light].Dir.y +
                                                    DiffZ2 * aLights[Light].Dir.z;
                                            if (DotP2 > 0.0f && DotP2 < 12.0f)
                                            {
                                                LenSq = DiffX2 * DiffX2 + DiffY2 * DiffY2 + DiffZ2 * DiffZ2;
                                                PerpSq = LenSq - DotP2 * DotP2;

                                                if (PerpSq < 25.0f)
                                                {
                                                    LengthRel = CMaths::Sqrt(LenSq);
                                                    Intensity = Strength * 50.0f * DotP2 / LengthRel;
                                                    Intensity *= 1.0f - (DotP2 / 12.0f) * (DotP2 / 12.0f);
                                                    Intensity *= 1.0f - (CMaths::Sqrt(PerpSq) / 5.0f) *
                                                                            (CMaths::Sqrt(PerpSq) / 5.0f);

                                                    // Declared here, as the DWARF's scope for them (line 524) says: their lifetime
                                                    // markers decide where the light pointers are reloaded.
                                                    float ScaleX, ScaleY;
                                                    if (CSprite::CalcScreenCoors(CVector(X, Y, FogPos.z), &ScreenPos,
                                                                                 &ScaleX, &ScaleY, true, true))
                                                    {
                                                        const float RecipZ = 1.0f / ScreenPos.z;
                                                        CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
                                                            ScreenPos.x, ScreenPos.y, ScreenPos.z,
                                                            FogSizes[Index] * ScaleX, FogSizes[Index] * ScaleY,
                                                            Intensity * aLights[Light].Red,
                                                            Intensity * aLights[Light].Green,
                                                            Intensity * aLights[Light].Blue, Intensity, RecipZ,
                                                            (CTimer::GetTimeInMilliseconds() & 8191) * (6.28 / 8192.0),
                                                            255);
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    break;
                }
                case PLTYPE_POINTLIGHT:
                case PLTYPE_ONLYFOGEFFECT_ALWAYS:
                case PLTYPE_ONLYFOGEFFECT:
                {
                    float GroundZ;
                    if (ProcessVerticalLineUsingCache(aLights[Light].Coors, &GroundZ))
                    {
                        MinX = aLights[Light].Coors.x - Size;
                        MaxX = Size + aLights[Light].Coors.x;
                        MinY = aLights[Light].Coors.y - Size;
                        MaxY = Size + aLights[Light].Coors.y;

                        for (X = (Int32)MinX / 2 * 2; X <= (Int32)MaxX + 2; X += 2)
                        {
                            for (Y = (Int32)MinY / 2 * 2; Y <= (Int32)MaxY + 2; Y += 2)
                            {
                                if (((X / 2) ^ (Y / 2)) & 1)
                                {
                                    Index = (((X / 2) ^ (Y / 2)) >> 1) & 7;

                                    Dist = CMaths::Sqrt((X - aLights[Light].Coors.x) * (X - aLights[Light].Coors.x) +
                                                        (Y - aLights[Light].Coors.y) * (Y - aLights[Light].Coors.y));
                                    if (Dist < Size)
                                    {
                                        CamDist = CMaths::Sqrt(
                                            (X - TheCamera.GetPosition().x) * (X - TheCamera.GetPosition().x) +
                                            (Y - TheCamera.GetPosition().y) * (Y - TheCamera.GetPosition().y));
                                        if (CamDist < 15.0f)
                                        {
                                            float CamFade;
                                            if (CamDist < 7.5f)
                                                CamFade = 1.0f;
                                            else
                                                CamFade = 1.0f - (CamDist - 7.5f) / 7.5f;

                                            Intensity =
                                                Strength * 37.0f * (1.0f - (Dist / Size) * (Dist / Size)) * CamFade;

                                            CVector FogPos(X, Y, GroundZ + 1.6f);
                                            float ScaleX, ScaleY;
                                            if (CSprite::CalcScreenCoors(FogPos, &ScreenPos, &ScaleX, &ScaleY, true,
                                                                         true))
                                            {
                                                const float RecipZ = 1.0f / ScreenPos.z;
                                                CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
                                                    ScreenPos.x, ScreenPos.y, ScreenPos.z, FogSizes[Index] * ScaleX,
                                                    FogSizes[Index] * ScaleY * 0.7f, Intensity * aLights[Light].Red,
                                                    Intensity * aLights[Light].Green, Intensity * aLights[Light].Blue,
                                                    Intensity, RecipZ,
                                                    ((CTimer::GetTimeInMilliseconds() + Index * 2300) & 32767) *
                                                        (6.28 / 32768.0),
                                                    255);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    break;
                }
                }
            }
        }
    }

    CSprite::FlushSpriteBuffer();
}

bool CPointLights::ProcessVerticalLineUsingCache(CVector Coors, float *pResult)
{
    for (int32 C = 0; C < NUM_CACHED_MAP_READS; C++)
    {
        if (aCachedMapReads[C] == Coors)
        {
            *pResult = aCachedMapReadResults[C];
            return true;
        }
    }

    CColPoint TestColPoint;
    CEntity *TestEntity;

    if (CWorld::ProcessVerticalLine(Coors, Coors.z - 20.0f, TestColPoint, TestEntity, true, false, false, false, true,
                                    false, NULL))
    {
        aCachedMapReads[NextCachedValue] = Coors;
        aCachedMapReadResults[NextCachedValue] = TestColPoint.GetPosition().z;
        NextCachedValue = (NextCachedValue + 1) % NUM_CACHED_MAP_READS;
        *pResult = TestColPoint.GetPosition().z;
        return true;
    }

    return false;
}
