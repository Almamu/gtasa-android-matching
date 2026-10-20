// Partial: declarations are added as decompiled units need them.
#pragma once

class CRadar
{
public:
    static void Draw3dMarkers();
    static void DrawMap();
    static void DrawBlips(float circleSize);
    static bool Save();
    static bool Load();
};
