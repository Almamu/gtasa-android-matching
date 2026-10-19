// Partial: declarations are added as decompiled units need them.
#pragma once

#include "color.h"
#include "../Maths/Vector.h"

class CSpecialFX
{
public:
    static bool bSnapShotActive;
};

class CBrightLights
{
public:
    static void RenderOutGeometryBuffer();
    static void RegisterOne(CVector Coors, CVector Up, CVector Side, CVector Front, UInt8 Type, UInt8 Red, UInt8 Green, UInt8 Blue);
};

class CShinyTexts
{
public:
    static void RegisterOne(CVector Coors1, CVector Coors2, CVector Coors3, CVector Coors4, float Tex1U, float Tex1V, float Tex2U, float Tex2V, float Tex3U, float Tex3V, float Tex4U, float Tex4V, UInt8 Type, UInt8 Red, UInt8 Green, UInt8 Blue, float Range);
};

// Every unit that includes this header gets its own copies, built by its static initializer
static const CRGBA COLMISSIONMARKER(255, 0, 0, 255);
static const CRGBA COLMISSIONARROW(255, 255, 0, 255);
static const CRGBA COLMISSIONTUBE(255, 0, 0, 100);
static const CRGBA COLMISSIONTORUS(255, 0, 0, 255);
