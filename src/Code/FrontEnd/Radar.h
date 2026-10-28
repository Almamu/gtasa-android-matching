// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Rect.h"
#include "../Maths/Vector2D.h"
#include "../Maths/Vector.h"

class CEntryExit;
class CRGBA;
class CSprite2d;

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

enum eCoordBlipAppearance
{
    COORD_BLIP_APPEARANCE_NORMAL,
    COORD_BLIP_APPEARANCE_FRIEND,
    COORD_BLIP_APPEARANCE_ENEMY,
};

typedef struct
{
    float pos_x;
    float pos_y;
    float dir;
    float length;
} sAirStripStruct;

typedef struct
{
    UInt32 nColour;
    int32 PoolIndex;
    CVector position;
    UInt16 ReferenceIndex;
    float fBlipMarkerScale;
    int16 nBlipScale;
    CEntryExit *pEntryExit;
    Int8 nBlipSprite;
    UInt8 bBright : 1;
    UInt8 bTrackingBlip : 1;
    UInt8 bShortRange : 1;
    UInt8 bFriendly : 1;
    UInt8 bBlipRemain : 1;
    UInt8 bBlipFade : 1;
    UInt8 nCoordBlipAppearance : 2;
    UInt8 nBlipDisplayFlag : 2;
    UInt8 BlipType : 4;
} sRadarTrace;

class CRadar
{
public:
    static CVector2D vec2DRadarOrigin;
    static Int16 MapLegendList[250];
    static UInt16 MapLegendCounter;
    static CRGBA ArrowBlipColour[6];
    static sRadarTrace ms_RadarTrace[250];
    static float m_radarRange;
    static CRect m_radarRect;

private:
    static int32 airstrip_blip;
    static uint8 airstrip_location;

public:
    static CSprite2d RadarBlipSprites[64];

private:
    static void ClearActualBlip(int32 ActualIndex);

public:
    static void Initialise();
    static void LoadTextures();
    static void RequestMapSection(int32 x, int32 y);
    static void RemoveMapSection(int32 x, int32 y);
    static void Shutdown();
    static int32 GetNewUniqueBlipIndex(int32 ArrayIndex);
    static int32 GetActualBlipArrayIndex(int32 Index);
    static void DrawMap();
    static void InitFrontEndMap();
    static void DrawCoordBlip(int32 BlipIndex, bool8 bDrawSpriteBlip, int nWidgetAlpha, float circleSize);
    static void DrawEntityBlip(int32 BlipIndex, bool8 bDrawSpriteBlip, int nWidgetAlpha, float circleSize);
    static void DrawLegend(Int32 x_position, Int32 y_position, Int32 legend_list_num);
    static void SetMapCentreToPlayerCoords();
    static void DrawBlips(float circleSize);
    static void Draw3dMarkers();
    static bool8 HasThisBlipBeenRevealed(int32 nIndex);
    static bool8 DisplayThisBlip(int32 nIndex, int8 force);
    static float LimitRadarPoint(CVector2D &radarPt);
    static void LimitToMap(float *pXPos, float *pYPos);
    static UInt8 CalculateBlipAlpha(float AlphaMultiplier);
    static void CalculateCachedSinCos();
    static void TransformScreenSpaceToRadarPoint(CVector2D &screenPt, CVector2D &radarPt);
    static void TransformRadarPointToScreenSpace(CVector2D &screenPt, const CVector2D &radarPt);
    static void TransformRealWorldPointToRadarSpace(CVector2D &radarPt, const CVector2D &worldPt);
    static void TransformRadarPointToRealWorldSpace(CVector2D &worldPt, const CVector2D &radar);
    static void TransformRealWorldToTexCoordSpace(CVector2D &texCoord, const CVector2D &worldPt, int32 tileX,
                                                  int32 tileY);
    static UInt32 GetRadarTraceColour(UInt32 nColourIndex, bool8 bBrightness, bool8 bFriend);
    static void ShowRadarTrace(float fXPos, float fYPos, UInt32 Size, UInt8 R, UInt8 G, UInt8 B, UInt8 A);
    static void ShowRadarTraceWithHeight(float fXPos, float fYPos, UInt32 Size, UInt8 R, UInt8 G, UInt8 B, UInt8 A,
                                         uint8 h);
    static void ShowRadarMarker(CVector vecTargetPos, UInt32 nColour, float fScale);
    static int32 SetCoordBlip(eBlipType BlpType, CVector vecPosition, UInt32 nColour, eBlipDisplay DispFlag,
                              Char *pScriptName);
    static int32 SetShortRangeCoordBlip(eBlipType BlpType, CVector vecPosition, UInt32 nColour, eBlipDisplay DispFlag,
                                        Char *pScriptName);
    static int32 SetEntityBlip(eBlipType BlpType, Int32 IndexInPool, UInt32 nColour, eBlipDisplay DispFlag,
                               Char *pScriptName);
    static void ClearBlipForEntity(eBlipType BlpType, Int32 IndexInPool);
    static void ClearBlip(int32 nIndex);
    static void ChangeBlipColour(int32 nIndex, UInt32 nNewColour);
    static void ChangeBlipBrightness(int32 nIndex, int32 OnOrOff);
    static void ChangeBlipScale(int32 nIndex, int32 NewScale);
    static void ChangeBlipDisplay(int32 nIndex, eBlipDisplay DispFlag);
    static void AddBlipToLegendList(bool8 ArrowBlip, int32 BlipIndex);
    static void SetRadarMarkerState(int32 ActualIndex, Bool8 NewState);
    static void SetupAirstripBlips();
    static void SetBlipSprite(int32 nIndex, int32 BlipSprite);
    static void SetBlipFade(int32 nIndex, Bool8 bFade);
    static void SetBlipAlwaysDisplayInZoom(int32 nIndex, Bool8 bAlwaysDisplay);
    static void SetCoordBlipAppearance(int32 nIndex, UInt8 Appearance);
    static void SetBlipFriendly(int32 nIndex, Bool8 bBlipIsFriendly);
    static void SetBlipEntryExit(int32 nIndex, CEntryExit *pEntryExit);
    static void DrawRotatingRadarSprite(CSprite2d *pSprite, float fXPos, float fYPos, float angle, float fScalingFactor,
                                        CRGBA colour);
    static void DrawRadarSprite(UInt16 SpriteID, float fXPos, float fYPos, UInt8 Alpha);
    static void DrawYouAreHereSprite(float fXPos, float fYPos);
    static void SetupRadarRect(int32 x, int32 y);
    static void StreamRadarSections(int32 x, int32 y);
    static void StreamRadarSections(const CVector &posn);
    static void RemoveRadarSections();
    static int32 ClipRadarPoly(CVector2D *pClipVerts, const CVector2D *pVerts);
    static void DrawRadarSection(int32 x, int32 y, int nWidgetAlpha);
    static void DrawRadarSectionMap(int32 x, int32 y, CRect Pos, float opacity);
    static void DrawAreaOnRadar(const CRect &rect, const CRGBA &rgba, bool bFullMap);
    static void DrawRadarGangOverlay(bool bFullMap);
    static void DrawRadarMask();
    static void DrawRadarMap();
    static bool Save();
    static bool Load();
    static Int32 GetBlipDifferenceToPlayer(const CVector);
};
