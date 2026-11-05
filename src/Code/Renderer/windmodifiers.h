#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

// Names ours, not the original's (unconfirmed); defines, as the original's units have no enum for them in the DWARF
#define NUM_WINDMODIFIERS 16
#define WINDMODIFIER_HELI 1  // a helicopter's rotor wash (CHeli)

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
    static CWindModifier Array[NUM_WINDMODIFIERS];

    static void Update() { Number = 0; }
    static void RegisterOne(CVector Coors, Int32 Type, float Multiplier);
    static bool FindWindModifier(CVector Coors, float *pX, float *pY);
};
