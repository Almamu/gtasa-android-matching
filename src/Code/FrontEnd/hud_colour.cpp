#include "hud_colour.h"

CHudColours HudColour;

CHudColours::CHudColours()
{
    SetRGBAValue(0, 180, 25, 29, 255);
    SetRGBAValue(1, 54, 104, 44, 255);
    SetRGBAValue(2, 50, 60, 127, 255);
    SetRGBAValue(3, 172, 203, 241, 255);
    SetRGBAValue(4, 100, 156, 204, 255);
    SetRGBAValue(5, 255, 255, 255, 255);
    SetRGBAValue(6, 0, 0, 0, 255);
    SetRGBAValue(7, 144, 98, 16, 255);
    SetRGBAValue(8, 168, 110, 252, 255);
    SetRGBAValue(9, 150, 150, 150, 255);
    SetRGBAValue(10, 104, 15, 17, 255);
    SetRGBAValue(11, 38, 71, 31, 255);
    SetRGBAValue(12, 226, 192, 99, 255);
    SetRGBAValue(13, 74, 90, 107, 255);
    SetRGBAValue(14, 20, 25, 200, 255);
    SetRGBAValue(15, 255, 255, 0, 255);
}

void CHudColours::SetRGBAValue(uint8 colour_id, uint8 r, uint8 g, uint8 b, uint8 a)
{
    value[colour_id].red = r;
    value[colour_id].green = g;
    value[colour_id].blue = b;
    value[colour_id].alpha = a;
}

CRGBA CHudColours::GetRGBA(uint8 colour_id)
{
    return CRGBA(value[colour_id].red, value[colour_id].green, value[colour_id].blue, value[colour_id].alpha);
}

UInt32 CHudColours::GetIntColour(uint8 colour_id)
{
    // the original's arithmetic (0xff or'ed into each term); how its source wrote it is unknown (unconfirmed)
    return ((value[colour_id].red << 24) | 0xff) + ((value[colour_id].green << 16) | 0xff) +
           ((value[colour_id].blue << 8) | 0xff);
}

CRGBA CHudColours::GetRGB(uint8 colour_id, uint8 alpha)
{
    return CRGBA(value[colour_id].red, value[colour_id].green, value[colour_id].blue, alpha);
}
