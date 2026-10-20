#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CWindModifier
{
public:
    CVector Coors;  // 0x0
    Int32 Type;  // 0xc
    float Multiplier;  // 0x10
};

class CWindModifiers
{
public:
    static Int32 Number;
    static CWindModifier Array[16];

    static void Update() { Number = 0; }
    static void RegisterOne(CVector Coors, Int32 Type, float Multiplier);
    static bool FindWindModifier(CVector Coors, float *pX, float *pY);
};
