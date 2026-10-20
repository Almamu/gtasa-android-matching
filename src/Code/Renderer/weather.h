// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CWeather
{
public:
    static Int16 WeatherRegion;
    static float Rain;
    static float Wind;
    static float TrafficLightsBrightness;
    static float CloudCoverage;
    static float Foggyness;
    static bool LightningFlash;
    // the body is from its inlined copies (CEventAttractor::AffectsPed)
    static bool IsRaining() { return Rain >= 0.2f; }
};
