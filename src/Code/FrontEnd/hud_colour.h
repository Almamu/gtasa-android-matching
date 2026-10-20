// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Renderer/color.h"

class CHudColours
{
public:
    CRGBA value[16];
    CHudColours();
    ~CHudColours() {}
    CRGBA GetRGBA(uint8 colour_id);
    CRGBA GetRGB(uint8 colour_id, uint8 alpha);
    UInt32 GetIntColour(uint8 colour_id);
private:
    void SetRGBAValue(uint8 colour_id, uint8 r, uint8 g, uint8 b, uint8 a);
};

// defined in hud_colour.cpp
extern "C" CHudColours HudColour;
