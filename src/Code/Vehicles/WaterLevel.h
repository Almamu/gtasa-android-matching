// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"

class CVector;
class CObject;

enum eBeachToy
{
    BEACHTOY_BEACHBALL = 1,
    BEACHTOY_LOUNGE_WOOD_UP,
    BEACHTOY_LOUNGE_TOWEL_UP,
    BEACHTOY_LOUNGE_WOOD_DN,
    BEACHTOY_LOUNGE_ANY,
    BEACHTOY_LOTION,
    BEACHTOY_BEACHTOWEL01,
    BEACHTOY_BEACHTOWEL02,
    BEACHTOY_BEACHTOWEL03,
    BEACHTOY_BEACHTOWEL04,
    BEACHTOY_BEACHTOWEL_ANY,
};

class CWaterLevel
{
public:
    static void WaterLevelInitialise();
    struct waterFog
    {
        int16 minX[70];
        int16 minY[70];
        int16 maxX[70];
        int16 maxY[70];
        float z[70];
    };
    static bool m_bWaterFogScript;
    static void ScriptWaterFogToggle(bool n) { m_bWaterFogScript = n; }
    static bool GetWaterLevel(float x, float y, float z, float *pWaterZ, bool bForceResult, CVector *pNormal);
    static bool GetWaterLevelNoWaves(float x, float y, float z, float *pWaterZ, float *pBigWaves, float *pSmallWaves);
    static bool GetWaterDepth(const CVector &pos, float *pWaterDepth, float *pWaterZ, float *pGroundZ);
    static void FindNearestWaterAndItsFlow();
    static CObject *CreateBeachToy(const CVector &pos, eBeachToy beachToy);
};
