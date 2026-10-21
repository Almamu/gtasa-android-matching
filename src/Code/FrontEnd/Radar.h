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

enum eBlipDisplay
{
    BLIPDISPLAY_NEITHER,
    BLIPDISPLAY_MARKERONLY,
    BLIPDISPLAY_BLIPONLY,
    BLIPDISPLAY_BOTH,
};

class CRadar
{
public:
    static void RemoveRadarSections();
    static int32 SetEntityBlip(eBlipType BlpType, Int32 IndexInPool, UInt32 nColour, eBlipDisplay DispFlag,
                               Char *pScriptName);
    static void ClearBlipForEntity(eBlipType BlpType, Int32 IndexInPool);
    static void ChangeBlipColour(int32 nIndex, UInt32 nNewColour);
    static void ChangeBlipScale(int32 nIndex, int32 NewScale);
    static void Draw3dMarkers();
    static void DrawMap();
    static void DrawBlips(float circleSize);
    static bool Save();
    static bool Load();
};
