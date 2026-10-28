// Work in progress: 46 of the 57 functions in the compiled draft match, with all of the unit's data (the airstrip table,
// the blip sprite file names, the triangle-fan indices) and its static initializer. Left:
// - Not drafted: DrawBlips (2244 bytes), DrawEntityBlip (4240), DrawCoordBlip (1212), Draw3dMarkers (1108),
//   ShowRadarTraceWithHeight (988), DrawRadarSection (912), DrawRadarMask (904), DrawLegend (896),
//   SetupAirstripBlips (892), ClipRadarPoly (848), DrawRadarMap (760), DrawAreaOnRadar (720),
//   DrawRotatingRadarSprite (676).
// - Same size, not matching:
//   - SetCoordBlip (and SetShortRangeCoordBlip, which inlines it): the float 1.0 and the reference index swap
//     registers (r4/r6).
//   - LineRadarBoxCollision: &start.y and &end.y swap registers (r4/r5) in the last two edges. The condition order
//     (y >= -1 && y <= 1 && fRatio <= fFinalRatio) was found by trying all six orders.
//   - AddBlipToLegendList: only the inlined GetRadarTraceColour's case 7 (bFriend ? 14 : 0) compiles to a
//     movne where the original masks the bit.
//   - DrawMap: CGameLogic::IsCoopGameGoingOn()'s result is tested with cmp #1, the original with cbz; three
//     shapes of the test changed nothing.
//   - DrawYouAreHereSprite: the original falls through into the "displayed" branch, ours into the other; both
//     branch orders and an else-if were tried.
//   - StreamRadarSections(const CVector &): only its tail call's encoding (b vs b.w), which follows the layout.
// - Other sizes:
//   - SetCoordBlipAppearance (124 vs 108): the original returns as soon as the tracking bit is clear and shares
//     the halfword load; ours tests the appearance first. Switch and if forms tried.
//   - HasThisBlipBeenRevealed (108 vs 96), CalculateBlipAlpha (100 vs 96), IsPointInsideRadar (74 vs 72): the
//     original's shared "return true / 255 / false" block; single-exit and nested forms tried.
// Unconfirmed: the colour values (8 for coord blips, 7/1 for entity blips) and sprite ids are literals, since the
// DWARF has no enum for them.
#include "Radar.h"
#include "hud.h"
#include "Frontend.h"
#include "MobileMenu.h"
#include "HID.h"
#include "TouchInterface.h"
#include "Widget.h"
#include "hud_colour.h"
#include "../Core/Camera.h"
#include "../Core/Game.h"
#include "../Core/player.h"
#include "../Core/zones.h"
#include "../Peds/PlayerPed.h"
#include "../skeleton/skeleton.h"
#include "../Control/script.h"
#include "../RwStuff/handy.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Control/gamelogic.h"
#include "../Control/gangwars.h"
#include "../Vehicles/Vehicle.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Maths/Maths.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/specialfx.h"
#include "../Renderer/sprite2d.h"
#include "../RwStuff/TxdStore.h"
#include "../../RWMBR/SDK/src/batextur.h"
#include "../../RWMBR/SDK/src/texdb/batexdb.h"
#include <stdio.h>

RwTexture *gRadarTextures[144];
CSprite2d circleTex;

Int16 CRadar::MapLegendList[250];
UInt16 CRadar::MapLegendCounter;
CRGBA CRadar::ArrowBlipColour[6];
sRadarTrace CRadar::ms_RadarTrace[250];
CVector2D CRadar::vec2DRadarOrigin;
float CRadar::m_radarRange;
CRect CRadar::m_radarRect;
int32 CRadar::airstrip_blip;
uint8 CRadar::airstrip_location;
CSprite2d CRadar::RadarBlipSprites[64];

static float gTransformHeading;
static float gTransformSin;
static float gTransformCos;

sAirStripStruct airstrip_table[4] = {
    {1750.0f, -2494.0f, 180.0f, 1000.0f},
    {-1373.0f, 120.0f, 315.0f, 1500.0f},
    {1478.0f, 1461.0f, 90.0f, 1200.0f},
    {175.0f, 2502.0f, 180.0f, 1000.0f},
};

sFilename RadarBlipSpriteFilenames[64] = {
    {"", ""},
    {"", ""},
    {"radar_centre", ""},
    {"arrow", ""},
    {"radar_north", ""},
    {"radar_airYard", ""},
    {"radar_ammugun", ""},
    {"radar_barbers", ""},
    {"radar_BIGSMOKE", ""},
    {"radar_boatyard", ""},
    {"radar_burgerShot", ""},
    {"radar_bulldozer", ""},
    {"radar_CATALINAPINK", ""},
    {"radar_CESARVIAPANDO", ""},
    {"radar_chicken", ""},
    {"radar_CJ", ""},
    {"radar_CRASH1", ""},
    {"radar_diner", ""},
    {"radar_emmetGun", ""},
    {"radar_enemyAttack", ""},
    {"radar_fire", ""},
    {"radar_girlfriend", ""},
    {"radar_hostpital", ""},
    {"radar_LocoSyndicate", ""},
    {"radar_MADDOG", ""},
    {"radar_mafiaCasino", ""},
    {"radar_MCSTRAP", ""},
    {"radar_modGarage", ""},
    {"radar_OGLOC", ""},
    {"radar_pizza", ""},
    {"radar_police", ""},
    {"radar_propertyG", ""},
    {"radar_propertyR", ""},
    {"radar_race", ""},
    {"radar_RYDER", ""},
    {"radar_saveGame", ""},
    {"radar_school", ""},
    {"radar_qmark", ""},
    {"radar_SWEET", ""},
    {"radar_tattoo", ""},
    {"radar_THETRUTH", ""},
    {"radar_waypoint", ""},
    {"radar_TorenoRanch", ""},
    {"radar_triads", ""},
    {"radar_triadsCasino", ""},
    {"radar_tshirt", ""},
    {"radar_WOOZIE", ""},
    {"radar_ZERO", ""},
    {"radar_dateDisco", ""},
    {"radar_dateDrink", ""},
    {"radar_dateFood", ""},
    {"radar_truck", ""},
    {"radar_cash", ""},
    {"radar_Flag", ""},
    {"radar_gym", ""},
    {"radar_impound", ""},
    {"radar_light", ""},
    {"radar_runway", ""},
    {"radar_gangB", ""},
    {"radar_gangP", ""},
    {"radar_gangY", ""},
    {"radar_gangN", ""},
    {"radar_gangG", ""},
    {"radar_spray", ""},
};

void CRadar::Initialise()
{
    int32 i;

    airstrip_blip = 0;
    airstrip_location = 0;
    for (i = 0; i < 250; i++)
    {
        ClearActualBlip(i);
        ms_RadarTrace[i].ReferenceIndex = 1;
    }

    m_radarRange = 350.0f;

    for (i = 0; i < 144; i++)
    {
        char name[16];
        sprintf(name, "radar%02d", i);
    }
}

void CRadar::Shutdown()
{
    for (int32 i = 0; i < 64; i++)
    {
        RadarBlipSprites[i].Delete();
    }
    RemoveRadarSections();
    circleTex.Delete();
}

void CRadar::LoadTextures()
{
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("hud"), NULL);
    for (int32 i = 0; i < 64; i++)
    {
        RadarBlipSprites[i].SetTexture(RadarBlipSpriteFilenames[i].pBitmapFileName);
    }
    circleTex.SetTexture("target256");
    CTxdStore::PopCurrentTxd();
}

int32 CRadar::GetNewUniqueBlipIndex(int32 ArrayIndex)
{
    if (ms_RadarTrace[ArrayIndex].ReferenceIndex < 0xfffe)
        ms_RadarTrace[ArrayIndex].ReferenceIndex++;
    else
        ms_RadarTrace[ArrayIndex].ReferenceIndex = 1;
    return ArrayIndex | (ms_RadarTrace[ArrayIndex].ReferenceIndex << 16);
}

int32 CRadar::GetActualBlipArrayIndex(int32 Index)
{
    if (Index == -1)
        return -1;

    UInt16 ArrayIndex = (UInt16)Index;
    UInt16 ReferenceIndex = (UInt16)((UInt32)Index >> 16);
    if (ms_RadarTrace[ArrayIndex].ReferenceIndex != ReferenceIndex)
        return -1;

    if (!ms_RadarTrace[ArrayIndex].bTrackingBlip)
        return -1;
    return ArrayIndex;
}

void CRadar::DrawMap()
{
    CalculateCachedSinCos();

    if (FindPlayerVehicle(-1, false) && !CWorld::Players[CWorld::PlayerInFocus].IsPlayerInRemoteMode())
    {
        if (FindPlayerVehicle(-1, false) && FindPlayerVehicle(-1, false)->GetVehicleType() == VEHICLE_TYPE_PLANE &&
            FindPlayerVehicle(-1, false)->GetModelIndex() != 539)
        {
            float fHeight = FindPlayerVehicle(-1, false)->GetPosition().z / 200.0f;
            if (fHeight < 0.3f)
                m_radarRange = 340.0f;
            else if (fHeight < 0.9f)
                m_radarRange = (fHeight - 0.3f) * 10.0f / 0.6f + 340.0f;
            else
                m_radarRange = 350.0f;
        }
        else
        {
            float fSpeed = FindPlayerSpeed(-1).Magnitude();
            if (fSpeed < 0.3f)
                m_radarRange = 180.0f;
            else if (fSpeed < 0.9f)
                m_radarRange = (fSpeed - 0.3f) * 170.0f / 0.6f + 180.0f;
            else
                m_radarRange = 350.0f;
        }
    }
    else
    {
        if (CTheScripts::RadarZoomValue != 0)
            m_radarRange = 180 - CTheScripts::RadarZoomValue;
        else
            m_radarRange = 180.0f;
    }

    if (CGameLogic::IsCoopGameGoingOn())
    {
        switch (CGameLogic::n2PlayerPedInFocus)
        {
        case 0:
            vec2DRadarOrigin = FindPlayerCentreOfWorldForMap(0);
            break;
        case 1:
            vec2DRadarOrigin = FindPlayerCentreOfWorldForMap(1);
            break;
        default:
            vec2DRadarOrigin = (FindPlayerCentreOfWorldForMap(0) + FindPlayerCentreOfWorldForMap(1)) * 0.5f;
            break;
        }
    }
    else
    {
        vec2DRadarOrigin = FindPlayerCentreOfWorldForMap(0);
    }

    if (CGame::currArea == 0 && FindPlayerPed(-1)->GetAreaCode() == 0)
        DrawRadarMap();
}

void CRadar::InitFrontEndMap()
{
    CalculateCachedSinCos();

    vec2DRadarOrigin = CVector2D(0.0f, 0.0f);

    m_radarRange = 2990.0f;

    for (UInt16 i = 0; i < 250; i++)
    {
        MapLegendList[i] = 0;
    }
    MapLegendCounter = 0;

    for (uint8 c = 0; c < 6; c++)
        ArrowBlipColour[c] = CRGBA(0, 0, 0, 0);
}

void CRadar::AddBlipToLegendList(bool8 ArrowBlip, int32 BlipIndex)
{
    if (gMobileMenu.DisplayingMap)
    {
        Int8 type_of_blip;
        if (ArrowBlip)
        {
            switch (ms_RadarTrace[BlipIndex].BlipType)
            {
            case BLIPTYPE_CAR:
            case BLIPTYPE_CHAR:
                if (ms_RadarTrace[BlipIndex].bFriendly)
                    type_of_blip = -3;
                else
                    type_of_blip = -4;
                break;
            case BLIPTYPE_OBJECT:
                type_of_blip = -2;
                break;
            case BLIPTYPE_COORDS:
                type_of_blip = -1;
                break;
            default:
                type_of_blip = -5;
                break;
            }
        }
        else
        {
            type_of_blip = BlipIndex;
        }

        {
            bool8 IsFound = false;
            for (int32 c = 0; c < 250; c++)
            {
                if (type_of_blip == MapLegendList[c])
                    IsFound = true;
            }

            if (!IsFound)
            {
                MapLegendList[MapLegendCounter] = type_of_blip;
                MapLegendCounter++;

                if (ArrowBlip)
                {
                    UInt32 BlipColour =
                        GetRadarTraceColour(ms_RadarTrace[BlipIndex].nColour, ms_RadarTrace[BlipIndex].bBright,
                                            ms_RadarTrace[BlipIndex].bFriendly);
                    ArrowBlipColour[-type_of_blip] =
                        CRGBA(BlipColour >> 24, (BlipColour >> 16) & 0xff, (BlipColour >> 8) & 0xff, 255);
                }
            }
        }
    }
}

void CRadar::SetMapCentreToPlayerCoords()
{
    if (FindPlayerPed(-1))
    {
        float x, y;

        gMobileMenu.DisplayingMap = true;
        InitFrontEndMap();

        CVector2D screenPt;
        CVector2D radarPt;

        CVector playerPosn = FindPlayerCentreOfWorldForMap(0);

        if (CTheScripts::HideAllFrontEndMapBlips || CTheScripts::bPlayerIsOffTheMap)
        {
            playerPosn.x = 0.0f;
            playerPosn.y = 0.0f;
        }

        TransformRealWorldPointToRadarSpace(radarPt, CVector2D(playerPosn));
        LimitRadarPoint(radarPt);

        x = 320.0f - radarPt.x * gMobileMenu.NEW_MAP_SCALE;
        y = radarPt.y * gMobileMenu.NEW_MAP_SCALE + 224.0f;

        gMobileMenu.MAP_OFFSET_X = x;
        gMobileMenu.MAP_OFFSET_Y = y;

        gMobileMenu.DisplayingMap = false;
    }
}

float CRadar::LimitRadarPoint(CVector2D &radarPt)
{
    float fDist = radarPt.Magnitude();
    if (!gMobileMenu.DisplayingMap && fDist > 1.0f)
        radarPt /= fDist;
    return fDist;
}

void CRadar::LimitToMap(float *pXPos, float *pYPos)
{
    if (CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD)
        return;

    float limit_amount = gMobileMenu.IsActive() ? (int32)gMobileMenu.NEW_MAP_SCALE : 140.0f;

    if (*pXPos < (gMobileMenu.MAP_OFFSET_X - limit_amount) * (RsGlobal.screenWidth / 640.0f))
        *pXPos = (gMobileMenu.MAP_OFFSET_X - limit_amount) * (RsGlobal.screenWidth / 640.0f);
    if (*pXPos > (limit_amount + gMobileMenu.MAP_OFFSET_X) * (RsGlobal.screenWidth / 640.0f))
        *pXPos = (limit_amount + gMobileMenu.MAP_OFFSET_X) * (RsGlobal.screenWidth / 640.0f);

    if (*pYPos < (gMobileMenu.MAP_OFFSET_Y - limit_amount) * (RsGlobal.screenHeight / 448.0f))
        *pYPos = (gMobileMenu.MAP_OFFSET_Y - limit_amount) * (RsGlobal.screenHeight / 448.0f);
    if (*pYPos > (limit_amount + gMobileMenu.MAP_OFFSET_Y) * (RsGlobal.screenHeight / 448.0f))
        *pYPos = (limit_amount + gMobileMenu.MAP_OFFSET_Y) * (RsGlobal.screenHeight / 448.0f);
}

UInt8 CRadar::CalculateBlipAlpha(float AlphaMultiplier)
{
    UInt8 nAlpha = 255;
    if (AlphaMultiplier < 6.0f && !gMobileMenu.DisplayingMap)
    {
        float fRatio = AlphaMultiplier / 6.0f;
        UInt32 nFade = fRatio * 255.0f;
        nAlpha = CMaths::Max(255 - nFade, 70.0f);
    }
    return nAlpha;
}

void CRadar::TransformRadarPointToScreenSpace(CVector2D &screenPt, const CVector2D &radarPt)
{
    if (gMobileMenu.DisplayingMap)
    {
        screenPt.x = gMobileMenu.MAP_OFFSET_X + radarPt.x * gMobileMenu.NEW_MAP_SCALE;
        screenPt.y = gMobileMenu.MAP_OFFSET_Y - radarPt.y * gMobileMenu.NEW_MAP_SCALE;
    }
    else
    {
        CWidget *pWidgetRadar = CTouchInterface::GetWidget(CTouchInterface::WIDGET_RADAR);
        if (pWidgetRadar)
        {
            screenPt.x =
                pWidgetRadar->GetScreenRect().GetCenter().x + radarPt.x * pWidgetRadar->GetScreenRect().Width() * 0.5f;
            screenPt.y =
                pWidgetRadar->GetScreenRect().GetCenter().y - radarPt.y * pWidgetRadar->GetScreenRect().Height() * 0.5f;
        }
    }
}

void CRadar::TransformScreenSpaceToRadarPoint(CVector2D &screenPt, CVector2D &radarPt)
{
    radarPt.x = (screenPt.x - gMobileMenu.MAP_OFFSET_X) / gMobileMenu.NEW_MAP_SCALE;
    radarPt.y = (screenPt.y - gMobileMenu.MAP_OFFSET_Y) / -gMobileMenu.NEW_MAP_SCALE;
}

void CRadar::TransformRealWorldPointToRadarSpace(CVector2D &radarPt, const CVector2D &worldPt)
{
    CVector2D temp;
    temp.x = worldPt.x - vec2DRadarOrigin.x;
    temp.y = worldPt.y - vec2DRadarOrigin.y;
    temp /= m_radarRange;

    radarPt.x = gTransformCos * temp.x + gTransformSin * temp.y;
    radarPt.y = -gTransformSin * temp.x + gTransformCos * temp.y;
}

void CRadar::TransformRadarPointToRealWorldSpace(CVector2D &worldPt, const CVector2D &radar)
{
    worldPt.x = gTransformCos * radar.x - gTransformSin * radar.y;
    worldPt.y = gTransformSin * radar.x + gTransformCos * radar.y;
    worldPt *= m_radarRange;

    worldPt.x += vec2DRadarOrigin.x;
    worldPt.y += vec2DRadarOrigin.y;
}

void CRadar::TransformRealWorldToTexCoordSpace(CVector2D &texCoord, const CVector2D &worldPt, int32 tileX, int32 tileY)
{
    texCoord.x = worldPt.x - (tileX * 500 - 3000.0f);
    texCoord.y = worldPt.y - ((12 - tileY) * 500 - 3000.0f);
    texCoord.y = -texCoord.y;
    texCoord /= 500.0f;
}

void CRadar::CalculateCachedSinCos()
{
    if (gMobileMenu.DisplayingMap)
    {
        gTransformSin = 0.0f;
        gTransformCos = 1.0f;
    }
    else if (TheCamera.GetLookDirection() != 3)
    {
        CVector vecTemp;
        CEntity *pTarget = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity;
        if (TheCamera.Cams[TheCamera.ActiveCam].Mode == 16)
        {
            vecTemp = pTarget->GetMatrix().GetForward();
            vecTemp.Normalise();
        }
        else
        {
            vecTemp = pTarget->GetPosition() - TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind;
        }

        if (TheCamera.GetLookDirection() == 0)
        {
            vecTemp = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetMatrix().GetForward();
            vecTemp.Normalise();
        }

        float fHeading = CMaths::ATan2(-vecTemp.x, vecTemp.y);
        gTransformSin = CMaths::Sin(fHeading);
        gTransformCos = CMaths::Cos(fHeading);
        gTransformHeading = fHeading;
    }
    else
    {
        gTransformHeading = TheCamera.GetHeading();
        gTransformSin = CMaths::Sin(gTransformHeading);
        gTransformCos = CMaths::Cos(gTransformHeading);
    }
}

int32 CRadar::SetCoordBlip(eBlipType BlpType, CVector vecPosition, UInt32 nColour, eBlipDisplay DispFlag,
                           Char *pScriptName)
{
    UInt32 Index = 0;
    while (ms_RadarTrace[Index].bTrackingBlip && Index < 250)
        Index++;
    if (Index < 250)
    {
        ms_RadarTrace[Index].BlipType = BlpType;
        ms_RadarTrace[Index].nColour = 8;
        ms_RadarTrace[Index].PoolIndex = 0;
        ms_RadarTrace[Index].bBright = true;
        ms_RadarTrace[Index].bTrackingBlip = true;
        ms_RadarTrace[Index].bShortRange = false;
        ms_RadarTrace[Index].fBlipMarkerScale = 1.0f;
        ms_RadarTrace[Index].position = vecPosition;
        ms_RadarTrace[Index].bFriendly = false;
        ms_RadarTrace[Index].bBlipRemain = false;
        ms_RadarTrace[Index].bBlipFade = false;
        ms_RadarTrace[Index].nBlipScale = 1;
        ms_RadarTrace[Index].nBlipDisplayFlag = DispFlag;
        ms_RadarTrace[Index].nBlipSprite = 0;
        ms_RadarTrace[Index].nCoordBlipAppearance = COORD_BLIP_APPEARANCE_NORMAL;
        ms_RadarTrace[Index].pEntryExit = NULL;
        return GetNewUniqueBlipIndex(Index);
    }
    return -1;
}

int32 CRadar::SetShortRangeCoordBlip(eBlipType BlpType, CVector vecPosition, UInt32 nColour, eBlipDisplay DispFlag,
                                     Char *pScriptName)
{
    int32 BlipIndex = SetCoordBlip(BlpType, vecPosition, nColour, DispFlag, pScriptName);
    if (BlipIndex != -1)
    {
        int32 ActualIndex = GetActualBlipArrayIndex(BlipIndex);
        ms_RadarTrace[ActualIndex].bShortRange = true;
    }
    return BlipIndex;
}

int32 CRadar::SetEntityBlip(eBlipType BlpType, Int32 IndexInPool, UInt32 nColour, eBlipDisplay DispFlag,
                            Char *pScriptName)
{
    UInt32 Index = 0;
    while (ms_RadarTrace[Index].bTrackingBlip && Index < 250)
        Index++;
    if (Index >= 250)
        return -1;

    ms_RadarTrace[Index].BlipType = BlpType;
    // the colour argument is ignored: cars and peds get colour 7, everything else 1
    ms_RadarTrace[Index].nColour = (BlpType == BLIPTYPE_CAR || BlpType == BLIPTYPE_CHAR) ? 7 : 1;
    ms_RadarTrace[Index].bBright = true;
    ms_RadarTrace[Index].bTrackingBlip = true;
    ms_RadarTrace[Index].bShortRange = false;
    ms_RadarTrace[Index].bFriendly = false;
    ms_RadarTrace[Index].bBlipRemain = false;
    ms_RadarTrace[Index].bBlipFade = false;
    ms_RadarTrace[Index].nCoordBlipAppearance = COORD_BLIP_APPEARANCE_NORMAL;
    ms_RadarTrace[Index].fBlipMarkerScale = 1.0f;
    ms_RadarTrace[Index].PoolIndex = IndexInPool;
    ms_RadarTrace[Index].nBlipScale = 1;
    ms_RadarTrace[Index].nBlipDisplayFlag = DispFlag;
    ms_RadarTrace[Index].nBlipSprite = 0;
    ms_RadarTrace[Index].pEntryExit = NULL;
    return GetNewUniqueBlipIndex(Index);
}

void CRadar::ClearActualBlip(int32 ActualIndex)
{
    if (ActualIndex >= 0 && ActualIndex < 250)
    {
        ms_RadarTrace[ActualIndex].fBlipMarkerScale = 1.0f;
        ms_RadarTrace[ActualIndex].nBlipScale = 1;
        ms_RadarTrace[ActualIndex].pEntryExit = NULL;
        ms_RadarTrace[ActualIndex].nBlipSprite = 0;
        ms_RadarTrace[ActualIndex].bBright = true;
        ms_RadarTrace[ActualIndex].bTrackingBlip = false;
        ms_RadarTrace[ActualIndex].bShortRange = false;
        ms_RadarTrace[ActualIndex].bFriendly = false;
        ms_RadarTrace[ActualIndex].bBlipRemain = false;
        ms_RadarTrace[ActualIndex].bBlipFade = false;
        ms_RadarTrace[ActualIndex].nCoordBlipAppearance = COORD_BLIP_APPEARANCE_NORMAL;
        ms_RadarTrace[ActualIndex].nBlipDisplayFlag = BLIPDISPLAY_NEITHER;
        ms_RadarTrace[ActualIndex].BlipType = BLIPTYPE_UNUSED;
    }
}

void CRadar::ClearBlipForEntity(eBlipType BlpType, Int32 IndexInPool)
{
    for (int32 i = 0; i < 250; i++)
    {
        if (ms_RadarTrace[i].BlipType == BlpType && ms_RadarTrace[i].PoolIndex == IndexInPool)
            ClearActualBlip(i);
    }
}

void CRadar::ClearBlip(int32 nIndex)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ClearActualBlip(ActualIndex);
}

void CRadar::ChangeBlipColour(int32 nIndex, UInt32 nNewColour)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].nColour = nNewColour;
}

bool8 CRadar::HasThisBlipBeenRevealed(int32 nIndex)
{
    if (gMobileMenu.DisplayingMap && ms_RadarTrace[nIndex].bShortRange)
    {
        if (CTheZones::ZonesRevealed < 80)
            return CTheZones::GetCurrentZoneLockedOrUnlocked(ms_RadarTrace[nIndex].position.x,
                                                             ms_RadarTrace[nIndex].position.y) != 0;
    }
    return true;
}

bool8 CRadar::DisplayThisBlip(int32 nIndex, int8 force)
{
    if (CGame::currArea == 0 && FindPlayerPed(-1)->GetAreaCode() == 0)
        return true;

    switch (nIndex)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 25:
    case 36:
    case 41:
    case 44:
    case 52:
        return true;
    default:
        return false;
    }
}

void CRadar::ChangeBlipBrightness(int32 nIndex, int32 OnOrOff)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
    {
        if (OnOrOff == 1)
            ms_RadarTrace[ActualIndex].bBright = false;
        else
            ms_RadarTrace[ActualIndex].bBright = true;
    }
}

void CRadar::ChangeBlipScale(int32 nIndex, int32 NewScale)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
    {
        if (gMobileMenu.DisplayingMap)
            NewScale = 1;
        ms_RadarTrace[ActualIndex].nBlipScale = NewScale;
    }
}

void CRadar::ChangeBlipDisplay(int32 nIndex, eBlipDisplay DispFlag)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].nBlipDisplayFlag = DispFlag;
}

void CRadar::SetBlipSprite(int32 nIndex, int32 BlipSprite)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].nBlipSprite = BlipSprite;
}

void CRadar::SetBlipAlwaysDisplayInZoom(int32 nIndex, Bool8 bAlwaysDisplay)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].bBlipRemain = bAlwaysDisplay;
}

void CRadar::SetBlipFade(int32 nIndex, Bool8 bFade)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].bBlipFade = bFade;
}

void CRadar::SetCoordBlipAppearance(int32 nIndex, UInt8 Appearance)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
    {
        if (Appearance <= COORD_BLIP_APPEARANCE_ENEMY && ms_RadarTrace[ActualIndex].BlipType == BLIPTYPE_COORDS)
            ms_RadarTrace[ActualIndex].nCoordBlipAppearance = Appearance;
    }
}

void CRadar::SetBlipFriendly(int32 nIndex, Bool8 bBlipIsFriendly)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].bFriendly = bBlipIsFriendly;
}

void CRadar::SetBlipEntryExit(int32 nIndex, CEntryExit *pEntryExit)
{
    int32 ActualIndex = GetActualBlipArrayIndex(nIndex);
    if (ActualIndex != -1)
        ms_RadarTrace[ActualIndex].pEntryExit = pEntryExit;
}

UInt32 CRadar::GetRadarTraceColour(UInt32 nColourIndex, bool8 bBrightness, bool8 bFriend)
{
    switch (nColourIndex)
    {
    case 0:
        return HudColour.GetIntColour(!bBrightness ? 10 : 0);
    case 1:
        return HudColour.GetIntColour(!bBrightness ? 11 : 1);
    case 2:
        return HudColour.GetIntColour(!bBrightness ? 14 : 3);
    case 3:
        return HudColour.GetIntColour(!bBrightness ? 9 : 5);
    case 4:
        return HudColour.GetIntColour(!bBrightness ? 7 : 12);
    case 5:
        return HudColour.GetIntColour(!bBrightness ? 10 : 0);
    case 6:
        return HudColour.GetIntColour(!bBrightness ? 14 : 3);
    case 7:
        return HudColour.GetIntColour(bFriend ? 14 : 0);
    case 8:
        return HudColour.GetIntColour(12);
    default:
        return nColourIndex;
    }
}

void CRadar::ShowRadarTrace(float fXPos, float fYPos, UInt32 Size, UInt8 R, UInt8 G, UInt8 B, UInt8 A)
{
    if (gMobileMenu.DisplayingMap)
    {
        fXPos = (RsGlobal.screenHeight / 448.0f) * fXPos;
        fYPos = (RsGlobal.screenHeight / 448.0f) * fYPos;
        LimitToMap(&fXPos, &fYPos);
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    CSprite2d::DrawRect(CRect(fXPos - Size - 1.0f, fYPos - Size - 1.0f, fXPos + Size + 1.0f, fYPos + Size + 1.0f),
                        CRGBA(0, 0, 0, A));
    CSprite2d::DrawRect(CRect(fXPos - Size, fYPos - Size, fXPos + Size, fYPos + Size), CRGBA(R, G, B, A));
}

void CRadar::ShowRadarMarker(CVector vecTargetPos, UInt32 nColour, float fScale)
{
    float fOuter = fScale * 1.4f;
    float fInner = fScale * 0.5f;

    CVector vecStart = vecTargetPos + fOuter * TheCamera.m_cameraMatrix.GetUp();
    CVector vecEnd = vecTargetPos + fInner * TheCamera.m_cameraMatrix.GetUp();
    CTheScripts::ScriptDebugLine3D(vecStart.x, vecStart.y, vecStart.z, vecEnd.x, vecEnd.y, vecEnd.z, nColour, nColour);

    vecStart = vecTargetPos - fOuter * TheCamera.m_cameraMatrix.GetUp();
    vecEnd = vecTargetPos - fInner * TheCamera.m_cameraMatrix.GetUp();
    CTheScripts::ScriptDebugLine3D(vecStart.x, vecStart.y, vecStart.z, vecEnd.x, vecEnd.y, vecEnd.z, nColour, nColour);

    vecStart = vecTargetPos + fOuter * TheCamera.m_cameraMatrix.GetRight();
    vecEnd = vecTargetPos + fInner * TheCamera.m_cameraMatrix.GetRight();
    CTheScripts::ScriptDebugLine3D(vecStart.x, vecStart.y, vecStart.z, vecEnd.x, vecEnd.y, vecEnd.z, nColour, nColour);

    vecStart = vecTargetPos - fOuter * TheCamera.m_cameraMatrix.GetRight();
    vecEnd = vecTargetPos - fInner * TheCamera.m_cameraMatrix.GetRight();
    CTheScripts::ScriptDebugLine3D(vecStart.x, vecStart.y, vecStart.z, vecEnd.x, vecEnd.y, vecEnd.z, nColour, nColour);
}

void CRadar::SetRadarMarkerState(int32 ActualIndex, Bool8 NewState)
{
    // the original's body compiled to nothing (its only line is an inlined pool lookup)
}

void CRadar::DrawRadarSprite(UInt16 SpriteID, float fXPos, float fYPos, UInt8 Alpha)
{
    if (gMobileMenu.DisplayingMap)
    {
        fXPos = (RsGlobal.screenHeight / 448.0f) * fXPos;
        fYPos = (RsGlobal.screenHeight / 448.0f) * fYPos;
        LimitToMap(&fXPos, &fYPos);
    }

    CWidget *pWidgetRadar = CTouchInterface::GetWidget(CTouchInterface::WIDGET_RADAR);
    if (pWidgetRadar && DisplayThisBlip(SpriteID, -99))
    {
        float fScale = pWidgetRadar->GetScreenRect().Width() * 0.1f;
        RadarBlipSprites[SpriteID].Draw(CRect(fXPos - fScale, fYPos - fScale, fXPos + fScale, fYPos + fScale),
                                        CRGBA(255, 255, 255, Alpha));
        AddBlipToLegendList(false, SpriteID);
    }
}

void CRadar::DrawYouAreHereSprite(float fXPos, float fYPos)
{
    uint32 SizeX, SizeY;
    uint32 HalfSizeX, HalfSizeY;

    static UInt32 LastFlash;
    static bool8 ToDisplayPlayer = true;

    if (ToDisplayPlayer)
    {
        if (GETTIMEINMILLISECONDS() - LastFlash > 500)
        {
            LastFlash = GETTIMEINMILLISECONDS();
            ToDisplayPlayer = false;
        }
    }
    else
    {
        if (GETTIMEINMILLISECONDS() - LastFlash > 200)
        {
            LastFlash = GETTIMEINMILLISECONDS();
            ToDisplayPlayer = true;
        }
    }

    if (ToDisplayPlayer)
    {
        float new_dir2 = FindPlayerHeading(0) + PI;
        float xa = fXPos + CMaths::Cos(new_dir2 + HALFPI) * 17.0f;
        float ya = fYPos - CMaths::Sin(new_dir2 + HALFPI) * 17.0f;
        DrawRotatingRadarSprite(&RadarBlipSprites[3], xa, ya, new_dir2, 3.0f, CRGBA(255, 255, 255, 255));
    }

    MapLegendList[MapLegendCounter] = 3;
    MapLegendCounter++;
}

void CRadar::SetupRadarRect(int32 x, int32 y)
{
    y = 11 - y;
    m_radarRect.left = (x - 1) * 500 - 3000;
    m_radarRect.top = (y + 2) * 500 - 3000;
    m_radarRect.right = (x + 2) * 500 - 3000;
    m_radarRect.bottom = (y - 1) * 500 - 3000;
}

bool ClipRadarTileCoords(int32 &x, int32 &y)
{
    bool bClipped = false;
    if (x < 0)
    {
        x = 0;
        bClipped = true;
    }
    else if (x > 11)
    {
        x = 11;
        bClipped = true;
    }
    if (y < 0)
    {
        y = 0;
        bClipped = true;
    }
    else if (y > 11)
    {
        y = 11;
        bClipped = true;
    }
    return bClipped;
}

void CRadar::RequestMapSection(int32 x, int32 y)
{
    if (!ClipRadarTileCoords(x, y))
    {
        int32 index = x + y * 12;
        if (gRadarTextures[index] == NULL)
        {
            TextureDatabaseRuntime::Register(TextureDatabaseRuntime::GetDatabase("gta3"));
            char name[32];
            snprintf(name, 32, "radar%02d", index);
            gRadarTextures[index] = TextureDatabaseRuntime::GetTexture(name);
            gRadarTextures[index]->refCount++;
        }
    }
}

void CRadar::RemoveMapSection(int32 x, int32 y)
{
    if (x >= 0 && x <= 11 && y >= 0 && y <= 11)
    {
        int32 index = x + y * 12;
        if (gRadarTextures[index])
        {
            RwTextureDestroy(gRadarTextures[index]);
            gRadarTextures[index] = NULL;
        }
    }
}

void CRadar::RemoveRadarSections()
{
    for (int32 x = 0; x < 12; x++)
        for (int32 y = 0; y < 12; y++)
            RemoveMapSection(x, y);
}

bool IsPointInsideRadar(const CVector2D &pt)
{
    if (pt.x < -1.0f || pt.x > 1.0f)
        return false;
    return pt.y >= -1.0f && pt.y <= 1.0f;
}

void GetTextureCorners(int32 x, int32 y, CVector2D *pVerts)
{
    y = 11 - y;
    pVerts[0].x = x * 500 - 3000;
    pVerts[0].y = y * 500 - 3000;
    pVerts[1].x = x * 500 - 2500;
    pVerts[1].y = y * 500 - 3000;
    pVerts[2].x = x * 500 - 2500;
    pVerts[2].y = y * 500 - 2500;
    pVerts[3].x = x * 500 - 3000;
    pVerts[3].y = y * 500 - 2500;
}

int32 LineRadarBoxCollision(CVector2D &result, const CVector2D &start, const CVector2D &end)
{
    CVector vecFinalPosition;
    CVector vecFinalNormal;
    float fFinalRatio = 1.0f;
    int32 rt = -1;

    float fDistance1 = -1.0f - start.x;
    float fDistance2 = -1.0f - end.x;
    if (fDistance1 * fDistance2 < 0.0f)
    {
        float fRatio = fDistance1 / (fDistance1 - fDistance2);
        float y = start.y + fRatio * (end.y - start.y);
        if (y >= -1.0f && y <= 1.0f && fRatio <= fFinalRatio)
        {
            result = CVector2D(-1.0f, y);
            rt = 3;
            fFinalRatio = fRatio;
        }
    }

    fDistance1 = start.x + -1.0f;
    fDistance2 = end.x + -1.0f;
    if (fDistance1 * fDistance2 < 0.0f)
    {
        float fRatio = fDistance1 / (fDistance1 - fDistance2);
        float y = start.y + fRatio * (end.y - start.y);
        if (y >= -1.0f && y <= 1.0f && fRatio <= fFinalRatio)
        {
            result = CVector2D(1.0f, y);
            rt = 1;
            fFinalRatio = fRatio;
        }
    }

    fDistance1 = -1.0f - start.y;
    fDistance2 = -1.0f - end.y;
    if (fDistance1 * fDistance2 < 0.0f)
    {
        float fRatio = fDistance1 / (fDistance1 - fDistance2);
        float x = start.x + fRatio * (end.x - start.x);
        if (x >= -1.0f && x <= 1.0f && fRatio <= fFinalRatio)
        {
            result = CVector2D(x, -1.0f);
            rt = 0;
            fFinalRatio = fRatio;
        }
    }

    fDistance1 = start.y + -1.0f;
    fDistance2 = end.y + -1.0f;
    if (fDistance1 * fDistance2 < 0.0f)
    {
        float fRatio = fDistance1 / (fDistance1 - fDistance2);
        float x = start.x + fRatio * (end.x - start.x);
        if (x >= -1.0f && x <= 1.0f && fRatio <= fFinalRatio)
        {
            result = CVector2D(x, 1.0f);
            rt = 2;
        }
    }

    return rt;
}

void CRadar::StreamRadarSections(int32 x, int32 y)
{
    for (int32 i = 0; i < 12; i++)
    {
        for (int32 j = 0; j < 12; j++)
        {
            if (i < x - 1 || i > x + 1 || j < y - 1 || j > y + 1)
                RemoveMapSection(i, j);
            else
                RequestMapSection(i, j);
        }
    }
}

void CRadar::DrawRadarSectionMap(int32 x, int32 y, CRect Pos, float opacity)
{
    int32 tex;
    RwTexDictionary *pTxd;
    RwTexture *pTexture;

    Int32 xTemp = x;
    Int32 yTemp = y;
    if (!ClipRadarTileCoords(xTemp, yTemp))
    {
        tex = x + y * 12;
        pTexture = gRadarTextures[tex];
        if (pTexture)
        {
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(pTexture));
            UInt8 nAlpha = opacity * 255.0f;
            CSprite2d::SetVertices(Pos, CRGBA(255, 255, 255, nAlpha), CRGBA(255, 255, 255, nAlpha),
                                   CRGBA(255, 255, 255, nAlpha), CRGBA(255, 255, 255, nAlpha));
            RwIm2DRenderPrimitive_BUGFIX(rwPRIMTYPETRISTRIP, CSprite2d::maVertices, 4);
        }
    }
}

void CRadar::DrawRadarGangOverlay(bool bFullMap)
{
    static CRect rect;

    if (!CGangWars::bGangWarsActive)
        return;

    if (!gMobileMenu.IsActive())
    {
        CWidget *pWidgetRadar = CTouchInterface::GetWidget(CTouchInterface::WIDGET_RADAR);
        if (pWidgetRadar && pWidgetRadar->GetAlpha() == 0)
            return;
    }

    for (int32 i = 0; i < CTheZones::TotalNumberOfNavigationZones; i++)
    {
        UInt16 ZoneInfoIndex = CTheZones::NavigationZoneArray[i].ZoneInfoIndex;
        if (ZoneInfoIndex)
        {
            if (CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarMode &&
                CGangWars::CanPlayerStartAGangWarHere(&CTheZones::ZoneInfoArray[ZoneInfoIndex]))
            {
                rect.left = CTheZones::NavigationZoneArray[i].x1;
                rect.right = CTheZones::NavigationZoneArray[i].x2;
                rect.top = CTheZones::NavigationZoneArray[i].y2;
                rect.bottom = CTheZones::NavigationZoneArray[i].y1;

                switch (CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarMode)
                {
                case 1:
                    DrawAreaOnRadar(rect,
                                    CRGBA(CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarRed,
                                          CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarGreen,
                                          CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarBlue,
                                          CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarAlpha),
                                    bFullMap);
                    break;
                case 2:
                {
                    UInt32 nTime;
                    if (gMobileMenu.DisplayingMap)
                        nTime = CTimer::m_snTimeInMillisecondsPauseMode;
                    else
                        nTime = CTimer::m_snTimeInMilliseconds;
                    UInt8 nAlpha = (CMaths::Sin((nTime & 1023) * (TWOPI / 1024.0f)) * 0.5f + 0.5f) *
                                   CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarAlpha;
                    DrawAreaOnRadar(rect,
                                    CRGBA(CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarRed,
                                          CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarGreen,
                                          CTheZones::ZoneInfoArray[ZoneInfoIndex].RadarBlue, nAlpha),
                                    bFullMap);
                    break;
                }
                }
            }
        }
    }
}

void CRadar::StreamRadarSections(const CVector &posn)
{
    int32 x = CMaths::Floor((posn.x + 3000.0f) / 500.0f);
    int32 y = CMaths::Ceil(11.0f - (posn.y + 3000.0f) / 500.0f);
    if (!CStreaming::IsStreamingDisabled())
        StreamRadarSections(x, y);
}
