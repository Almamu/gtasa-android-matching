// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

enum eBlipType
{
    BLIPTYPE_UNUSED,
    BLIPTYPE_CAR,
    BLIPTYPE_CHAR,
    BLIPTYPE_OBJECT,
    BLIPTYPE_COORDS,
    BLIPTYPE_CONTACT,
    BLIPTYPE_SEARCHLIGHT,
    BLIPTYPE_PICKUP,
    BLIPTYPE_AIRSTRIP,
};

class CRadar
{
public:
    static void ClearBlipForEntity(eBlipType BlpType, Int32 IndexInPool);
    static void Draw3dMarkers();
    static void DrawMap();
    static void DrawBlips(float circleSize);
    static bool Save();
    static bool Load();
};
