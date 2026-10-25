// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"

class CVector;

class CWaterLevel
{
public:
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
};
