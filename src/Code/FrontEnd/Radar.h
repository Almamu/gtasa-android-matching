// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Rect.h"
#include "../Maths/Vector2D.h"
#include "../Maths/Vector.h"

class CEntryExit;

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
    static void Initialise();
    static void LoadTextures();
    static void RemoveRadarSections();
    static void ClearBlip(Int32 BlipIndex);
    static int32 GetActualBlipArrayIndex(int32 Index);
    static void SetBlipAlwaysDisplayInZoom(int32 nIndex, Bool8 bAlwaysDisplay);
    static Int16 MapLegendList[250];
    static UInt16 MapLegendCounter;
    static void InitFrontEndMap();
    static void RequestMapSection(int32 x, int32 y);
    static void RemoveMapSection(int32 x, int32 y);
    static void DrawLegend(Int32 x_position, Int32 y_position, Int32 legend_list_num);
    static void SetMapCentreToPlayerCoords();
    static float LimitRadarPoint(CVector2D &radarPt);
    static void TransformScreenSpaceToRadarPoint(CVector2D &screenPt, CVector2D &radarPt);
    static void TransformRadarPointToScreenSpace(CVector2D &screenPt, const CVector2D &radarPt);
    static void TransformRealWorldPointToRadarSpace(CVector2D &radarPt, const CVector2D &worldPt);
    static void TransformRadarPointToRealWorldSpace(CVector2D &worldPt, const CVector2D &radar);
    static int32 SetCoordBlip(eBlipType BlpType, CVector vecPosition, UInt32 nColour, eBlipDisplay DispFlag,
                              Char *pScriptName);
    static int32 SetShortRangeCoordBlip(eBlipType BlpType, CVector vecPosition, UInt32 nColour, eBlipDisplay DispFlag,
                                        Char *pScriptName);
    static void SetBlipSprite(int32 nIndex, int32 BlipSprite);
    static void SetBlipFriendly(int32 nIndex, Bool8 bBlipIsFriendly);
    static void SetCoordBlipAppearance(int32 nIndex, UInt8 Appearance);
    static void SetBlipEntryExit(int32 nIndex, CEntryExit *pEntryExit);
    static void DrawRadarSectionMap(int32 x, int32 y, CRect Pos, float opacity);
    static void DrawRadarGangOverlay(bool bFullMap);
    static int32 SetEntityBlip(eBlipType BlpType, Int32 IndexInPool, UInt32 nColour, eBlipDisplay DispFlag,
                               Char *pScriptName);
    static void ClearBlipForEntity(eBlipType BlpType, Int32 IndexInPool);
    static void ChangeBlipColour(int32 nIndex, UInt32 nNewColour);
    static void ChangeBlipScale(int32 nIndex, int32 NewScale);
    static void ChangeBlipDisplay(int32 nIndex, eBlipDisplay NewDisplay);
    static void Draw3dMarkers();
    static void DrawMap();
    static void DrawBlips(float circleSize);
    static bool Save();
    static bool Load();
};
