#pragma once

#include "Endianness.h"
#include "dma.h"

int32 align4bytes(int32 value);

class CGeneral
{
protected:
    static uint32 RandNumb;
public:
    static float GetAngleBetweenPoints(float fX1, float fY1, float fX2, float fY2);
    static float GetRadianAngleBetweenPoints(float fX1, float fY1, float fX2, float fY2);
    static float LimitAngle(float fLimitAngle);
    static float LimitRadianAngle(float fLimitAngle);
    static float GetATanOfXY(float X, float Y);
    static uint16 GetNodeHeadingFromVector(float x, float y);
    static void SetRandomSeed(uint32 seed);
    static int32 GetRandomNumber16();
    static int32 GetRandomNumber();
    static float GetRandomNumberInRange(float min, float max);
    static int32 GetRandomNumberInRange(int32 min, int32 max);
    static bool GetRandomTrueFalse();
    static int faststrcmp(const char *pString1, const char *pString2);
    static int faststricmp(const char *pString1, const char *pString2);
    static int faststrncmp(const char *pString1, const char *pString2, UInt32 Num);
    static bool SolveQuadratic(const float a, const float b, const float c, float &xminus, float &xplus);
};
