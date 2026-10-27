// Work in progress: 25 of the 35 functions drafted so far match. Left:
// - Not drafted: StoreShadowForVehicle (1964 bytes), RenderStoredShadows (1652), CastShadowEntityXY (5776) and
//   CastShadowEntityXYZ (1800; inline in the original, a COMDAT copy).
// - CastShadowSectorList and CastPlayerShadowSectorList (428 against 412): the original doesn't pass XMin..YMax to
//   CastShadowEntityXY (r1-r3 and [sp] aren't set up), so the callee doesn't use them and clang dropped the dead
//   arguments; they should match once CastShadowEntityXY is defined here.
// - StoreShadowToBeRendered (the full one, same size): the original merges the OnWater and bIsPlayer bitfield stores as
//   (OnWater | bIsPlayer << 2) | (old & 0xfa); ours ORs them one at a time, in either statement order. The
//   texture-type overload inlines it, and its literal pool order differs too.
// - StoreStaticShadow (784 against 780): ours tests DistSqr against MaxDist^2 before the MaxDist != 0 test.
// - GeneratePolysForStaticShadow, GunShotSetsOilOnFire, UpdatePermanentShadows: the original's size; the floor calls'
//   and struct copies' scheduling, and register shuffles around the shared StoreStaticShadow call.
// - RenderStaticShadows (1644 against 1640): the original keeps ShadowIndexList's address in r8 from the start.
// - RenderExtraPlayerShadows (964 against 940): GOT loads are hoisted differently.
#include "Shadows.h"
#include "RealTimeShadow.h"
#include "color.h"
#include "specialfx.h"
#include "Sprite.h"
#include "pointlights.h"
#include "weather.h"
#include "../Animation/CutsceneMgr.h"
#include "../Collision/ColTriangle.h"
#include "../Collision/Collision.h"
#include "../Core/Camera.h"
#include "../Core/Fire.h"
#include "../Core/Game.h"
#include "../Core/TimeCycle.h"
#include "../Core/player.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Pipes/CustomBuildingRenderer.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../RwStuff/TxdStore.h"
#include "../Vehicles/Bike.h"
#include "../../RWMBR/SDK/src/pipe/p2/baim3d.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"

UInt32 Colours[8] = {0xffffffff, 0xff0000ff, 0x00ff00ff, 0x0000ffff, 0xffff00ff, 0xff00ffff, 0x00ffffff, 0x000000ff};

RwTexture *gpShadowCarTex;
RwTexture *gpShadowPedTex;
RwTexture *gpShadowHeliTex;
RwTexture *gpShadowBikeTex;
RwTexture *gpShadowBaronTex;
RwTexture *gpShadowExplosionTex;
RwTexture *gpShadowHeadLightsTex;
RwTexture *gpShadowHeadLightsTex2;
RwTexture *gpBloodPoolTex;
RwTexture *gpHandManTex;
RwTexture *gpCrackedGlassTex;
RwTexture *gpPostShadowTex;

UInt16 CShadows::ShadowsStoredToBeRendered;
CStoredShadow CShadows::asShadowsStored[48];
CPolyBunch CShadows::aPolyBunches[360];
CStaticShadow CShadows::aStaticShadows[48];
CPolyBunch *CShadows::pEmptyBunchList;
CPermanentShadow CShadows::aPermanentShadows[48];

static RwImVertexIndex ShadowIndexList[24];

float MAX_DISTANCE_PED_SHADOWS = MobileSettings::Get(MS_Shadows) == 2 ? 32.0f : 15.0f;
float MAX_DISTANCE_PED_SHADOWS_SQR = MAX_DISTANCE_PED_SHADOWS * MAX_DISTANCE_PED_SHADOWS;

int32 RenderBuffer::IndicesToBeStored;
int32 RenderBuffer::VerticesToBeStored;

void CShadows::Init()
{
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), NULL);

    gpShadowCarTex = RwTextureRead("shad_car", NULL);
    gpShadowPedTex = RwTextureRead("shad_ped", NULL);
    gpShadowHeliTex = RwTextureRead("shad_heli", NULL);
    gpShadowBikeTex = RwTextureRead("shad_bike", NULL);
    gpShadowBaronTex = RwTextureRead("shad_rcbaron", NULL);
    gpShadowExplosionTex = RwTextureRead("shad_exp", NULL);
    gpShadowHeadLightsTex = RwTextureRead("headlight", NULL);
    gpShadowHeadLightsTex2 = RwTextureRead("headlight1", NULL);
    gpBloodPoolTex = RwTextureRead("bloodpool_64", NULL);
    gpHandManTex = RwTextureRead("handman", NULL);
    gpCrackedGlassTex = RwTextureRead("wincrack_32", NULL);
    gpPostShadowTex = RwTextureRead("lamp_shad_64", NULL);

    CTxdStore::PopCurrentTxd();

    for (Int32 C = 0; C < 8; C++)
    {
        ShadowIndexList[C * 3] = 0;
        ShadowIndexList[C * 3 + 1] = C + 2;
        ShadowIndexList[C * 3 + 2] = C + 1;
    }

    for (Int32 C = 0; C < 48; C++)
    {
        aStaticShadows[C].ID = 0;
        aStaticShadows[C].pFirstBunch = NULL;
    }

    pEmptyBunchList = &aPolyBunches[0];
    for (Int32 C = 0; C < 359; C++)
        aPolyBunches[C].pNext = &aPolyBunches[C + 1];
    aPolyBunches[359].pNext = NULL;

    for (Int32 C = 0; C < 48; C++)
        aPermanentShadows[C].Type = 0;
}

void CShadows::Shutdown()
{
    RwTextureDestroy(gpShadowCarTex);
    RwTextureDestroy(gpShadowPedTex);
    RwTextureDestroy(gpShadowHeliTex);
    RwTextureDestroy(gpShadowBikeTex);
    RwTextureDestroy(gpShadowBaronTex);
    RwTextureDestroy(gpShadowExplosionTex);
    RwTextureDestroy(gpShadowHeadLightsTex);
    RwTextureDestroy(gpShadowHeadLightsTex2);
    RwTextureDestroy(gpBloodPoolTex);
    RwTextureDestroy(gpHandManTex);
    RwTextureDestroy(gpCrackedGlassTex);
    RwTextureDestroy(gpPostShadowTex);
}

void CShadows::AddPermanentShadow(UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX, float ForwardY,
                                  float SideX, float SideY, Int16 Brightness, UInt8 Red, UInt8 Green, UInt8 Blue,
                                  float ShadowDepth, UInt32 Duration, float TextureScale)
{
    Int32 C;
    for (C = 0; C < 48; C++)
    {
        if (aPermanentShadows[C].Type == 0)
            break;
    }

    if (C >= 48)
    {
        UInt32 OldestTime = 0xffffffff;
        for (Int32 C2 = 0; C2 < 48; C2++)
        {
            if (aPermanentShadows[C2].ForwardX * aPermanentShadows[C2].ForwardX +
                        aPermanentShadows[C2].ForwardY * aPermanentShadows[C2].ForwardY <
                    0.25f &&
                aPermanentShadows[C2].SideX * aPermanentShadows[C2].SideX +
                        aPermanentShadows[C2].SideY * aPermanentShadows[C2].SideY <
                    0.25f &&
                aPermanentShadows[C2].StartTime < OldestTime)
            {
                C = C2;
                OldestTime = aPermanentShadows[C2].StartTime;
            }
        }
    }

    if (C < 48)
    {
        aPermanentShadows[C].Type = Type;
        aPermanentShadows[C].pTex = pTexture;
        aPermanentShadows[C].Coors = *pCoors;
        aPermanentShadows[C].ForwardX = ForwardX;
        aPermanentShadows[C].ForwardY = ForwardY;
        aPermanentShadows[C].SideX = SideX;
        aPermanentShadows[C].SideY = SideY;
        aPermanentShadows[C].Brightness = Brightness;
        aPermanentShadows[C].Red = Red;
        aPermanentShadows[C].Green = Green;
        aPermanentShadows[C].Blue = Blue;
        aPermanentShadows[C].ShadowDepth = ShadowDepth;
        aPermanentShadows[C].Duration = Duration;
        aPermanentShadows[C].TextureScale = TextureScale;
        aPermanentShadows[C].StartTime = CTimer::m_snTimeInMilliseconds;
    }
}

bool CShadows::StoreStaticShadow(u_native ID, UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX,
                                 float ForwardY, float SideX, float SideY, Int16 Brightness, UInt8 Red, UInt8 Green,
                                 UInt8 Blue, float ShadowDepth, float TextureScale, float MaxDist, bool bFromTree,
                                 float Margin)
{
    float DistSqr = (pCoors->x - TheCamera.GetPosition().x) * (pCoors->x - TheCamera.GetPosition().x) +
                    (pCoors->y - TheCamera.GetPosition().y) * (pCoors->y - TheCamera.GetPosition().y);

    if (MaxDist != 0.0f)
    {
        if (DistSqr >= MaxDist * MaxDist)
            return true;
    }

    if (MaxDist != 0.0f)
    {
        float Dist = CMaths::Sqrt(DistSqr);
        if (Dist >= MaxDist * 0.75f)
        {
            float ShadowStrength = 1.0f - (Dist - MaxDist * 0.75f) * (4.0f / MaxDist);
            Brightness = Brightness * ShadowStrength;
            Red = Red * ShadowStrength;
            Green = Green * ShadowStrength;
            Blue = Blue * ShadowStrength;
        }
    }

    Int16 C;
    for (C = 0; C < 48; C++)
    {
        if (aStaticShadows[C].ID == ID && aStaticShadows[C].pFirstBunch)
            break;
    }

    if (C < 48)
    {
        if ((CMaths::Abs(pCoors->x - aStaticShadows[C].Coors.x) < Margin &&
             CMaths::Abs(pCoors->y - aStaticShadows[C].Coors.y) < Margin) ||
            (CMaths::Abs(pCoors->x - aStaticShadows[C].Coors.x) < 0.05f &&
             CMaths::Abs(pCoors->y - aStaticShadows[C].Coors.y) < 0.05f &&
             CMaths::Abs(pCoors->z - aStaticShadows[C].Coors.z) < 2.0f && aStaticShadows[C].ForwardX == ForwardX &&
             aStaticShadows[C].ForwardY == ForwardY && aStaticShadows[C].SideX == SideX &&
             aStaticShadows[C].SideY == SideY))
        {
            aStaticShadows[C].Type = Type;
            aStaticShadows[C].UpdatedThisFrame = true;
            aStaticShadows[C].pTex = pTexture;
            aStaticShadows[C].Brightness = Brightness;
            aStaticShadows[C].Red = Red;
            aStaticShadows[C].Green = Green;
            aStaticShadows[C].Blue = Blue;
            aStaticShadows[C].ShadowDepth = ShadowDepth;
            aStaticShadows[C].TextureScale = TextureScale;
            aStaticShadows[C].bFromTree = bFromTree;
            aStaticShadows[C].TimeAdded = CTimer::m_snTimeInMilliseconds;
            return true;
        }
        aStaticShadows[C].Free();
    }
    else
    {
        for (C = 0; C < 48; C++)
        {
            if (aStaticShadows[C].pFirstBunch == NULL)
                break;
        }
        if (C == 48)
            return true;
    }

    aStaticShadows[C].ID = ID;
    aStaticShadows[C].Type = Type;
    aStaticShadows[C].pTex = pTexture;
    aStaticShadows[C].Brightness = Brightness;
    aStaticShadows[C].Red = Red;
    aStaticShadows[C].Green = Green;
    aStaticShadows[C].Blue = Blue;
    aStaticShadows[C].ShadowDepth = ShadowDepth;
    aStaticShadows[C].TextureScale = TextureScale;
    aStaticShadows[C].Coors = *pCoors;
    aStaticShadows[C].UpdatedThisFrame = true;
    aStaticShadows[C].bFromTree = bFromTree;
    aStaticShadows[C].ForwardX = ForwardX;
    aStaticShadows[C].ForwardY = ForwardY;
    aStaticShadows[C].SideX = SideX;
    aStaticShadows[C].SideY = SideY;
    aStaticShadows[C].TimeAdded = CTimer::m_snTimeInMilliseconds;
    GeneratePolysForStaticShadow(C);
    if (aStaticShadows[C].pFirstBunch)
        return true;
    return false;
}

void CStaticShadow::Free()
{
    if (pFirstBunch)
    {
        CPolyBunch *pOldEmptyBunchList = CShadows::pEmptyBunchList;
        CShadows::pEmptyBunchList = pFirstBunch;
        CPolyBunch *pCurrentBunch = pFirstBunch;
        while (pCurrentBunch->pNext)
            pCurrentBunch = pCurrentBunch->pNext;
        pCurrentBunch->pNext = pOldEmptyBunchList;
    }
    pFirstBunch = NULL;
    ID = 0;
}

void CShadows::RenderStaticShadows(bool renderAdditive)
{
    RenderBuffer::ClearRenderBuffer();

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet((RwRenderState)30, (void *)0);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);

    for (Int32 C = 0; C < 48; C++)
        aStaticShadows[C].bRendered = false;

    for (Int32 C = 0; C < 48; C++)
    {
        if (!aStaticShadows[C].pFirstBunch || aStaticShadows[C].bRendered)
            continue;

        SetRenderModeForShadowType(aStaticShadows[C].Type);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(aStaticShadows[C].pTex));

        for (Int32 C2 = C; C2 < 48; C2++)
        {
            if (!aStaticShadows[C2].pFirstBunch)
                continue;

            bool bAdditive =
                aStaticShadows[C2].Type == SHAD_TYPE_ADDITIVE || aStaticShadows[C2].pTex == gpBloodPoolTex ||
                aStaticShadows[C2].pTex == gpShadowHeadLightsTex || aStaticShadows[C2].pTex == gpShadowHeadLightsTex2 ||
                aStaticShadows[C2].pTex == gpShadowExplosionTex;

            if (aStaticShadows[C].Type != aStaticShadows[C2].Type || aStaticShadows[C].pTex != aStaticShadows[C2].pTex)
                continue;

            if (renderAdditive == bAdditive)
            {
                for (CPolyBunch *pBunch = aStaticShadows[C2].pFirstBunch; pBunch; pBunch = pBunch->pNext)
                {
                    UInt8 r, g, b;
                    AffectColourWithLighting(aStaticShadows[C2].Type, aStaticShadows[C2].lightingMult,
                                             aStaticShadows[C2].Red, aStaticShadows[C2].Green, aStaticShadows[C2].Blue,
                                             &r, &g, &b);

                    RwImVertexIndex *pIndex;
                    RwIm3DVertex *pVertex;
                    RenderBuffer::StartStoring(pBunch->NumPoints * 3 - 6, pBunch->NumPoints, &pIndex, &pVertex);

                    for (Int32 i = 0; i < pBunch->NumPoints; i++)
                    {
                        RwIm3DVertexSetRGBA(&pVertex[i], r, g, b,
                                            aStaticShadows[C2].Brightness * (1.0f - CWeather::Foggyness * 0.5f));
                        RwIm3DVertexSetU(&pVertex[i], pBunch->nTextureX[i] * 0.005f);
                        RwIm3DVertexSetV(&pVertex[i], pBunch->nTextureY[i] * 0.005f);
                        RwIm3DVertexSetPos(&pVertex[i], pBunch->Coors[i].x, pBunch->Coors[i].y,
                                           pBunch->Coors[i].z + 0.06f);
                    }
                    for (Int32 i = 0; i < pBunch->NumPoints * 3 - 6; i++)
                        pIndex[i] = ShadowIndexList[i];

                    RenderBuffer::StopStoring();
                }
            }
            aStaticShadows[C2].bRendered = true;
        }
        RenderBuffer::RenderStuffInBuffer();
    }

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
}

void CShadows::GeneratePolysForStaticShadow(Int16 ShadowNum)
{
    CVector Pos = aStaticShadows[ShadowNum].Coors;
    float SizeX = CMaths::Abs(aStaticShadows[ShadowNum].ForwardX) + CMaths::Abs(aStaticShadows[ShadowNum].SideX);
    float SizeY = CMaths::Abs(aStaticShadows[ShadowNum].ForwardY) + CMaths::Abs(aStaticShadows[ShadowNum].SideY);
    float XMin = Pos.x - SizeX;
    float XMax = Pos.x + SizeX;
    float YMin = Pos.y - SizeY;
    float YMax = Pos.y + SizeY;

    Int32 SectorXMin = MAX((Int32)CMaths::Floor(XMin / 50.0f + 60.0f), 0);
    Int32 SectorYMin = MAX((Int32)CMaths::Floor(YMin / 50.0f + 60.0f), 0);
    Int32 SectorXMax = MIN((Int32)CMaths::Floor(XMax / 50.0f + 60.0f), 119);
    Int32 SectorYMax = MIN((Int32)CMaths::Floor(YMax / 50.0f + 60.0f), 119);

    CWorld::AdvanceCurrentScanCode();

    for (Int32 Y = SectorYMin; Y <= SectorYMax; Y++)
    {
        for (Int32 X = SectorXMin; X <= SectorXMax; X++)
        {
            CSector &Sector = CWorld::GetSector(X, Y);
            CastShadowSectorList(Sector.GetOverlapBuildingPtrList(), XMin, YMin, XMax, YMax, &Pos,
                                 aStaticShadows[ShadowNum].ForwardX, aStaticShadows[ShadowNum].ForwardY,
                                 aStaticShadows[ShadowNum].SideX, aStaticShadows[ShadowNum].SideY, 0, 0, 0, 0,
                                 aStaticShadows[ShadowNum].ShadowDepth, aStaticShadows[ShadowNum].TextureScale,
                                 &aStaticShadows[ShadowNum].pFirstBunch, &aStaticShadows[ShadowNum].lightingMult, 0);
        }
    }
}

// the texture types' names aren't in the DWARF
void CShadows::StoreShadowToBeRendered(UInt8 Type, CVector *pCoors, float ForwardX, float ForwardY, float SideX,
                                       float SideY, Int16 Brightness, UInt8 Red, UInt8 Green, UInt8 Blue)
{
    switch (Type)
    {
    case 1:
        StoreShadowToBeRendered(SHAD_TYPE_DARK, gpShadowCarTex, pCoors, ForwardX, ForwardY, SideX, SideY, Brightness,
                                Red, Green, Blue, 15.0f, false, 1.0f, NULL, false);
        break;
    case 2:
        StoreShadowToBeRendered(SHAD_TYPE_DARK, gpShadowPedTex, pCoors, ForwardX, ForwardY, SideX, SideY, Brightness,
                                Red, Green, Blue, 15.0f, false, 1.0f, NULL, false);
        break;
    case 3:
        StoreShadowToBeRendered(SHAD_TYPE_ADDITIVE, gpShadowExplosionTex, pCoors, ForwardX, ForwardY, SideX, SideY,
                                Brightness, Red, Green, Blue, 15.0f, false, 1.0f, NULL, false);
        break;
    case 4:
        StoreShadowToBeRendered(SHAD_TYPE_DARK, gpShadowHeliTex, pCoors, ForwardX, ForwardY, SideX, SideY, Brightness,
                                Red, Green, Blue, 15.0f, false, 1.0f, NULL, false);
        break;
    case 5:
        StoreShadowToBeRendered(SHAD_TYPE_ADDITIVE, gpShadowHeadLightsTex, pCoors, ForwardX, ForwardY, SideX, SideY,
                                Brightness, Red, Green, Blue, 15.0f, false, 1.0f, NULL, false);
        break;
    case 6:
        StoreShadowToBeRendered(SHAD_TYPE_DARK, gpBloodPoolTex, pCoors, ForwardX, ForwardY, SideX, SideY, Brightness,
                                Red, Green, Blue, 15.0f, false, 1.0f, NULL, false);
        break;
    }
}

void CShadows::StoreShadowToBeRendered(UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX, float ForwardY,
                                       float SideX, float SideY, Int16 Brightness, UInt8 Red, UInt8 Green, UInt8 Blue,
                                       float ShadowDepth, bool OnWater, float TextureScale,
                                       CRealTimeShadow *pRealTimeShadow, bool bIsPlayer)
{
    if (ShadowsStoredToBeRendered >= 48)
        return;

    asShadowsStored[ShadowsStoredToBeRendered].Type = Type;
    asShadowsStored[ShadowsStoredToBeRendered].pTex = pTexture;
    asShadowsStored[ShadowsStoredToBeRendered].Coors = *pCoors;
    asShadowsStored[ShadowsStoredToBeRendered].ForwardX = ForwardX;
    asShadowsStored[ShadowsStoredToBeRendered].ForwardY = ForwardY;
    asShadowsStored[ShadowsStoredToBeRendered].SideX = SideX;
    asShadowsStored[ShadowsStoredToBeRendered].SideY = SideY;
    asShadowsStored[ShadowsStoredToBeRendered].Brightness = Brightness;
    asShadowsStored[ShadowsStoredToBeRendered].Red = Red;
    asShadowsStored[ShadowsStoredToBeRendered].Green = Green;
    asShadowsStored[ShadowsStoredToBeRendered].Blue = Blue;
    asShadowsStored[ShadowsStoredToBeRendered].ShadowDepth = ShadowDepth;
    asShadowsStored[ShadowsStoredToBeRendered].bIsPlayer = bIsPlayer;
    asShadowsStored[ShadowsStoredToBeRendered].OnWater = OnWater;
    asShadowsStored[ShadowsStoredToBeRendered].TextureScale = TextureScale;
    asShadowsStored[ShadowsStoredToBeRendered].pRealTimeShadow = pRealTimeShadow;
    ShadowsStoredToBeRendered++;
}

// the camera modes' names aren't confirmed (1 and 37)
void CShadows::StoreCarLightShadow(CVehicle *pCar, Int32 ID, RwTexture *pTexture, CVector *pShadowPos, float ForwardX,
                                   float ForwardY, float SideX, float SideY, UInt8 Red, UInt8 Green, UInt8 Blue,
                                   float Radius)
{
    if (TheCamera.Cams[TheCamera.ActiveCam].Mode != 1 && TheCamera.Cams[TheCamera.ActiveCam].Mode != 37 &&
        !CCutsceneMgr::IsCutsceneRunning() && pCar->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        if (FindPlayerVehicle(-1, false) != pCar)
            return;
        if (!FindPlayerPed(-1))
            return;
        if (((CBike *)pCar)->m_aWheelCounts[0] == 0.0f && ((CBike *)pCar)->m_aWheelCounts[1] == 0.0f)
            return;
    }

    if ((pShadowPos->x - TheCamera.GetPosition().x) * TheCamera.CamFrontXNorm +
            (pShadowPos->y - TheCamera.GetPosition().y) * TheCamera.CamFrontYNorm >
        -Radius)
    {
        StoreStaticShadow((u_native)pCar + ID, SHAD_TYPE_ADDITIVE, pTexture, pShadowPos, ForwardX, ForwardY, SideX,
                          SideY, 128, Red, Green, Blue, 6.0f, 1.0f, 0.0f, false, 0.05f);
    }
}

void CShadows::StoreShadowForPedObject(CEntity *pPed, float ShadowDisplacementX, float ShadowDisplacementY,
                                       float ShadowFrontX, float ShadowFrontY, float ShadowSideX, float ShadowSideY)
{
    CVector ShadowPos;
    ((CPed *)pPed)->GetBonePosition(ShadowPos, 0, false);
    float DistSqr = (ShadowPos.x - TheCamera.GetPosition().x) * (ShadowPos.x - TheCamera.GetPosition().x) +
                    (ShadowPos.y - TheCamera.GetPosition().y) * (ShadowPos.y - TheCamera.GetPosition().y);
    if (DistSqr >= MAX_DISTANCE_PED_SHADOWS_SQR)
        return;

    CPlayerPed *pPlayer = FindPlayerPed(-1);
    if (pPlayer != pPed && !TheCamera.IsSphereVisible(pPed->GetPosition(), 2.0f))
        return;

    float Dist = CMaths::Sqrt(DistSqr);
    Int16 Brightness = CTimeCycle::GetShadowStrength();
    if (Dist >= MAX_DISTANCE_PED_SHADOWS * 0.5f)
        Brightness = (1.0f - (Dist - MAX_DISTANCE_PED_SHADOWS * 0.5f) / (MAX_DISTANCE_PED_SHADOWS * 0.5f)) * Brightness;

    if (CGame::currArea != 0)
    {
        Brightness = Brightness * 0.65f;
        ShadowDisplacementX *= 0.5f;
        ShadowDisplacementY *= 0.5f;
        ShadowFrontX *= 0.75f;
        ShadowFrontY *= 0.75f;
        ShadowSideX *= 0.75f;
        ShadowSideY *= 0.75f;
    }

    ShadowPos.x += ShadowDisplacementX;
    ShadowPos.y += ShadowDisplacementY;

    StoreShadowToBeRendered(SHAD_TYPE_DARK, gpShadowPedTex, &ShadowPos, ShadowFrontX, ShadowFrontY, ShadowSideX,
                            ShadowSideY, Brightness, Brightness, Brightness, Brightness, 4.0f, false, 1.0f, NULL,
                            pPlayer == pPed);
}

void CShadows::CalcPedShadowValues(CVector UnitVecToLight, float *pShadowFrontX, float *pShadowFrontY,
                                   float *pShadowSideX, float *pShadowSideY, float *pShadowDisplacementX,
                                   float *pShadowDisplacementY)
{
    *pShadowFrontX = -UnitVecToLight.x;
    *pShadowFrontY = -UnitVecToLight.y;
    float Length = CMaths::Sqrt(*pShadowFrontX * *pShadowFrontX + *pShadowFrontY * *pShadowFrontY);
    float Mult = (Length + 1.0f) / Length;
    *pShadowFrontX *= Mult;
    *pShadowFrontY *= Mult;
    *pShadowSideX = -UnitVecToLight.y / Length;
    *pShadowSideY = UnitVecToLight.x / Length;
    *pShadowDisplacementX = -UnitVecToLight.x;
    *pShadowDisplacementY = -UnitVecToLight.y;
    *pShadowFrontX *= 0.5f;
    *pShadowFrontY *= 0.5f;
    *pShadowSideX *= 0.5f;
    *pShadowSideY *= 0.5f;
    *pShadowDisplacementX *= 0.5f;
    *pShadowDisplacementY *= 0.5f;
}

bool CShadows::StoreRealTimeShadow(CPhysical *pPhysical, float ShadowDisplacementX, float ShadowDisplacementY,
                                   float ShadowFrontX, float ShadowFrontY, float ShadowSideX, float ShadowSideY)
{
    CRealTimeShadow *pRealTimeShadow = pPhysical->m_pRealTimeShadow;
    if (!pRealTimeShadow)
        return false;

    CVector ShadowPos = pPhysical->GetPosition();
    if (pPhysical->GetIsTypePed())
    {
        float oldZ = ShadowPos.z;
        ((CPed *)pPhysical)->GetBonePosition(ShadowPos, 0, false);
        if (oldZ > ShadowPos.z)
            ShadowPos.z = oldZ;
        ShadowPos.z += -0.85f;
    }

    float DistSqr = (ShadowPos.x - TheCamera.GetPosition().x) * (ShadowPos.x - TheCamera.GetPosition().x) +
                    (ShadowPos.y - TheCamera.GetPosition().y) * (ShadowPos.y - TheCamera.GetPosition().y);

    if (pPhysical != FindPlayerPed(-1) &&
        !TheCamera.IsSphereVisible(ShadowPos, MobileSettings::Get(MS_Shadows) == 2 ? 6.0f : 2.0f))
        return false;

    float Dist = CMaths::Sqrt(DistSqr);
    Int16 ShadowStrength = CTimeCycle::GetShadowStrength();
    if (Dist >= MAX_DISTANCE_PED_SHADOWS * 0.5f)
        ShadowStrength =
            (1.0f - (Dist - MAX_DISTANCE_PED_SHADOWS * 0.5f) / (MAX_DISTANCE_PED_SHADOWS * 0.5f)) * ShadowStrength;
    ShadowStrength = ShadowStrength * (pRealTimeShadow->m_fadeVal / 100.0f);

    RwTexture *pTexture = pRealTimeShadow->GetShadowRwTexture();

    CVector sunVec = -CTimeCycle::m_VectorToSun[CTimeCycle::m_CurrentStoredValue];
    if (sunVec.z > -0.75f)
    {
        sunVec.z = -0.75f;
        float modLength = sunVec.Magnitude();
        sunVec.x /= modLength;
        sunVec.y /= modLength;
    }

    float azimuth = CMaths::ATan2(sunVec.x, sunVec.y) * 180.0f / PI;
    float elevation = CMaths::ATan2(sunVec.y, sunVec.z) * 180.0f / PI;
    RwFrame *pLightFrame = pRealTimeShadow->SetLightProperties(azimuth, -elevation, true);

    CVector dir(RwFrameGetMatrix(pLightFrame)->at);
    dir.Normalise();

    CalcPedShadowValues(dir, &ShadowFrontX, &ShadowFrontY, &ShadowSideX, &ShadowSideY, &ShadowDisplacementX,
                        &ShadowDisplacementY);
    ShadowPos.x -= ShadowDisplacementX * 2.5f;
    ShadowPos.y -= ShadowDisplacementY * 2.5f;

    float SHADOW_SCALE_FACTOR = pPhysical->GetIsTypePed() ? 1.5f : 2.25f;
    ShadowFrontX *= SHADOW_SCALE_FACTOR;
    ShadowFrontY *= SHADOW_SCALE_FACTOR;
    ShadowSideX *= SHADOW_SCALE_FACTOR;
    ShadowSideY *= SHADOW_SCALE_FACTOR;

    StoreShadowToBeRendered(SHAD_TYPE_MASKCOLOR, pTexture, &ShadowPos, ShadowFrontX, ShadowFrontY, ShadowSideX,
                            ShadowSideY, ShadowStrength, ShadowStrength, ShadowStrength, ShadowStrength, 4.0f, false,
                            1.0f, pRealTimeShadow, false);
    return true;
}

void CShadows::StoreShadowForPole(CEntity *pPole, float OffsetX, float OffsetY, float ShiftUp, float Length,
                                  float Width, UInt32 Number)
{
    // FAKEMATCH (#566): the DWARF declares ShadowStrength in the block after the checks (line 1459), but the original reads
    // the pole strength once, before AllocateMatrix, and uses it after; only a local initialised here does that
    Int32 ShadowStrength = CTimeCycle::GetPoleShadowStrength();
    if (ShadowStrength == 0)
        return;

    if (pPole->HasFullTransform() && pPole->GetMatrix().GetUp().z < 0.5f)
        return;

    float DisplacementX, DisplacementY;
    ShadowStrength = (pPole->GetMatrix().GetUp().z - 0.5f) * ShadowStrength * 2.0f;

    CVector ShadowPos = pPole->GetPosition();

    ShadowPos.x += pPole->GetMatrix().GetForward().x * OffsetY + pPole->GetMatrix().GetRight().x * OffsetX;
    ShadowPos.y += pPole->GetMatrix().GetForward().y * OffsetY + pPole->GetMatrix().GetRight().y * OffsetX;
    ShadowPos.z += ShiftUp;

    DisplacementX = -(Length * 0.5f * CTimeCycle::m_VectorToSun[CTimeCycle::m_CurrentStoredValue].x);
    DisplacementY = -(Length * 0.5f * CTimeCycle::m_VectorToSun[CTimeCycle::m_CurrentStoredValue].y);
    ShadowPos.x += DisplacementX;
    ShadowPos.y += DisplacementY;

    StoreStaticShadow((u_native)pPole + Number + 51, SHAD_TYPE_DARK, gpPostShadowTex, &ShadowPos, DisplacementX,
                      DisplacementY, CTimeCycle::m_fShadowSideX[CTimeCycle::m_CurrentStoredValue] * Width,
                      CTimeCycle::m_fShadowSideY[CTimeCycle::m_CurrentStoredValue] * Width,
                      (Int16)(2 * ShadowStrength / 3), 0, 0, 0, 9.0f, 1.0f, 40.0f, false, 0.0f);
}

void CShadows::SetRenderModeForShadowType(UInt8 ShadowType)
{
    switch (ShadowType)
    {
    case SHAD_TYPE_DARK:
    case SHAD_TYPE_OIL:
    case SHAD_TYPE_OIL_BURNING:
    case SHAD_TYPE_OIL_DONE_BURNING:
    case SHAD_TYPE_SCRIPT_OIL:
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        break;
    case SHAD_TYPE_ADDITIVE:
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
        break;
    case SHAD_TYPE_MASKCOLOR:
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDZERO);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCCOLOR);
        break;
    }
}

void CShadows::CastShadowSectorList(CPtrList &list, float XMin, float YMin, float XMax, float YMax, CVector *pShadowPos,
                                    float ForwardX, float ForwardY, float SideX, float SideY, Int16 Brightness,
                                    UInt8 Red, UInt8 Green, UInt8 Blue, float ShadowDepth, float TextureScale,
                                    CPolyBunch **ppBunch, UInt8 *lightingMult, Int32 ShadowType)
{
    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());
            if (pEntity->GetUsesCollision() && !pEntity->m_nFlags.bDontCastShadowsOn && pEntity->IsInCurrentArea() &&
                pEntity->GetMatrix().GetUp().z > 0.97f)
            {
                CRect BoundRect = pEntity->GetBoundRect();
                if (BoundRect.right > XMin && BoundRect.left < XMax && BoundRect.top > YMin && BoundRect.bottom < YMax)
                {
                    CColModel &ColModel = CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel();
                    if (pShadowPos->z - ShadowDepth < pEntity->GetPosition().z + ColModel.GetBoundBoxMax().z &&
                        pShadowPos->z > pEntity->GetPosition().z + ColModel.GetBoundBoxMin().z)
                    {
                        CastShadowEntityXY(pEntity, XMin, YMin, XMax, YMax, pShadowPos, ForwardX, ForwardY, SideX,
                                           SideY, Brightness, Red, Green, Blue, ShadowDepth, TextureScale, ppBunch,
                                           lightingMult, ShadowType);
                    }
                }
            }
        }
    }
}

void CShadows::CastPlayerShadowSectorList(CPtrList &list, float XMin, float YMin, float XMax, float YMax,
                                          CVector *pShadowPos, float ForwardX, float ForwardY, float SideX, float SideY,
                                          Int16 Brightness, UInt8 Red, UInt8 Green, UInt8 Blue, float ShadowDepth,
                                          float TextureScale, CPolyBunch **ppBunch, UInt8 *lightingMult,
                                          Int32 ShadowType)
{
    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());
            if (pEntity->GetUsesCollision() && pEntity->IsInCurrentArea() && pEntity->GetMatrix().GetUp().z > 0.97f)
            {
                CRect BoundRect = pEntity->GetBoundRect();
                if (BoundRect.right > XMin && BoundRect.left < XMax && BoundRect.top > YMin && BoundRect.bottom < YMax)
                {
                    CColModel &ColModel = CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel();
                    if (pShadowPos->z - ShadowDepth < pEntity->GetPosition().z + ColModel.GetBoundBoxMax().z &&
                        pShadowPos->z > pEntity->GetPosition().z + ColModel.GetBoundBoxMin().z)
                    {
                        CastShadowEntityXY(pEntity, XMin, YMin, XMax, YMax, pShadowPos, ForwardX, ForwardY, SideX,
                                           SideY, Brightness, Red, Green, Blue, ShadowDepth, TextureScale, ppBunch,
                                           lightingMult, ShadowType);
                    }
                }
            }
        }
    }
}

void CShadows::CastRealTimeShadowSectorList(CPtrList &list, float XMin, float YMin, float XMax, float YMax,
                                            CVector *pShadowPos, float ForwardX, float ForwardY, float SideX,
                                            float SideY, Int16 Brightness, UInt8 Red, UInt8 Green, UInt8 Blue,
                                            float ShadowDepth, float TextureScale, CPolyBunch **ppBunch,
                                            CRealTimeShadow *pRealTimeShadow, UInt8 *lightingMult)
{
    CPtrNode *pNode = list.GetHeadPtr();
    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());
            if (pEntity->GetUsesCollision() && !pEntity->m_nFlags.bDontCastShadowsOn && pEntity->IsInCurrentArea())
            {
                CRect BoundRect = pEntity->GetBoundRect();
                if (BoundRect.right > XMin && BoundRect.left < XMax && BoundRect.top > YMin && BoundRect.bottom < YMax)
                {
                    CColModel &ColModel = CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel();
                    if (pShadowPos->z - ShadowDepth < pEntity->GetPosition().z + ColModel.GetBoundBoxMax().z &&
                        pShadowPos->z > pEntity->GetPosition().z + ColModel.GetBoundBoxMin().z)
                    {
                        CastShadowEntityXYZ(pEntity, pShadowPos, ForwardX, ForwardY, SideX, SideY, Brightness, Red,
                                            Green, Blue, ShadowDepth, TextureScale, ppBunch, pRealTimeShadow,
                                            lightingMult);
                    }
                }
            }
        }
    }
}

bool UseAdvancedShadows(Int32 Type)
{
    if (MobileSettings::Get(MS_Shadows) == 2)
    {
        switch (Type)
        {
        case 0:
        case 1:
        case 9:
        case 10:
        case 11:
            return true;
        }
    }
    return false;
}

void CShadows::StoreShadowForTree(CEntity *pTree)
{
}

void CShadows::UpdateStaticShadows()
{
    MAX_DISTANCE_PED_SHADOWS = MobileSettings::Get(MS_Shadows) == 2 ? 32.0f : 15.0f;
    MAX_DISTANCE_PED_SHADOWS_SQR = MAX_DISTANCE_PED_SHADOWS * MAX_DISTANCE_PED_SHADOWS;

    for (Int32 C = 0; C < 48; C++)
    {
        if (aStaticShadows[C].pFirstBunch && !aStaticShadows[C].UpdatedThisFrame &&
            (!aStaticShadows[C].bFromTree || CTimer::m_snTimeInMilliseconds > aStaticShadows[C].TimeAdded + 5000))
        {
            aStaticShadows[C].Free();
        }
        aStaticShadows[C].UpdatedThisFrame = false;
    }
}

void CShadows::GunShotSetsOilOnFire(const CVector *pShotStart, const CVector *pShotEnd)
{
    CVector Start = *pShotStart;
    Start.z *= 0.27f;
    CVector End = *pShotEnd;
    End.z *= 0.27f;

    float ClosestDist = 1.0f;
    Int32 Closest = -1;
    for (Int32 C = 0; C < 48; C++)
    {
        if (aPermanentShadows[C].Type == SHAD_TYPE_SCRIPT_OIL || aPermanentShadows[C].Type == SHAD_TYPE_OIL)
        {
            CVector Pos = aPermanentShadows[C].Coors;
            Pos.z *= 0.27f;
            float Dist = CCollision::DistToLine(&Start, &End, &Pos);
            if (Dist < ClosestDist)
            {
                ClosestDist = Dist;
                Closest = C;
            }
        }
    }

    if (Closest >= 0)
    {
        aPermanentShadows[Closest].Type = SHAD_TYPE_OIL_BURNING;
        gFireManager.StartFire(aPermanentShadows[Closest].Coors, 1.8f, false, NULL, 2000, 0, true);
    }
}

void CShadows::RenderIndicatorShadow(u_native ID, UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX,
                                     float ForwardY, float SideX, float SideY, Int16 Brightness)
{
    float Size = MAX(ForwardX, -SideY);
    CVector Pos = *pCoors;
    C3dMarkers::PlaceMarkerSet(ID, 1, Pos, Size * 0.8f, COLMISSIONMARKER.red, COLMISSIONMARKER.green,
                               COLMISSIONMARKER.blue, 255, 2048, 0.2f, 0);
    C3dMarkers::PlaceMarkerSet(ID, 1, Pos, Size * 0.9f, COLMISSIONMARKER.red, COLMISSIONMARKER.green,
                               COLMISSIONMARKER.blue, 255, 2048, 0.2f, 0);
    C3dMarkers::PlaceMarkerSet(ID, 1, Pos, Size, COLMISSIONMARKER.red, COLMISSIONMARKER.green, COLMISSIONMARKER.blue,
                               255, 2048, 0.2f, 0);
}

void CShadows::AffectColourWithLighting(uint8 shadowType, uint8 lightingMult, uint8 origR, uint8 origG, uint8 origB,
                                        uint8 *r, uint8 *g, uint8 *b)
{
    float colMult;
    if (shadowType == SHAD_TYPE_ADDITIVE)
        colMult = 1.0f;
    else
    {
        float dayNightLightingMult = 1.0f - cbrGetDayNightBalanceParam();
        dayNightLightingMult = dayNightLightingMult * 0.6f + 0.4f;
        float polyLightingMult = CColTriangle::CalculateLighting(lightingMult, 0.5f);
        polyLightingMult = polyLightingMult * 0.7f + 0.3f;
        colMult = MIN(dayNightLightingMult, polyLightingMult);
    }
    *r = origR * colMult;
    *g = origG * colMult;
    *b = origB * colMult;
}

void CShadows::UpdatePermanentShadows()
{
    static Int32 lastSetting = -1;

    Int32 setting = MobileSettings::Get(MS_Shadows);
    if (setting != 0 && setting != lastSetting)
    {
        CTxdStore::PushCurrentTxd();
        CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), NULL);
        gpShadowCarTex = RwTextureRead(setting == 2 ? "shad_car_dark" : "shad_car", NULL);
        gpShadowPedTex = RwTextureRead(setting == 2 ? "shad_ped_dark" : "shad_ped", NULL);
        gpShadowHeliTex = RwTextureRead(setting == 2 ? "shad_heli_dark" : "shad_heli", NULL);
        gpShadowBikeTex = RwTextureRead(setting == 2 ? "shad_bike_dark" : "shad_bike", NULL);
        gpShadowBaronTex = RwTextureRead(setting == 2 ? "shad_rcbaron_dark" : "shad_rcbaron", NULL);
        gpPostShadowTex = RwTextureRead(setting == 2 ? "lamp_shad_64_dark" : "lamp_shad_64", NULL);
        CTxdStore::PopCurrentTxd();
        lastSetting = setting;
    }

    for (Int32 C = 0; C < 48; C++)
    {
        if (aPermanentShadows[C].Type == SHAD_TYPE_NONE)
            continue;

        UInt32 TimeSinceStart = CTimer::m_snTimeInMilliseconds - aPermanentShadows[C].StartTime;
        if (TimeSinceStart >= aPermanentShadows[C].Duration)
        {
            aPermanentShadows[C].Type = SHAD_TYPE_NONE;
            continue;
        }

        bool bStored;
        if (TimeSinceStart < aPermanentShadows[C].Duration * 3 / 4)
        {
            bStored = StoreStaticShadow(
                (u_native)&aPermanentShadows[C], aPermanentShadows[C].Type, aPermanentShadows[C].pTex,
                &aPermanentShadows[C].Coors, aPermanentShadows[C].ForwardX, aPermanentShadows[C].ForwardY,
                aPermanentShadows[C].SideX, aPermanentShadows[C].SideY, aPermanentShadows[C].Brightness,
                aPermanentShadows[C].Red, aPermanentShadows[C].Green, aPermanentShadows[C].Blue,
                aPermanentShadows[C].ShadowDepth, 1.0f, 40.0f, false, 0.0f);
        }
        else
        {
            float Mult = 1.0f - (float)(TimeSinceStart - aPermanentShadows[C].Duration * 3 / 4) /
                                    (float)(aPermanentShadows[C].Duration / 4);
            bStored = StoreStaticShadow(
                (u_native)&aPermanentShadows[C], aPermanentShadows[C].Type, aPermanentShadows[C].pTex,
                &aPermanentShadows[C].Coors, aPermanentShadows[C].ForwardX, aPermanentShadows[C].ForwardY,
                aPermanentShadows[C].SideX, aPermanentShadows[C].SideY, aPermanentShadows[C].Brightness * Mult,
                aPermanentShadows[C].Red * Mult, aPermanentShadows[C].Green * Mult, aPermanentShadows[C].Blue * Mult,
                aPermanentShadows[C].ShadowDepth, 1.0f, 40.0f, false, 0.0f);
        }

        if (!bStored && aPermanentShadows[C].Type != SHAD_TYPE_SCRIPT_OIL)
            aPermanentShadows[C].Type = SHAD_TYPE_NONE;
    }

    if ((CTimer::m_FrameCounter & 3) == 0)
    {
        for (Int32 C = 0; C < 48; C++)
        {
            if (aPermanentShadows[C].Type != SHAD_TYPE_OIL_BURNING)
                continue;

            aPermanentShadows[C].Type = SHAD_TYPE_OIL_DONE_BURNING;
            aPermanentShadows[C].StartTime = CTimer::m_snTimeInMilliseconds;
            aPermanentShadows[C].Duration = 2000;

            float ClosestDist = 3.0f;
            Int32 Closest = -1;
            for (Int32 C2 = 0; C2 < 48; C2++)
            {
                if (aPermanentShadows[C2].Type == SHAD_TYPE_SCRIPT_OIL || aPermanentShadows[C2].Type == SHAD_TYPE_OIL)
                {
                    float Dist = (aPermanentShadows[C].Coors - aPermanentShadows[C2].Coors).Magnitude();
                    if (Dist < ClosestDist)
                    {
                        ClosestDist = Dist;
                        Closest = C2;
                    }
                }
            }

            if (Closest >= 0)
            {
                aPermanentShadows[Closest].Type = SHAD_TYPE_OIL_JUST_IGNITED;
                gFireManager.StartFire(aPermanentShadows[Closest].Coors, 1.8f, false, NULL, 2000, 0, true);

                float DirX = aPermanentShadows[Closest].Coors.x - aPermanentShadows[C].Coors.x;
                float DirY = aPermanentShadows[Closest].Coors.y - aPermanentShadows[C].Coors.y;
                ClosestDist = 3.0f;
                Closest = -1;
                for (Int32 C2 = 0; C2 < 48; C2++)
                {
                    if (aPermanentShadows[C2].Type == SHAD_TYPE_SCRIPT_OIL ||
                        aPermanentShadows[C2].Type == SHAD_TYPE_OIL)
                    {
                        float Dist = (aPermanentShadows[C].Coors - aPermanentShadows[C2].Coors).Magnitude();
                        if (Dist < ClosestDist &&
                            (aPermanentShadows[C2].Coors.x - aPermanentShadows[C].Coors.x) * DirX +
                                    (aPermanentShadows[C2].Coors.y - aPermanentShadows[C].Coors.y) * DirY <
                                0.0f)
                        {
                            ClosestDist = Dist;
                            Closest = C2;
                        }
                    }
                }

                if (Closest >= 0)
                {
                    aPermanentShadows[Closest].Type = SHAD_TYPE_OIL_JUST_IGNITED;
                    gFireManager.StartFire(aPermanentShadows[Closest].Coors, 1.8f, false, NULL, 2000, 0, true);
                }
            }
        }

        for (Int32 C = 0; C < 48; C++)
        {
            if (aPermanentShadows[C].Type == SHAD_TYPE_OIL_JUST_IGNITED)
                aPermanentShadows[C].Type = SHAD_TYPE_OIL_BURNING;
        }
    }
}

void CShadows::RemoveOilInArea(float MinX, float MaxX, float MinY, float MaxY)
{
    for (Int32 C = 0; C < 48; C++)
    {
        if ((aPermanentShadows[C].Type == SHAD_TYPE_SCRIPT_OIL || aPermanentShadows[C].Type == SHAD_TYPE_OIL) &&
            aPermanentShadows[C].Coors.x > MinX && aPermanentShadows[C].Coors.x < MaxX &&
            aPermanentShadows[C].Coors.y > MinY && aPermanentShadows[C].Coors.y < MaxY)
        {
            aPermanentShadows[C].Type = SHAD_TYPE_NONE;
        }
    }
}

void CShadows::PrintDebugPoly(CVector *pVect1, CVector *pVect2, CVector *pVect3)
{
}

// model 441's name isn't confirmed
void CShadows::RenderExtraPlayerShadows()
{
    if (CTimeCycle::GetLightShadowStrength() == 0)
        return;

    CVehicle *pCar = FindPlayerVehicle(-1, false);
    if (!pCar || pCar->GetModelIndex() == 441 || pCar->GetVehicleAppearance() == APR_BIKE)
        return;
    if (pCar->GetBaseVehicleType() == VEHICLE_TYPE_BOAT || pCar->GetBaseVehicleType() == VEHICLE_TYPE_FAKE_PLANE ||
        pCar->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        return;

    for (Int32 C = 0; C < CPointLights::NumLights; C++)
    {
        if (CPointLights::aLights[C].Type != 0 || !CPointLights::aLights[C].bCastsShadowFromPlayerCarAndPed)
            continue;
        if (CPointLights::aLights[C].Red == 0.0f && CPointLights::aLights[C].Green == 0.0f &&
            CPointLights::aLights[C].Blue == 0.0f)
            continue;

        CVector Diff = CPointLights::aLights[C].Coors - FindPlayerCoors(-1);
        float Dist = Diff.Magnitude();
        if (Dist >= CPointLights::aLights[C].Range)
            continue;

        Int32 Strength;
        if (Dist < CPointLights::aLights[C].Range * 0.5f)
            Strength = 5 * CTimeCycle::GetLightShadowStrength() / 8;
        else
            Strength = (1.0f - (Dist * 2.0f - CPointLights::aLights[C].Range) / CPointLights::aLights[C].Range) *
                       (5 * CTimeCycle::GetLightShadowStrength() / 8);

        CVector CarPos = FindPlayerVehicle(-1, false)->GetPosition();
        Diff.x *= 1.0f / Dist;
        Diff.y *= 1.0f / Dist;

        float HalfLength = (pCar->GetColModel().GetBoundBoxMax().y - pCar->GetColModel().GetBoundBoxMin().y) * 0.5f;
        float HalfWidth = (pCar->GetColModel().GetBoundBoxMax().x - pCar->GetColModel().GetBoundBoxMin().x) * 0.5f;
        float Offset = HalfLength - pCar->GetColModel().GetBoundBoxMax().y;

        CVector ShadowPos;
        ShadowPos.x = CarPos.x - Diff.x * 1.2f - Offset * pCar->GetMatrix().GetForward().x;
        ShadowPos.y = CarPos.y - Diff.y * 1.2f - Offset * pCar->GetMatrix().GetForward().y;
        ShadowPos.z = CarPos.z;

        if (pCar->GetMatrix().GetUp().z > 0.0f)
        {
            StoreShadowToBeRendered(
                SHAD_TYPE_DARK, gpShadowCarTex, &ShadowPos, HalfLength * pCar->GetMatrix().GetForward().x,
                HalfLength * pCar->GetMatrix().GetForward().y, HalfWidth * pCar->GetMatrix().GetRight().x,
                HalfWidth * pCar->GetMatrix().GetRight().y, Strength, 0, 0, 0, 4.5f, false, 1.0f, NULL, false);
        }
        else
        {
            StoreShadowToBeRendered(
                SHAD_TYPE_DARK, gpShadowCarTex, &ShadowPos, HalfLength * pCar->GetMatrix().GetForward().x,
                HalfLength * pCar->GetMatrix().GetForward().y, -HalfWidth * pCar->GetMatrix().GetRight().x,
                -HalfWidth * pCar->GetMatrix().GetRight().y, Strength, 0, 0, 0, 4.5f, false, 1.0f, NULL, false);
        }
    }
}

void CShadows::TidyUpShadows()
{
    for (Int32 C = 0; C < 48; C++)
        aPermanentShadows[C].Type = SHAD_TYPE_NONE;
}

void RenderBuffer::ClearRenderBuffer()
{
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
}

void RenderBuffer::StartStoring(int32 IndicesWeNeed, int32 VerticesWeNeed, RwImVertexIndex **ppIndex,
                                RwIm3DVertex **ppVertex)
{
    if (TempBufferIndicesStored + IndicesWeNeed >= 4096)
        RenderStuffInBuffer();
    if (TempBufferVerticesStored + VerticesWeNeed >= 2048)
        RenderStuffInBuffer();
    *ppIndex = &TempBufferRenderIndexList[TempBufferIndicesStored];
    *ppVertex = &TempVertexBuffer.m_3d[TempBufferVerticesStored];
    IndicesToBeStored = IndicesWeNeed;
    VerticesToBeStored = VerticesWeNeed;
}

void RenderBuffer::StopStoring()
{
    for (Int32 C = TempBufferIndicesStored; C < TempBufferIndicesStored + IndicesToBeStored; C++)
        TempBufferRenderIndexList[C] += TempBufferVerticesStored;
    TempBufferIndicesStored += IndicesToBeStored;
    TempBufferVerticesStored += VerticesToBeStored;
}

void RenderBuffer::RenderStuffInBuffer()
{
    if (TempBufferVerticesStored)
    {
        if (RwIm3DTransform(TempVertexBuffer.m_3d, TempBufferVerticesStored, NULL, rwIM3D_VERTEXUV))
        {
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
            RwIm3DEnd();
        }
    }
    else
    {
        if (RwIm3DTransform(TempVertexBuffer.m_3d, 1, NULL, rwIM3D_VERTEXUV))
        {
            RwImVertexIndex Indices[3] = {0, 0, 0};
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Indices, 3);
            RwIm3DEnd();
        }
    }
    ClearRenderBuffer();
}
