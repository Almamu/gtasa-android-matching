// Not matching yet (chunk #76). Drafted, 57 of 61 matching; what's left:
// - not drafted: CSpecialFX::Render2DFXs, CBulletTraces::AddTrace (both), CBulletTraces::Render,
//   CBrightLights::Render, CShinyTexts::Render, C3dMarkers::Render, C3dMarkers::PlaceMarker, CCheckpoint::Render,
//   CCheckpoints::Update, CMirrors::BeforeConstructRenderList, RenderReflections, RenderMirrorBuffer,
//   BuildCameraMatrixForScreens; data: Screens8Track, MirrorIndex, MirrorVertex, bFudgeNow, the 24-byte .rodata
//   index table {4,1,3,1,0,3,0,2,3,3,2,5} (owner unknown) and C3dMarkers::Render's statics
// - DirectionArrowSet: same size; the original stores the index/bActive at +0x8e in another order
// - DirectionArrowsDraw: same size; frame 0x188 against the original's 0x180 (it copies the normal with ldm/stm)
// - CMirrors::CreateBuffer: same size, push {r4, r5, r6, r7, lr} against {r4, r5, r7, lr}: ours keeps the
//   reflBuffer address in r6 for the last two stores, the original reloads it from the GOT
// - CMirrors::BeforeMainRender: 4 bytes longer; ours returns with pop.w {.., lr}; bx lr, the original pop {.., pc}
#include "specialfx.h"
#include "PostEffects.h"
#include "../FrontEnd/hud_colour.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Core/Timer.h"
#include "../Effects/fx.h"
#include "../RwStuff/setup.h"
#include "RealTimeShadow.h"
#include "../skeleton/skeleton.h"
#include "../../RWMBR/SDK/src/bacamera.h"
#include "../RwStuff/lights.h"
#include "../../RWMBR/SDK/gl2toes2/emuinternal.h"
#include "../Core/World.h"
#include "../Core/fileMgr.h"
#include "../Collision/ColStore.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Renderer/Streaming.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../Core/Camera.h"
#include "Sprite.h"
#include "../Core/TimeCycle.h"
#include "../Core/player.h"
#include "../Peds/PlayerPed.h"
#include "../RwStuff/TxdStore.h"
#include "../Weapons/WeaponInfo.h"
#include "../../RWMBR/SDK/src/batextur.h"
#include "../../RWMBR/SDK/src/pipe/p2/baim3d.h"
#include "../Maths/Maths.h"
#include "../../RWMBR/SDK/src/baframe.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"
#include "../../RWMBR/SDK/world/bageomet.h"

float TrafficLightsSide[6] = {-0.09f, 0.09f, 0.162f, 0.09f, -0.09f, -0.162f};
float TrafficLightsUp[6] = {0.162f, 0.162f, 0.0f, -0.162f, -0.162f, 0.0f};
UInt16 TrafficLightIndices[12] = {0, 1, 5, 1, 2, 3, 1, 3, 4, 1, 4, 5};

CBulletTrace CBulletTraces::aTraces[16];
CRegisteredMotionBlurStreak CMotionBlurStreaks::aStreaks[4];
Int32 CBrightLights::NumBrightLights;
CBrightLight CBrightLights::aBrightLights[32];
Int32 CShinyTexts::NumShinyTexts;
CShinyText CShinyTexts::aShinyTexts[32];
RpClump *C3dMarkers::m_pRpClumpArray[7];
C3dMarker C3dMarkers::m_aMarkerArray[32];
int32 C3dMarkers::NumActiveMarkers;
CRGBA C3dMarkers::m_colDiamond(255, 255, 255, 255);
float C3dMarkers::m_angleDiamond;
bool8 C3dMarkers::IgnoreRenderLimit;
CCheckpoint CCheckpoints::m_aCheckPtArray[32];
int32 CCheckpoints::NumActiveCPts;
CLightFx CLightFxs::m_aLightFxArray[32];
int32 CLightFxs::NumActiveLightFxs;
RwRaster *CLightFxs::backBufferRas;
bool CSpecialFX::bVideoCam;
bool CSpecialFX::bLiftCam;
UInt32 CSpecialFX::SnapShotFrames;
bool CSpecialFX::bSnapShotActive;

RwTexture *gpFinishFlagTex;

void LittleTest();
void DefinedState();
void RenderScene(bool setCamPos);

C3dMarkers::user3dMarkers C3dMarkers::ms_user3dMarkers[5];
RwRGBA C3dMarkers::m_user3dMarkerColor;

Int32 C3dMarkers::User3dMarkerFindFirstFreeSlot()
{
    for (Int32 i = 0; i < 5; i++)
    {
        if (!ms_user3dMarkers[i].bActive)
            return i;
    }
    return -1;
}

Int32 C3dMarkers::User3dMarkerSet(float x, float y, float z, Int32 colID)
{
    Int32 n = User3dMarkerFindFirstFreeSlot();
    if (n == -1)
        return -1;

    ms_user3dMarkers[n].pos.x = x;
    ms_user3dMarkers[n].pos.y = y;
    ms_user3dMarkers[n].pos.z = z;

    ms_user3dMarkers[n].r = HudColour.GetRGBA(colID).red;
    ms_user3dMarkers[n].g = HudColour.GetRGBA(colID).green;
    ms_user3dMarkers[n].b = HudColour.GetRGBA(colID).blue;

    ms_user3dMarkers[n].bActive = true;

    return n;
}

void C3dMarkers::User3dMarkerDelete(Int32 n)
{
    if (n < 0 || n >= 5)
        return;

    ms_user3dMarkers[n].bActive = false;
}

void C3dMarkers::User3dMarkerDeleteAll()
{
    for (Int32 i = 0; i < 5; i++)
        ms_user3dMarkers[i].bActive = false;
}

void C3dMarkers::User3dMarkersDraw()
{
    float fSize;

    bool bRenderStatesWereChanged = false;

    for (Int32 i = 0; i < 5; i++)
    {
        if (ms_user3dMarkers[i].bActive)
        {
            if (!bRenderStatesWereChanged)
            {
                RwRenderStateGet(rwRENDERSTATECULLMODE, &CPostEffects::ms_imf.cullMode);
                RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &CPostEffects::ms_imf.bZTest);
                RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &CPostEffects::ms_imf.bZWrite);

                RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);

                bRenderStatesWereChanged = true;
            }

            RpClump *pClump = m_pRpClumpArray[5];

            RwV3d pos = ms_user3dMarkers[i].pos;
            RwFrame *pFrame = RpClumpGetFrame(pClump);

            pos.z += CMaths::Sin(m_angleDiamond * PI / 180.0f) * 0.25f;

            RwFrameSetIdentity(pFrame);
            RwFrameTranslate(pFrame, &pos, rwCOMBINEREPLACE);

            m_user3dMarkerColor.red = ms_user3dMarkers[i].r;
            m_user3dMarkerColor.green = ms_user3dMarkers[i].g;
            m_user3dMarkerColor.blue = ms_user3dMarkers[i].b;
            m_user3dMarkerColor.alpha = 255;

            RpClumpForAllAtomics(pClump, User3dMarkerAtomicCB, NULL);

            RpClumpRender(pClump);
        }
    }

    if (bRenderStatesWereChanged)
    {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)CPostEffects::ms_imf.cullMode);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)CPostEffects::ms_imf.bZTest);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)CPostEffects::ms_imf.bZWrite);
    }
}

RpAtomic *C3dMarkers::User3dMarkerAtomicCB(RpAtomic *pAtomic, void *pData)
{
    RpGeometry *pGeometry = RpAtomicGetGeometry(pAtomic);

    RpMaterial *pMaterial = RpGeometryGetMaterial(pGeometry, 0);

    RpMaterialSetColor(pMaterial, &m_user3dMarkerColor);

    return NULL;
}

C3dMarkers::directionArrows C3dMarkers::ms_directionArrows[5];

void C3dMarkers::DirectionArrowsInit()
{
    for (Int32 i = 0; i < 5; i++)
        ms_directionArrows[i].bActive = false;
}

Int32 C3dMarkers::DirectionArrowFindFirstFreeSlot()
{
    for (Int32 i = 0; i < 5; i++)
    {
        if (!ms_directionArrows[i].bActive)
            return i;
    }
    return -1;
}

void C3dMarkers::DirectionArrowSet(CVector pos, float fSize, Int32 r, Int32 g, Int32 b, Int32 a, float normalX,
                                   float normalY, float normalZ)
{
    Int32 n = DirectionArrowFindFirstFreeSlot();
    if (n == -1)
        return;

    ms_directionArrows[n].pos = pos;

    ms_directionArrows[n].pos.z = pos.z + 3.0f;

    ms_directionArrows[n].fSize = fSize;

    ms_directionArrows[n].normal.x = normalX;
    ms_directionArrows[n].normal.y = normalY;
    ms_directionArrows[n].normal.z = normalZ;

    ms_directionArrows[n].r = r;
    ms_directionArrows[n].g = g;
    ms_directionArrows[n].b = b;
    ms_directionArrows[n].a = a;

    ms_directionArrows[n].bActive = true;
}

void C3dMarkers::DirectionArrowsDraw()
{
    bool bRenderStatesWereChanged = false;

    for (Int32 i = 0; i < 5; i++)
    {
        if (ms_directionArrows[i].bActive)
        {
            if (!bRenderStatesWereChanged)
            {
                RwRenderStateGet(rwRENDERSTATECULLMODE, &CPostEffects::ms_imf.cullMode);
                RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &CPostEffects::ms_imf.bZTest);
                RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &CPostEffects::ms_imf.bZWrite);
                RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &CPostEffects::ms_imf.bVertexAlpha);

                RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
                RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);

                bRenderStatesWereChanged = true;
            }

            RpClump *pClump = m_pRpClumpArray[5];

            RwV3d pos = ms_directionArrows[i].pos;
            RwFrame *pFrame = RpClumpGetFrame(pClump);

            RwFrameSetIdentity(pFrame);
            RwFrameTranslate(pFrame, &pos, rwCOMBINEREPLACE);

            CVector norm = ms_directionArrows[i].normal;

            CMatrix m_mat(RwFrameGetMatrix(pFrame), false);
            m_mat.UpdateRW();

            CMatrix matrix;
            matrix.Attach(m_mat.m_pRwMat, false);

            CMatrix aMat;
            aMat.SetUnity();

            if (!(norm.x == 0.0f && norm.y == 0.0f && norm.z == 1.0f))
            {
                CVector vec, vec2, z_vec;
                z_vec.x = 0.0f;
                z_vec.y = 0.0f;
                z_vec.z = 1.0f;
                vec = CrossProduct(z_vec, norm);
                vec.Normalise();
                vec2 = CrossProduct(norm, vec);
                vec2.Normalise();

                aMat.xx = vec.x;
                aMat.xy = vec2.x;
                aMat.xz = norm.x;

                aMat.yx = vec.y;
                aMat.yy = vec2.y;
                aMat.yz = norm.y;

                aMat.zx = vec.z;
                aMat.zy = vec2.z;
                aMat.zz = norm.z;
            }

            matrix *= aMat;

            matrix.Scale(ms_directionArrows[i].fSize);

            matrix.UpdateRW();

            RwFrameUpdateObjects(pFrame);

            m_user3dMarkerColor.red = 0;
            m_user3dMarkerColor.green = 0;
            m_user3dMarkerColor.blue = 0;
            m_user3dMarkerColor.alpha = 255;

            RpClumpForAllAtomics(pClump, User3dMarkerAtomicCB, NULL);

            RpClumpRender(pClump);

            RwV3d scale;
            matrix.Scale(0.8f);

            matrix.UpdateRW();
            RwFrameUpdateObjects(pFrame);

            m_user3dMarkerColor.red = ms_directionArrows[i].r;
            m_user3dMarkerColor.green = ms_directionArrows[i].g;
            m_user3dMarkerColor.blue = ms_directionArrows[i].b;
            m_user3dMarkerColor.alpha = ms_directionArrows[i].a;

            RpClumpForAllAtomics(pClump, User3dMarkerAtomicCB, NULL);

            RpClumpRender(pClump);

            ms_directionArrows[i].bActive = false;
        }
    }

    if (bRenderStatesWereChanged)
    {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)CPostEffects::ms_imf.cullMode);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)CPostEffects::ms_imf.bZTest);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)CPostEffects::ms_imf.bZWrite);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)CPostEffects::ms_imf.bVertexAlpha);
    }
}

static RwImVertexIndex StreakIndexList[12];
static RwIm3DVertex StreakVertices[4];

void CSpecialFX::Init()
{
    CBulletTraces::Init();

    C3dMarkers::User3dMarkerDeleteAll();
    C3dMarkers::DirectionArrowsInit();

    StreakIndexList[0] = 0;
    StreakIndexList[1] = 1;
    StreakIndexList[2] = 2;
    StreakIndexList[3] = 1;
    StreakIndexList[4] = 3;
    StreakIndexList[5] = 2;
    StreakIndexList[6] = 0;
    StreakIndexList[7] = 2;
    StreakIndexList[8] = 1;
    StreakIndexList[9] = 1;
    StreakIndexList[10] = 2;
    StreakIndexList[11] = 3;

    RwIm3DVertexSetU(&StreakVertices[0], 0.0f);
    RwIm3DVertexSetV(&StreakVertices[0], 0.0f);
    RwIm3DVertexSetU(&StreakVertices[1], 1.0f);
    RwIm3DVertexSetV(&StreakVertices[1], 0.0f);
    RwIm3DVertexSetU(&StreakVertices[2], 0.0f);
    RwIm3DVertexSetV(&StreakVertices[2], 0.0f);
    RwIm3DVertexSetU(&StreakVertices[3], 1.0f);
    RwIm3DVertexSetV(&StreakVertices[3], 0.0f);

    CMotionBlurStreaks::Init();
    CBrightLights::Init();
    CShinyTexts::Init();

    C3dMarkers::Init();
    CCheckpoints::Init();

    bVideoCam = false;
    bLiftCam = false;
    SnapShotFrames = 0;
    bSnapShotActive = false;

    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), NULL);

    if (gpFinishFlagTex == NULL)
    {
        gpFinishFlagTex = RwTextureRead("finishFlag", NULL);
    }
    CTxdStore::PopCurrentTxd();

    CMirrors::Init();
}

void CSpecialFX::Shutdown()
{
    C3dMarkers::Shutdown();

    if (gpFinishFlagTex)
    {
        RwTextureDestroy(gpFinishFlagTex);
        gpFinishFlagTex = NULL;
    }

    CMirrors::ShutDown();
}

void CSpecialFX::AddWeaponStreak(int32 nWeaponType)
{
    static CMatrix MatLTM;

    if (FindPlayerPed(-1) && FindPlayerPed(-1)->m_pWeaponClump)
    {
        RpClump *pWeaponClump = FindPlayerPed(-1)->m_pWeaponClump;

        switch (nWeaponType)
        {
        case WEAPONTYPE_BASEBALLBAT:
        {
            MatLTM = CMatrix(RwFrameGetLTM(RpClumpGetFrame(pWeaponClump)), false);

            CVector TempVec1 = MatLTM * CVector(0.02f, 0.05f, 0.07f);
            CVector TempVec2 = MatLTM * CVector(0.246f, 0.0325f, 0.796f);
            CMotionBlurStreaks::RegisterStreak((u_native)pWeaponClump, 100, 100, 100, 255, TempVec1, TempVec2);
            break;
        }
        case WEAPONTYPE_GOLFCLUB:
        {
            MatLTM = CMatrix(RwFrameGetLTM(RpClumpGetFrame(pWeaponClump)), false);

            CVector TempVec1 = MatLTM * CVector(0.02f, 0.05f, 0.07f);
            CVector TempVec2 = MatLTM * CVector(-0.054f, 0.0325f, 0.796f);
            CMotionBlurStreaks::RegisterStreak((u_native)pWeaponClump, 100, 100, 100, 255, TempVec1, TempVec2);
            break;
        }
        case WEAPONTYPE_KATANA:
        {
            MatLTM = CMatrix(RwFrameGetLTM(RpClumpGetFrame(pWeaponClump)), false);

            CVector TempVec1 = MatLTM * CVector(0.02f, 0.05f, 0.07f);
            CVector TempVec2 = MatLTM * CVector(0.096f, -0.0175f, 1.096f);
            CMotionBlurStreaks::RegisterStreak((u_native)pWeaponClump, 100, 100, 100, 255, TempVec1, TempVec2);
            break;
        }
        }
    }
}

void CSpecialFX::Update()
{
    CMotionBlurStreaks::Update();
    CBulletTraces::Update();
    CCheckpoints::Update();
    C3dMarkers::Update();
}

void CSpecialFX::Render()
{
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    CMotionBlurStreaks::Render();

    // the Visuals setting: unconfirmed which value 3 is
    if (MobileSettings::Get(MS_Visuals) == 3)
        CBulletTraces::Render();

    CShinyTexts::Render();

    C3dMarkers::Render();

    CCheckpoints::Render();
}

void CBulletTraces::Init()
{
    for (Int32 i = 0; i < 16; i++)
        aTraces[i].bIsUsed = false;
}

void CBulletTraces::Update()
{
    for (Int32 i = 0; i < 16; i++)
    {
        if (aTraces[i].bIsUsed)
            aTraces[i].Update();
    }
}

void CBulletTrace::Update()
{
    UInt32 Age = CTimer::m_snTimeInMilliseconds - TimeCreated;

    if (Age >= LifeTime)
    {
        bIsUsed = false;
    }
}

void CMotionBlurStreaks::Init()
{
    for (Int32 i = 0; i < 4; i++)
        aStreaks[i].ID = 0;
}

void CMotionBlurStreaks::Update()
{
    Int32 i;

    for (i = 0; i < 4; i++)
    {
        if (aStreaks[i].ID)
            aStreaks[i].Update();
    }
}

void CMotionBlurStreaks::Render()
{
    Int32 i;
    bool bModeSetAllready = false;

    for (i = 0; i < 4; i++)
    {
        if (aStreaks[i].ID)
        {
            if (!bModeSetAllready)
            {
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
                RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)TRUE);
                RwRenderStateSet(rwRENDERSTATEFOGCOLOR,
                                 (void *)RWRGBALONG(CTimeCycle::m_CurrentColours.m_nSkyBottomRed,
                                                    CTimeCycle::m_CurrentColours.m_nSkyBottomGreen,
                                                    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue, 255));
                RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

                bModeSetAllready = true;
            }

            aStreaks[i].Render();
        }
    }

    if (bModeSetAllready)
    {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    }
}

void CMotionBlurStreaks::RegisterStreak(u_native ID, UInt8 R, UInt8 G, UInt8 B, UInt8 A, CVector FirstPoint,
                                        CVector SecondPoint)
{
    Int32 i, C;

    for (C = 0; C < 4; C++)
    {
        if (aStreaks[C].ID == ID)
        {
            aStreaks[C].R = R;
            aStreaks[C].G = G;
            aStreaks[C].B = B;
            aStreaks[C].A = A;
            aStreaks[C].FirstPoints[0] = FirstPoint;
            aStreaks[C].SecondPoints[0] = SecondPoint;
            aStreaks[C].bThisOneUsed[0] = true;
            return;
        }
    }

    C = 0;
    while (C < 4 && aStreaks[C].ID != 0)
        C++;

    if (C < 4)
    {
        aStreaks[C].ID = ID;
        aStreaks[C].R = R;
        aStreaks[C].G = G;
        aStreaks[C].B = B;
        aStreaks[C].A = A;
        aStreaks[C].FirstPoints[0] = FirstPoint;
        aStreaks[C].SecondPoints[0] = SecondPoint;
        aStreaks[C].bThisOneUsed[0] = true;
        for (i = 1; i < 3; i++)
            aStreaks[C].bThisOneUsed[i] = false;
    }
}

void CRegisteredMotionBlurStreak::Update()
{
    Int32 i;
    bool bAnyThingUsed = false;

    for (i = 2; i > 0; i--)
    {
        FirstPoints[i] = FirstPoints[i - 1];
        SecondPoints[i] = SecondPoints[i - 1];
        bThisOneUsed[i] = bThisOneUsed[i - 1];
        if (bThisOneUsed[i])
            bAnyThingUsed = true;
    }
    bThisOneUsed[0] = false;

    if (!bAnyThingUsed)
    {
        ID = 0;
    }
}

void CRegisteredMotionBlurStreak::Render()
{
    Int32 i, Intensity, IntensityNext;

    for (i = 0; i < 2; i++)
    {
        if (bThisOneUsed[i] && bThisOneUsed[i + 1])
        {
            Intensity = A * ((3 - i) * 85 / 3) / 255.0f;
            IntensityNext = A * ((2 - i) * 85 / 3) / 255.0f;
            RwIm3DVertexSetRGBA(&StreakVertices[0], R, G, B, Intensity);
            RwIm3DVertexSetRGBA(&StreakVertices[1], R, G, B, Intensity);
            RwIm3DVertexSetRGBA(&StreakVertices[2], R, G, B, IntensityNext);
            RwIm3DVertexSetRGBA(&StreakVertices[3], R, G, B, IntensityNext);
            RwIm3DVertexSetPos(&StreakVertices[0], FirstPoints[i].x, FirstPoints[i].y, FirstPoints[i].z);
            RwIm3DVertexSetPos(&StreakVertices[1], SecondPoints[i].x, SecondPoints[i].y, SecondPoints[i].z);
            RwIm3DVertexSetPos(&StreakVertices[2], FirstPoints[i + 1].x, FirstPoints[i + 1].y, FirstPoints[i + 1].z);
            RwIm3DVertexSetPos(&StreakVertices[3], SecondPoints[i + 1].x, SecondPoints[i + 1].y, SecondPoints[i + 1].z);

            LittleTest();
            if (RwIm3DTransform(StreakVertices, 4, NULL, rwIM3D_VERTEXUV))
            {
                RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, StreakIndexList, 12);
                RwIm3DEnd();
            }
        }
    }
}

void CBrightLights::Init()
{
    NumBrightLights = 0;
}

void CBrightLights::RenderOutGeometryBuffer()
{
    if (TempBufferIndicesStored)
    {
        LittleTest();
        if (RwIm3DTransform(TempVertexBuffer.m_3d, TempBufferVerticesStored, NULL, rwIM3D_VERTEXUV))
        {
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
            RwIm3DEnd();
        }

        TempBufferIndicesStored = TempBufferVerticesStored = 0;
    }
}

void CBrightLights::RegisterOne(CVector Coors, CVector Up, CVector Side, CVector Front, UInt8 Type, UInt8 Red,
                                UInt8 Green, UInt8 Blue)
{
    if (Type == 0)
        return;

    if (NumBrightLights >= 32)
        return;

    aBrightLights[NumBrightLights].DistToCam = (Coors - TheCamera.GetPosition()).Magnitude();

    aBrightLights[NumBrightLights].DistToCam /= TheCamera.LODDistMultiplier;

    if (aBrightLights[NumBrightLights].DistToCam > 60.0f)
        return;

    aBrightLights[NumBrightLights].Coors = Coors;
    aBrightLights[NumBrightLights].Up = Up;
    aBrightLights[NumBrightLights].Side = Side;
    aBrightLights[NumBrightLights].Front = Front;
    aBrightLights[NumBrightLights].Type = Type;
    aBrightLights[NumBrightLights].Red = Red;
    aBrightLights[NumBrightLights].Green = Green;
    aBrightLights[NumBrightLights].Blue = Blue;
    NumBrightLights++;
}

void CShinyTexts::Init()
{
    NumShinyTexts = 0;
}

void CShinyTexts::RenderOutGeometryBuffer()
{
    if (TempBufferIndicesStored)
    {
        LittleTest();
        if (RwIm3DTransform(TempVertexBuffer.m_3d, TempBufferVerticesStored, NULL, rwIM3D_VERTEXUV))
        {
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
            RwIm3DEnd();
        }

        TempBufferIndicesStored = TempBufferVerticesStored = 0;
    }
}

void CShinyTexts::RegisterOne(CVector Coors1, CVector Coors2, CVector Coors3, CVector Coors4, float Tex1U, float Tex1V,
                              float Tex2U, float Tex2V, float Tex3U, float Tex3V, float Tex4U, float Tex4V, UInt8 Type,
                              UInt8 Red, UInt8 Green, UInt8 Blue, float Range)
{
    float Multiplier;

    if (NumShinyTexts >= 32)
        return;

    aShinyTexts[NumShinyTexts].DistToCam = (Coors1 - TheCamera.GetPosition()).Magnitude();

    if (aShinyTexts[NumShinyTexts].DistToCam > Range)
        return;

    aShinyTexts[NumShinyTexts].Coors1 = Coors1;
    aShinyTexts[NumShinyTexts].Coors2 = Coors2;
    aShinyTexts[NumShinyTexts].Coors3 = Coors3;
    aShinyTexts[NumShinyTexts].Coors4 = Coors4;
    aShinyTexts[NumShinyTexts].Tex1U = Tex1U;
    aShinyTexts[NumShinyTexts].Tex1V = Tex1V;
    aShinyTexts[NumShinyTexts].Tex2U = Tex2U;
    aShinyTexts[NumShinyTexts].Tex2V = Tex2V;
    aShinyTexts[NumShinyTexts].Tex3U = Tex3U;
    aShinyTexts[NumShinyTexts].Tex3V = Tex3V;
    aShinyTexts[NumShinyTexts].Tex4U = Tex4U;
    aShinyTexts[NumShinyTexts].Tex4V = Tex4V;
    aShinyTexts[NumShinyTexts].Type = Type;
    aShinyTexts[NumShinyTexts].Red = Red;
    aShinyTexts[NumShinyTexts].Green = Green;
    aShinyTexts[NumShinyTexts].Blue = Blue;
    if (aShinyTexts[NumShinyTexts].DistToCam > Range * 0.5f)
    {
        Multiplier = 1.0f - (aShinyTexts[NumShinyTexts].DistToCam - Range * 0.5f) / (Range * 0.5f);
        aShinyTexts[NumShinyTexts].Red = Multiplier * Red;
        aShinyTexts[NumShinyTexts].Green = Multiplier * Green;
        aShinyTexts[NumShinyTexts].Blue = Multiplier * Blue;
    }

    NumShinyTexts++;
}

RpAtomic *MarkerAtomicCB(RpAtomic *pAtomic, void *pData)
{
    *(RpAtomic **)pData = pAtomic;
    return pAtomic;
}

bool8 C3dMarker::AddMarker(u_native nIdentifier, uint16 nType, float fSize, uint8 setr, uint8 setg, uint8 setb,
                           uint8 seta, uint16 nPeriod, float fPulseFrac, int16 nRotRate)
{
    m_nIdentifier = nIdentifier;

    m_mat.SetUnity();

    RpAtomic *pLoadedAtomic = NULL;
    if (nType == 2)
        RpClumpForAllAtomics(C3dMarkers::m_pRpClumpArray[1], MarkerAtomicCB, &pLoadedAtomic);
    else if (nType == 3)
        RpClumpForAllAtomics(C3dMarkers::m_pRpClumpArray[0], MarkerAtomicCB, &pLoadedAtomic);
    else
        RpClumpForAllAtomics(C3dMarkers::m_pRpClumpArray[nType], MarkerAtomicCB, &pLoadedAtomic);

    RpAtomic *pCurrentAtomic = RpAtomicClone(pLoadedAtomic);
    RwFrame *pFrame = RwFrameCreate();

    RpAtomicSetFrame(pCurrentAtomic, pFrame);
    CVisibilityPlugins::SetAtomicRenderCallback(pCurrentAtomic, NULL);

    RpGeometry *pGeom = RpAtomicGetGeometry(pCurrentAtomic);

    RpGeometrySetFlags(pGeom, RpGeometryGetFlags(pGeom) | rpGEOMETRYMODULATEMATERIALCOLOR);

    m_pRwObject = (RwObject *)pCurrentAtomic;
    m_mat.Attach(RwFrameGetMatrix(RpAtomicGetFrame(pCurrentAtomic)), false);
    m_pMaterial = RpGeometryGetMaterial(pGeom, 0);

    m_fSize = m_fStdSize = fSize;
    rwColour.red = setr;
    rwColour.green = setg;
    rwColour.blue = setb;
    rwColour.alpha = seta;
    m_nPulsePeriod = nPeriod;
    m_fPulseFraction = fPulseFrac;
    m_nRotateRate = nRotRate;
    m_nStartTime = CTimer::GetTimeInMilliseconds();
    m_nType = nType;
    m_roofHeight = 65535.0f;
    m_lastPosition = CVector(0.0f, 0.0f, 0.0f);
    m_OnScreenTestTime = CTimer::GetTimeInMilliseconds();

    return m_pRwObject != NULL;
}

void C3dMarker::DeleteMarkerObject()
{
    m_nStartTime = 0;
    m_bIsUsed = false;
    m_bIsActive = false;
    m_nIdentifier = 0;
    m_nType = 257;

    RwFrame *pFrame = RpAtomicGetFrame((RpAtomic *)m_pRwObject);
    RpAtomicDestroy((RpAtomic *)m_pRwObject);
    RwFrameDestroy(pFrame);
    m_pRwObject = NULL;
}

void C3dMarker::Render()
{
    if (m_pRwObject == NULL)
        return;

    if (m_nType == 1)
    {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    }
    else
    {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
    }

    m_mat.UpdateRW();

    CMatrix matrix;
    matrix.Attach(m_mat.m_pRwMat, false);

    if (m_nType == 3 || m_nType == 4)
    {
        CMatrix aMat;
        aMat.SetUnity();

        if (!(m_normal.x == 0.0f && m_normal.y == 0.0f && m_normal.z == 1.0f))
        {
            CVector vec, vec2, z_vec;
            z_vec.x = 0.0f;
            z_vec.y = 0.0f;
            z_vec.z = 1.0f;
            vec = CrossProduct(z_vec, m_normal);
            vec.Normalise();
            vec2 = CrossProduct(m_normal, vec);
            vec2.Normalise();

            aMat.xx = vec.x;
            aMat.xy = vec2.x;
            aMat.xz = m_normal.x;

            aMat.yx = vec.y;
            aMat.yy = vec2.y;
            aMat.yz = m_normal.y;

            aMat.zx = vec.z;
            aMat.zy = vec2.z;
            aMat.zz = m_normal.z;
        }

        matrix *= aMat;
    }

    matrix.Scale(m_fSize);
    if (m_nType == 2)
        matrix.Scale(1.0f, 1.0f, 20.0f);

    matrix.UpdateRW();
    RwFrameUpdateObjects(RpAtomicGetFrame((RpAtomic *)m_pRwObject));

    if (m_nType == 0 || m_nType == 5 || m_nType == 6)
    {
        rwColour.alpha = 255;
    }

    emu_EnableAlphaModulate(rwColour.alpha / 255.0f);

    RpMaterialSetColor(m_pMaterial, &rwColour);

    SetBrightMarkerColours(m_fBrightness);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);

    if (m_nType == 3)
    {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    }

    RpAtomicRender((RpAtomic *)m_pRwObject);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);

    emu_DisableAlphaModulate();

    ReSetAmbientAndDirectionalColours();
}

void C3dMarker::UpdateZCoordinate(CVector vecTempPlayerPos, float fSize)
{
    if (IsZCoordinateUpToDate())
        return;

    if ((vecTempPlayerPos.x - m_mat.tx) * (vecTempPlayerPos.x - m_mat.tx) +
                (vecTempPlayerPos.y - m_mat.ty) * (vecTempPlayerPos.y - m_mat.ty) <
            10000.0f &&
        CColStore::HasCollisionLoaded(m_mat.GetTranslate(), 0) == true)
    {
        bool bFoundGround;
        float GroundZ = CWorld::FindGroundZFor3DCoord(m_mat.tx, m_mat.ty, m_mat.tz + 1.0f, &bFoundGround, NULL);

        if (bFoundGround)
            m_mat.tz = GroundZ + fSize * -0.05f;

        m_LastMapReadX = m_mat.tx;
        m_LastMapReadY = m_mat.ty;
    }
}

void C3dMarker::SetZCoordinateIfNotUpToDate(float NewZ)
{
    if (!IsZCoordinateUpToDate())
    {
        m_mat.tz = NewZ;
    }
}

bool C3dMarker::IsZCoordinateUpToDate()
{
    if (m_LastMapReadX == (Int16)m_mat.tx && m_LastMapReadY == (Int16)m_mat.ty)
        return true;
    return false;
}

void C3dMarkers::Init()
{
    for (int32 i = 0; i < 32; i++)
    {
        m_aMarkerArray[i].m_pRwObject = NULL;
        m_aMarkerArray[i].m_nType = 257;
        m_aMarkerArray[i].m_bIsUsed = false;
        m_aMarkerArray[i].m_bIsActive = false;
        m_aMarkerArray[i].m_nIdentifier = 0;
        m_aMarkerArray[i].rwColour.red = 255;
        m_aMarkerArray[i].rwColour.green = 255;
        m_aMarkerArray[i].rwColour.blue = 255;
        m_aMarkerArray[i].rwColour.alpha = 255;
        m_aMarkerArray[i].m_nPulsePeriod = 1024;
        m_aMarkerArray[i].m_nRotateRate = 5;
        m_aMarkerArray[i].m_nStartTime = 0;
        m_aMarkerArray[i].m_fPulseFraction = 0.25f;
        m_aMarkerArray[i].m_fStdSize = 1.0f;
        m_aMarkerArray[i].m_fSize = 1.0f;
        m_aMarkerArray[i].m_fBrightness = 1.0f;
        m_aMarkerArray[i].m_fCameraRange = 0.0f;
        m_aMarkerArray[i].m_normal.x = 0.0f;
        m_aMarkerArray[i].m_normal.y = 0.0f;
        m_aMarkerArray[i].m_normal.z = 1.0f;
        m_aMarkerArray[i].m_LastMapReadX = 30000;
        m_aMarkerArray[i].m_roofHeight = 65535.0f;
        m_aMarkerArray[i].m_lastPosition = CVector(0.0f, 0.0f, 0.0f);
    }

    for (int32 i = 0; i < 7; i++)
        m_pRpClumpArray[i] = NULL;

    NumActiveMarkers = 0;

    m_angleDiamond = 0.0f;

    int32 txdSlot = CTxdStore::FindTxdSlot("particle");

    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(txdSlot, NULL);

    CFileMgr::ChangeDir("\\");

    m_pRpClumpArray[1] = LoadMarker("cylinder");

    m_pRpClumpArray[4] = LoadMarker("hoop");

    // FAKEMATCH (#587): the line table puts the store to [0] (line 2969) after the one to [5] and [6] (line 2967); only
    // this order stores [0] first, as the original does
    m_pRpClumpArray[0] = LoadMarker("diamond_3");

    m_pRpClumpArray[5] = m_pRpClumpArray[6] = m_pRpClumpArray[0];

    CTxdStore::PopCurrentTxd();
}

RpAtomic *RemoveRefsCB(RpAtomic *pAtomic, void *data)
{
    CVisibilityPlugins::GetModelInfo(pAtomic)->RemoveRef();
    return pAtomic;
}

void RemoveRefsForAtomic(RpClump *pClump)
{
    RpClumpForAllAtomics(pClump, RemoveRefsCB, NULL);
}

void C3dMarkers::Shutdown()
{
    for (int32 i = 0; i < 32; i++)
    {
        if (m_aMarkerArray[i].m_pRwObject)
            m_aMarkerArray[i].DeleteMarkerObject();
    }

    for (int32 i = 0; i < 7; i++)
    {
        if (m_pRpClumpArray[i])
        {
            RemoveRefsForAtomic(m_pRpClumpArray[i]);

            RpClumpDestroy(m_pRpClumpArray[i]);

            for (int32 j = 0; j < 7; j++)
            {
                if (j != i && m_pRpClumpArray[j] == m_pRpClumpArray[i])
                    m_pRpClumpArray[j] = NULL;
            }

            m_pRpClumpArray[i] = NULL;
        }
    }
}

void C3dMarkers::Update()
{
    m_angleDiamond += 5.0f * CTimer::GetTimeStep();

    for (int32 i = 0; i < 32; i++)
    {
        if (m_aMarkerArray[i].m_bIsUsed)
        {
            m_aMarkerArray[i].m_mat.UpdateRW();
            RwFrameUpdateObjects((RwFrame *)rwObjectGetParent(m_aMarkerArray[i].m_pRwObject));
            m_aMarkerArray[i].m_bIsActive = true;
        }
    }
}

RpClump *C3dMarkers::LoadMarker(const char *name)
{
    int32 index;

    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(name, &index);
    CStreaming::RequestModel(index, STREAMING_GAME_REQUIRED);
    CStreaming::LoadAllRequestedModels(false);

    RpAtomic *pAtomic = (RpAtomic *)pModelInfo->CreateInstance();
    pModelInfo->AddRef();

    RpClump *pClump = RpClumpCreate();

    RwFrame *pFrame = RpAtomicGetFrame(pAtomic);

    RwFrameSetIdentity(pFrame);

    RpClumpAddAtomic(pClump, pAtomic);
    RpClumpSetFrame(pClump, pFrame);

    return pClump;
}

void C3dMarkers::ForceRender(bool8 value)
{
    IgnoreRenderLimit = value;
}

void C3dMarkers::PlaceMarkerCone(u_native nIdentifier, CVector &vecPosition, float fSize, uint8 r, uint8 g, uint8 b,
                                 uint8 a, uint16 nPeriod, float fPulseFrac, int16 nRotRate, bool8 useCollision)
{
    float minMarkerDistance = 1.6f;

    float distMarker = (vecPosition - TheCamera.GetPosition()).Magnitude();
    if (distMarker < minMarkerDistance)
        return;

    a = m_colDiamond.alpha;

    if (useCollision)
    {
        PlaceMarker(nIdentifier, 5, vecPosition, fSize, r, g, b, a, nPeriod, fPulseFrac, 0, 0.0f, 0.0f, 0.0f, false);
    }
    else
    {
        PlaceMarker(nIdentifier, 6, vecPosition, fSize, r, g, b, a, nPeriod, fPulseFrac, 0, 0.0f, 0.0f, 0.0f, false);
    }
}

C3dMarker *C3dMarkers::PlaceMarkerSet(u_native nIdentifier, uint16 nType, CVector &vecPosition, float fSize, uint8 r,
                                      uint8 g, uint8 b, uint8 a, uint16 nPeriod, float fPulseFrac, int16 nRotRate)
{
    a = a / 3.0f;

    C3dMarker *pMarker = PlaceMarker(nIdentifier, nType, vecPosition, fSize, r, g, b, a, nPeriod, fPulseFrac, 1, 0.0f,
                                     0.0f, 0.0f, false);

    return pMarker;
}

void CCheckpoints::Init()
{
    for (int32 i = 0; i < 32; i++)
    {
        m_aCheckPtArray[i].m_nType = 257;
        m_aCheckPtArray[i].m_bIsUsed = false;
        m_aCheckPtArray[i].m_nIdentifier = 0;
        m_aCheckPtArray[i].rwColour.red = 255;
        m_aCheckPtArray[i].rwColour.green = 255;
        m_aCheckPtArray[i].rwColour.blue = 255;
        m_aCheckPtArray[i].rwColour.alpha = 255;
        m_aCheckPtArray[i].m_nPulsePeriod = 1024;
        m_aCheckPtArray[i].m_nRotateRate = 5;
        m_aCheckPtArray[i].m_pos = CVector(0.0f, 0.0f, 0.0f);
        m_aCheckPtArray[i].m_pointDir = CVector(0.0f, 0.0f, 0.0f);
        m_aCheckPtArray[i].m_fPulseFraction = 0.25f;
        m_aCheckPtArray[i].m_fSize = 1.0f;
        m_aCheckPtArray[i].m_fCameraRange = 0.0f;
        m_aCheckPtArray[i].m_multiSize = 0.0f;
        m_aCheckPtArray[i].m_rotFlag = true;
    }

    NumActiveCPts = 0;
}

void CCheckpoints::Shutdown()
{
}

void CCheckpoints::UpdatePos(uint32 nIdentifier, CVector &newPos)
{
    for (int32 i = 0; i < 32; i++)
    {
        if (m_aCheckPtArray[i].m_nIdentifier == nIdentifier)
        {
            m_aCheckPtArray[i].m_pos.x = newPos.x;
            m_aCheckPtArray[i].m_pos.y = newPos.y;
            switch (m_aCheckPtArray[i].m_nType)
            {
            case 7:
                m_aCheckPtArray[i].m_pos.z = newPos.z + m_aCheckPtArray[i].m_multiSize;
                break;
            case 8:
                break;
            default:
                m_aCheckPtArray[i].m_pos.z = newPos.z;
                break;
            }
            return;
        }
    }
}

void CCheckpoints::SetHeading(uint32 nIdentifier, float fHeading)
{
    for (int32 i = 0; i < 32; i++)
    {
        if (m_aCheckPtArray[i].m_nIdentifier == nIdentifier)
        {
            CVector *pVec = &m_aCheckPtArray[i].m_pointDir;
            float fZTimesA;

            pVec->x = cos(fHeading * PI / 180.0f);
            pVec->y = sin(fHeading * PI / 180.0f);
            pVec->Normalise();

            return;
        }
    }
}

void CCheckpoints::Render()
{
    for (int32 i = 0; i < 32; i++)
    {
        if (m_aCheckPtArray[i].m_bIsUsed)
        {
            m_aCheckPtArray[i].Render();
        }
    }

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
}

CCheckpoint *CCheckpoints::PlaceMarker(uint32 nIdentifier, uint16 nType, CVector &vecPosition, CVector &pointDir,
                                       float fSize, uint8 r, uint8 g, uint8 b, uint8 a, uint16 nPeriod,
                                       float fPulseFrac, int16 nRotRate)
{
    const CVector &vecTempPlayerPos = FindPlayerCentreOfWorld(0);
    CCheckpoint *pCP = NULL;
    float dist;
    int32 i;

    float fCamRange = CMaths::Sqrt((vecPosition.x - vecTempPlayerPos.x) * (vecPosition.x - vecTempPlayerPos.x) +
                                   (vecPosition.y - vecTempPlayerPos.y) * (vecPosition.y - vecTempPlayerPos.y));

    for (i = 0; i < 32; i++)
    {
        if (m_aCheckPtArray[i].m_bIsUsed && m_aCheckPtArray[i].m_nIdentifier == nIdentifier)
        {
            pCP = &m_aCheckPtArray[i];

            if (nType == 3 || nType == 5 || nType == 7)
            {
                dist = CMaths::Sqrt((vecPosition.x - FindPlayerCoors(-1).x) * (vecPosition.x - FindPlayerCoors(-1).x) +
                                    (vecPosition.y - FindPlayerCoors(-1).y) * (vecPosition.y - FindPlayerCoors(-1).y));

                if (dist < 2.0f)
                {
                    if (nType == 7)
                        nType = 8;
                    else
                        nType = 6;
                }
            }
            break;
        }
    }

    if (pCP == NULL)
    {
        for (i = 0; i < 32; i++)
        {
            if (m_aCheckPtArray[i].m_nType == 257)
            {
                pCP = &m_aCheckPtArray[i];
                break;
            }
        }

        if (pCP == NULL)
        {
            for (i = 0; i < 32; i++)
            {
                if (fCamRange < m_aCheckPtArray[i].m_fCameraRange)
                {
                    if (pCP == NULL || m_aCheckPtArray[i].m_fCameraRange > pCP->m_fCameraRange)
                        pCP = &m_aCheckPtArray[i];
                }
            }

            if (pCP == NULL)
                return NULL;

            pCP->m_nType = 257;
        }
    }

    pCP->m_fCameraRange = fCamRange;
    pCP->m_fSize = fSize;
    pCP->rwColour.red = r;
    pCP->rwColour.green = g;
    pCP->rwColour.blue = b;
    pCP->rwColour.alpha = a;
    pCP->m_nRotateRate = nRotRate;
    pCP->m_pos = vecPosition;
    pCP->m_pointDir = pointDir;
    pCP->m_bIsUsed = true;
    pCP->m_nIdentifier = nIdentifier;
    pCP->m_nType = nType;
    pCP->m_nPulsePeriod = nPeriod;
    pCP->m_fPulseFraction = fPulseFrac;
    pCP->m_pointDir -= pCP->m_pos;
    pCP->m_pointDir.Normalise();

    return pCP;
}

void CCheckpoints::DeleteCP(uint32 nIdentifier, uint16 nType)
{
    for (int32 i = 0; i < 32; i++)
    {
        if (m_aCheckPtArray[i].m_bIsUsed)
        {
            if (m_aCheckPtArray[i].m_nIdentifier == nIdentifier && m_aCheckPtArray[i].m_nType == nType)
            {
                m_aCheckPtArray[i].m_bIsUsed = false;
                m_aCheckPtArray[i].m_nType = 257;
                m_aCheckPtArray[i].m_nIdentifier = 0;
            }
        }
    }
}

RwRaster *CMirrors::pBuffer;
RwRaster *CMirrors::pZBuffer;
RwRaster *CMirrors::reflBuffer[2];
float CMirrors::MirrorV;
CVector CMirrors::MirrorNormal;
Int32 CMirrors::TypeOfMirror;
UInt32 CMirrors::MirrorFlags;
bool CMirrors::bRenderingReflection;
bool CMirrors::d3dRestored;

void CMirrors::Init()
{
    TypeOfMirror = 0;
    MirrorFlags = 0;
}

void CMirrors::ShutDown()
{
    if (pBuffer)
    {
        RwRasterDestroy(pBuffer);
        pBuffer = NULL;
    }
    if (pZBuffer)
    {
        RwRasterDestroy(pZBuffer);
        pZBuffer = NULL;
    }
}

void CMirrors::BeforeMainRender()
{
    if (TypeOfMirror)
    {
        RwRaster *OldRaster = RwCameraGetRaster(Scene.camera);
        RwRaster *OldZRaster = RwCameraGetZRaster(Scene.camera);
        RwCameraSetRaster(Scene.camera, pBuffer);
        RwCameraSetZRaster(Scene.camera, pZBuffer);

        TheCamera.SetCameraUpForMirror();

        CRGBA ClearColor(0, 0, 0, 255);

        RwCameraClear(Scene.camera, &ClearColor, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);

        Scene.camera->viewWindow.y = -Scene.camera->viewWindow.y;

        if (RsCameraBeginUpdate(Scene.camera))
        {
            bRenderingReflection = true;
            DefinedState();

            RenderScene(true);

            CVisibilityPlugins::RenderWeaponPedsForPC();
            CVisibilityPlugins::ResetWeaponPedsForPC();

            bRenderingReflection = false;

            RwCameraEndUpdate(Scene.camera);

            RwCameraSetRaster(Scene.camera, OldRaster);
            RwCameraSetZRaster(Scene.camera, OldZRaster);

            TheCamera.RestoreCameraAfterMirror();
        }
    }
}

void CMirrors::RenderReflBuffer(bool hidden)
{
    if (reflBuffer[0] && MobileSettings::Get(MS_CarReflections) >= 2)
    {
        RwCamera *pCamera = RwCameraGetCurrentCamera();

        RwRaster *pRaster = RwCameraGetRaster(pCamera);
        float width = RwRasterGetWidth(pRaster);
        float height = RwRasterGetHeight(pRaster);

        float recipZ = 1.0f / RwCameraGetNearClipPlane(pCamera);

        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDZERO);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, reflBuffer[0]);

        if (hidden)
        {
            Im2DRenderQuad(width * 0.68f, height * 0.02f, width * 0.68f, height * 0.02f, RwIm2DGetNearScreenZ(), recipZ,
                           0.0f);
        }
        else
        {
            Im2DRenderQuad(width * 0.68f, height * 0.02f, width * 0.98f, height * 0.32f, RwIm2DGetNearScreenZ(), recipZ,
                           0.0f);
        }

        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    }
}

void CMirrors::CreateBuffer()
{
    if (pBuffer == NULL)
    {
        Int32 depth = RwRasterGetDepth(RwCameraGetRaster(Scene.camera));

        bool bBuffersAllocated = false;

        if (g_fx.GetFxQuality() >= FX_QUALITY_MEDIUM)
        {
            pBuffer = RwRasterCreate(1024, 512, depth, rwRASTERTYPECAMERATEXTURE);
            if (pBuffer)
            {
                pZBuffer = RwRasterCreate(1024, 512, depth, rwRASTERTYPEZBUFFER);
                if (pZBuffer)
                {
                    bBuffersAllocated = true;
                }
                else
                {
                    RwRasterDestroy(pBuffer);
                    pBuffer = NULL;
                }
            }
        }

        if (!bBuffersAllocated)
        {
            pBuffer = RwRasterCreate(512, 256, depth, rwRASTERTYPECAMERATEXTURE);
            pZBuffer = RwRasterCreate(512, 256, depth, rwRASTERTYPEZBUFFER);
        }
    }

    int needReflBuffer = 0;
    if (MobileSettings::Get(MS_CarReflections) == 2)
        needReflBuffer = 256;
    if (MobileSettings::Get(MS_CarReflections) == 3)
        needReflBuffer = 512;

    if (needReflBuffer)
    {
        if (reflBuffer[0] == NULL || RwRasterGetHeight(reflBuffer[0]) != needReflBuffer)
        {
            Int32 depth = RwRasterGetDepth(RwCameraGetRaster(Scene.camera));

            if (reflBuffer[0])
            {
                RwRasterDestroy(reflBuffer[0]);
                RwRasterDestroy(reflBuffer[1]);
            }

            reflBuffer[0] = RwRasterCreate(needReflBuffer, needReflBuffer, depth, rwRASTERTYPECAMERATEXTURE);
            reflBuffer[1] = RwRasterCreate(needReflBuffer, needReflBuffer, depth, rwRASTERTYPEZBUFFER);
        }
    }
    else if (reflBuffer[0])
    {
        RwRasterDestroy(reflBuffer[0]);
        RwRasterDestroy(reflBuffer[1]);
        reflBuffer[0] = NULL;
    }
}

void CMirrors::BuildCamMatrix(CMatrix *pCamMatrix, CVector Source, CVector Dest)
{
    pCamMatrix->SetTranslateOnly(Source);
    pCamMatrix->GetForward() = Dest - Source;
    pCamMatrix->GetForward().Normalise();
    pCamMatrix->GetUp() = CVector(0.0f, 0.0f, 1.0f);

    pCamMatrix->GetRight() = CrossProduct(pCamMatrix->GetUp(), pCamMatrix->GetForward());
    pCamMatrix->GetRight().Normalise();
    pCamMatrix->GetUp() = CrossProduct(pCamMatrix->GetForward(), pCamMatrix->GetRight());
}
