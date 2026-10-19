// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CWeather
{
public:
    static float Rain;
    static float TrafficLightsBrightness;
    // the body is from its inlined copies (CEventAttractor::AffectsPed)
    static bool IsRaining() { return Rain >= 0.2f; }
};
