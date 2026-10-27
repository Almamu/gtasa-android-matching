// Work in progress (#73): 33 of the 41 drafted functions match (with the static initializer and all the data).
// Not drafted: Render (3656 bytes), MobileRender (3292), Radiosity (1844) and SpeedFX (1024, NEON-vectorised).
// Drafted but not matching:
// - NightVision, DarknessFilter, CCTV, Fog and UnderWaterRipple: identical except their tail call to
//   ImmediateModeRenderStatesReStore, whose offset depends on the functions in between (Render first: it places its
//   callees right after it, by first reference). They should match once Render and the rest have their sizes.
// - HeatHazeFX: 2508 bytes against 2528; register allocation in the particle loop (hpY/the random shift swap r4
//   and r11), and the mask-mode branch bumps TempBufferIndicesStored before its index stores.
// - InfraredVision: 500 bytes against 512; the original keeps the loop counter in r8 and rematerialises 255 per
//   iteration, ours keeps 255 in r8.
// - ImmediateModeFilterStuffInitialize: the original's size; register allocation differs from the Scene load on.
#include "PostEffects.h"
#include <math.h>
#include "specialfx.h"
#include "weather.h"
#include "../Core/General.h"
#include "../Maths/Maths.h"
#include "../Vehicles/WaterLevel.h"
#include "../RwStuff/handy.h"
#include "../RwStuff/setup.h"
#include "../skeleton/skeleton.h"
#include "../RwStuff/lights.h"
#include "../Pipes/CustomBuildingRenderer.h"
#include "../Peds/Ped.h"
#include "../Core/Timer.h"
#include "../Core/TimeCycle.h"
#include "../Core/player.h"
#include "clouds.h"
#include "Sprite.h"
#include "../Core/Camera.h"
#include "../Effects/fx.h"

#define SCREEN_SCALE_X(a) ((float)RsGlobal.screenWidth / 640.0f * (a))
#define SCREEN_SCALE_Y(a) ((float)RsGlobal.screenHeight / 448.0f * (a))

struct fxSpeedSettings
{
    float fSpeedThreshHold;
    int nLoops;
    int nShift;
    int nShake;
};

bool CPostEffects::m_bSeamRemover = true;
bool CPostEffects::m_bSeamRemoverSeamSearchMode;
bool CPostEffects::m_bSeamRemoverDebugMode;
Int32 CPostEffects::m_SeamRemoverMode = 1;
Int32 CPostEffects::m_SeamRemoverShiftTopLeft;
Int32 CPostEffects::m_SeamRemoverShiftBottomRight = 1;
CPostEffects::imf CPostEffects::ms_imf;
bool CPostEffects::m_bGrainEnable;
int32 CPostEffects::m_grainStrength = 64;
bool CPostEffects::m_bHilightEnable;
int32 CPostEffects::m_hilightStrength = 128;
int32 CPostEffects::m_hilightScale = 3;
int32 CPostEffects::m_hilightOffset = 2;
bool CPostEffects::m_hilightMblur;
bool CPostEffects::m_bInCutscene;
float CPostEffects::m_VisionFXDayNightBalance = 1.0f;
bool CPostEffects::m_bNightVision;
Int32 CPostEffects::m_NightVisionGrainStrength = 48;
CRGBA CPostEffects::m_NightVisionMainCol(0, 130, 0, 255);
float CPostEffects::m_fNightVisionSwitchOnFXTime = 50.0f;
float CPostEffects::m_fNightVisionSwitchOnFXCount = m_fNightVisionSwitchOnFXTime;
float CPostEffects::m_fInfraredVisionSwitchOnFXCount = m_fNightVisionSwitchOnFXTime;
bool CPostEffects::m_bInfraredVision;
Int32 CPostEffects::m_InfraredVisionGrainStrength = 64;
float CPostEffects::m_fInfraredVisionFilterRadius = 0.003f;
RwRGBAReal CPostEffects::m_fInfraredVisionHeatObjectCol = {1.0f, 0.0f, 0.0f, 1.0f};
CRGBA CPostEffects::m_InfraredVisionCol(110, 40, 60, 255);
CRGBA CPostEffects::m_InfraredVisionMainCol(100, 0, 200, 255);
bool CPostEffects::m_bHeatHazeFX;
bool CPostEffects::m_bHeatHazeMaskModeTest;
Int32 CPostEffects::m_HeatHazeFXHourOfDayStart = 10;
Int32 CPostEffects::m_HeatHazeFXHourOfDayEnd = 19;
float CPostEffects::m_fHeatHazeFXFadeSpeed = 0.05f;
float CPostEffects::m_fHeatHazeFXInsideBuildingFadeSpeed = 0.5f;
Int32 CPostEffects::m_HeatHazeFXType;
Int32 CPostEffects::m_HeatHazeFXTypeLast = -1;
Int32 CPostEffects::m_HeatHazeFXIntensity = 150;
Int32 CPostEffects::m_HeatHazeFXRandomShift;
Int32 CPostEffects::m_HeatHazeFXSpeedMin = 6;
Int32 CPostEffects::m_HeatHazeFXSpeedMax = 10;
Int32 CPostEffects::m_HeatHazeFXScanSizeX = SCREEN_SCALE_X(24.0f);
Int32 CPostEffects::m_HeatHazeFXScanSizeY = SCREEN_SCALE_Y(24.0f);
Int32 CPostEffects::m_HeatHazeFXRenderSizeX = SCREEN_SCALE_X(24.0f);
Int32 CPostEffects::m_HeatHazeFXRenderSizeY = SCREEN_SCALE_Y(24.0f);
bool CPostEffects::m_bDarknessFilter;
Int32 CPostEffects::m_DarknessFilterAlpha = m_DarknessFilterAlphaDefault;
Int32 CPostEffects::m_DarknessFilterAlphaDefault = 170;
Int32 CPostEffects::m_DarknessFilterRadiosityIntensityLimit = 45;
bool CPostEffects::m_bCCTV;
CRGBA CPostEffects::m_CCTVcol(0, 0, 0, 64);
bool CPostEffects::m_bFog;
bool CPostEffects::m_bSpeedFX = true;
bool CPostEffects::m_bSpeedFXTestMode;
Int32 CPostEffects::m_SpeedFXAlpha = 36;
bool CPostEffects::m_bSpeedFXUserFlag = true;
bool CPostEffects::m_bSpeedFXUserFlagCurrentFrame = true;
float CPostEffects::m_fSpeedFXManualSpeedCurrentFrame;
bool CPostEffects::m_bRadiosity;
bool CPostEffects::m_bRadiosityLinearFilter = true;
bool CPostEffects::m_bRadiosityStripCopyMode = true;
Int32 CPostEffects::m_RadiosityPixelsX = RsGlobal.screenWidth;
Int32 CPostEffects::m_RadiosityPixelsY = RsGlobal.screenHeight;
Int32 CPostEffects::m_RadiosityFilterPasses = 2;
Int32 CPostEffects::m_RadiosityRenderPasses = 1;
Int32 CPostEffects::m_RadiosityIntensityLimit = 220;
Int32 CPostEffects::m_RadiosityIntensity = 35;
Int32 CPostEffects::m_RadiosityFilterUCorrection = 2;
Int32 CPostEffects::m_RadiosityFilterVCorrection = 2;
bool CPostEffects::m_bRadiosityDebug;
bool CPostEffects::m_bRadiosityBypassTimeCycleIntensityLimit;
bool CPostEffects::m_bDisableAllPostEffect;
bool CPostEffects::m_bSavePhotoFromScript;
bool CPostEffects::m_bRainEnable;
bool CPostEffects::m_smokeyEnable;
int32 CPostEffects::m_smokeyStrength = 128;
int32 CPostEffects::m_smokeyDistance = 75;
bool CPostEffects::m_waterEnable;
CRGBA CPostEffects::m_waterCol(64, 64, 64, 64);
int32 CPostEffects::m_waterStrength = 64;
float CPostEffects::m_xoffset = 4.0f;
float CPostEffects::m_yoffset = 24.0f;
float CPostEffects::m_waterSpeed = 0.0015f;
float CPostEffects::m_waterFreq = 0.04f;
bool CPostEffects::m_bWaterDepthDarkness = true;
float CPostEffects::m_fWaterFullDarknessDepth = 90.0f;
float CPostEffects::m_fWaterFXStartUnderWaterness = 0.535f;
RwUInt128 *CPostEffects::m_pDmaPkt;
int32 CPostEffects::m_defScreenXPosn;
int32 CPostEffects::m_defScreenYPosn;
int32 CPostEffects::m_colourLeftUOffset = 8;
int32 CPostEffects::m_colourRightUOffset = 8;
int32 CPostEffects::m_colourTopVOffset = 8;
int32 CPostEffects::m_colourBottomVOffset = 8;
float CPostEffects::m_colour1Multiplier = 1.0f;
float CPostEffects::m_colour2Multiplier = 1.0f;
float CPostEffects::SCREEN_EXTRA_MULT_CHANGE_RATE = 0.0005f;
float CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP = 0.35f;
float CPostEffects::SCREEN_EXTRA_MULT_BASE_MULT = 1.0f;
RwRaster *CPostEffects::pRasterFrontBuffer;
bool CPostEffects::m_bColorEnable = true;

fxSpeedSettings FX_SPEED_VARS[7] = {
    {0.6f, 1, 4, 0},  {0.7f, 2, 4, 0},  {0.8f, 3, 4, 0}, {0.9f, 3, 4, 0},
    {0.93f, 4, 4, 1}, {0.96f, 4, 4, 2}, {1.0f, 5, 4, 3},
};
bool TEST_SPEEDFX_OLD_VALUES = true;

static RwIm2DVertex pe_vertex[4];
static RwImVertexIndex pe_index[6] = {0, 1, 2, 0, 2, 3};

RwRaster *CPostEffects::RasterCreatePostEffects(RwRect rect)
{
    return RwRasterCreate(rect.w, rect.h, RwCameraGetRaster(Scene.camera)->depth, rwRASTERTYPECAMERATEXTURE);
}

void CPostEffects::SetupBackBufferVertex()
{
    RwRect rect;
    RwInt32 logWidth, logHeight;

    if (pRasterFrontBuffer &&
        (RwRasterGetWidth(pRasterFrontBuffer) != 64 || RwRasterGetHeight(pRasterFrontBuffer) != 64))
    {
        RwRasterDestroy(pRasterFrontBuffer);
        pRasterFrontBuffer = NULL;
    }

    if (!pRasterFrontBuffer)
    {
        rect.x = 0;
        rect.y = 0;
        rect.w = 64;
        rect.h = 64;
        pRasterFrontBuffer = RasterCreatePostEffects(rect);
        if (!pRasterFrontBuffer)
        {
            RwRasterDestroy(pRasterFrontBuffer);
            pRasterFrontBuffer = NULL;
        }
    }

    RwReal w = 64.0f;
    RwReal h = 64.0f;
    RwReal u, v, U, V;
    u = 0.5f / w;
    v = 0.5f / h;
    U = 1.0f + 0.5f / w;
    V = 1.0f + 0.5f / h;
    RwReal zero = 0.0f;

    RwIm2DVertexSetScreenX(&pe_vertex[0], zero);
    RwIm2DVertexSetScreenY(&pe_vertex[0], zero);
    RwIm2DVertexSetScreenZ(&pe_vertex[0], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&pe_vertex[0], 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetU(&pe_vertex[0], u, 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetV(&pe_vertex[0], v, 1.0f / RwCameraGetNearClipPlane(Scene.camera));

    RwIm2DVertexSetScreenX(&pe_vertex[1], zero);
    RwIm2DVertexSetScreenY(&pe_vertex[1], h);
    RwIm2DVertexSetScreenZ(&pe_vertex[1], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&pe_vertex[1], 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetU(&pe_vertex[1], u, 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetV(&pe_vertex[1], V, 1.0f / RwCameraGetNearClipPlane(Scene.camera));

    RwIm2DVertexSetScreenX(&pe_vertex[2], w);
    RwIm2DVertexSetScreenY(&pe_vertex[2], h);
    RwIm2DVertexSetScreenZ(&pe_vertex[2], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&pe_vertex[2], 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetU(&pe_vertex[2], U, 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetV(&pe_vertex[2], V, 1.0f / RwCameraGetNearClipPlane(Scene.camera));

    RwIm2DVertexSetScreenX(&pe_vertex[3], w);
    RwIm2DVertexSetScreenY(&pe_vertex[3], zero);
    RwIm2DVertexSetScreenZ(&pe_vertex[3], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&pe_vertex[3], 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetU(&pe_vertex[3], U, 1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetV(&pe_vertex[3], v, 1.0f / RwCameraGetNearClipPlane(Scene.camera));

    if (pRasterFrontBuffer)
    {
        ImmediateModeFilterStuffInitialize();
        HeatHazeFXInit();
    }
}

void CPostEffects::Initialise()
{
    SetupBackBufferVertex();
}

void CPostEffects::Update()
{
    m_bRainEnable = CWeather::Rain > 0.0f;
    if (!pRasterFrontBuffer)
        SetupBackBufferVertex();
}

void CPostEffects::DoScreenModeDependentInitializations()
{
    ImmediateModeFilterStuffInitialize();
    HeatHazeFXInit();
}

void CPostEffects::ImmediateModeFilterStuffInitialize()
{
    RwUInt8 r, g, b, a;

    ms_imf.screenZ = RwIm2DGetNearScreenZ();
    ms_imf.recipCameraZ = 1.0f / RwCameraGetNearClipPlane(Scene.camera);
    ms_imf.uMinTri = 0.0f;
    ms_imf.uMaxTri = 2.0f;
    ms_imf.vMinTri = 0.0f;
    ms_imf.vMaxTri = 2.0f;
    ms_imf.pRasterDrawBuffer = pRasterFrontBuffer;
    ms_imf.sizeDrawBufferX = RwRasterGetWidth(ms_imf.pRasterDrawBuffer);
    ms_imf.sizeDrawBufferY = RwRasterGetHeight(ms_imf.pRasterDrawBuffer);

    RwIm2DVertexSetScreenX(&ms_imf.triangle[0], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.triangle[0], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.triangle[0], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.triangle[0], ms_imf.recipCameraZ);
    RwIm2DVertexSetU(&ms_imf.triangle[0], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.triangle[0], 0.0f, ms_imf.recipCameraZ);

    RwIm2DVertexSetScreenX(&ms_imf.triangle[1], 2.0f * ms_imf.sizeDrawBufferX);
    RwIm2DVertexSetScreenY(&ms_imf.triangle[1], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.triangle[1], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.triangle[1], ms_imf.recipCameraZ);
    RwIm2DVertexSetU(&ms_imf.triangle[1], 2.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.triangle[1], 0.0f, ms_imf.recipCameraZ);

    RwIm2DVertexSetScreenX(&ms_imf.triangle[2], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.triangle[2], 2.0f * ms_imf.sizeDrawBufferY);
    RwIm2DVertexSetScreenZ(&ms_imf.triangle[2], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.triangle[2], ms_imf.recipCameraZ);
    RwIm2DVertexSetU(&ms_imf.triangle[2], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.triangle[2], 2.0f, ms_imf.recipCameraZ);

    r = 0;
    g = 200;
    b = 0;
    a = 255;

    RwIm2DVertexSetScreenX(&ms_imf.quad[0], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[0], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[0], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[0], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[0], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[1], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[1], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[1], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[1], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[1], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[2], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[2], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[2], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[2], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[2], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[3], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[3], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[3], ms_imf.screenZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[3], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[3], r, g, b, a);

    DrawQuadSetDefaultUVs();

    RwRaster *pRaster = RwCameraGetRaster(Scene.camera);
    RwInt32 logWidth = (RwUInt32)(log((float)RwRasterGetWidth(pRaster)) / log(2.0f));
    RwInt32 logHeight = (RwUInt32)(log((float)RwRasterGetHeight(pRaster)) / log(2.0f));
    RwInt32 w = (RwUInt32)pow(2.0f, (float)(logWidth + 1));
    RwInt32 h = (RwUInt32)pow(2.0f, (float)(logHeight + 1));

    ms_imf.fFrontBufferU1 = 0.0f;
    ms_imf.fFrontBufferV1 = 0.0f;
    ms_imf.fFrontBufferU2 = (float)RsGlobal.screenWidth / (float)w;
    ms_imf.fFrontBufferV2 = (float)RsGlobal.screenHeight / (float)h;
}

void CPostEffects::ImmediateModeRenderStatesStore()
{
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &ms_imf.blendSrc);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &ms_imf.blendDst);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &ms_imf.bFog);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &ms_imf.cullMode);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &ms_imf.bZTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &ms_imf.bZWrite);
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &ms_imf.shadeMode);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &ms_imf.bVertexAlpha);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &ms_imf.textureAddress);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &ms_imf.textureFilter);
}

void CPostEffects::ImmediateModeRenderStatesSet()
{
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
}

void CPostEffects::ImmediateModeRenderStatesReStore()
{
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)ms_imf.blendSrc);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)ms_imf.blendDst);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)ms_imf.bFog);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)ms_imf.cullMode);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)ms_imf.bZTest);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)ms_imf.bZWrite);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *)ms_imf.shadeMode);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)ms_imf.bVertexAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)ms_imf.textureAddress);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)ms_imf.textureFilter);
}

void CPostEffects::DrawQuad(RwReal xPos, RwReal yPos, RwReal xSize, RwReal ySize, RwUInt8 r, RwUInt8 g, RwUInt8 b,
                            RwUInt8 a, RwRaster *pRaster)
{
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRaster);

    RwIm2DVertexSetScreenX(&ms_imf.quad[0], xPos);
    RwIm2DVertexSetScreenY(&ms_imf.quad[0], yPos);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[0], ms_imf.screenZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[0], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[1], xPos + xSize);
    RwIm2DVertexSetScreenY(&ms_imf.quad[1], yPos);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[1], ms_imf.screenZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[1], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[2], xPos);
    RwIm2DVertexSetScreenY(&ms_imf.quad[2], yPos + ySize);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[2], ms_imf.screenZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[2], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[3], xPos + xSize);
    RwIm2DVertexSetScreenY(&ms_imf.quad[3], yPos + ySize);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[3], ms_imf.screenZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[3], r, g, b, a);

    RwIm2DRenderPrimitive_BUGFIX(rwPRIMTYPETRISTRIP, ms_imf.quad, 4);
}

void CPostEffects::DrawQuadSetUVs(RwReal u1, RwReal v1, RwReal u2, RwReal v2, RwReal u3, RwReal v3, RwReal u4,
                                  RwReal v4)
{
    RwIm2DVertexSetU(&ms_imf.quad[0], u1, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[0], v1, ms_imf.recipCameraZ);
    RwIm2DVertexSetU(&ms_imf.quad[1], u2, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[1], v2, ms_imf.recipCameraZ);
    RwIm2DVertexSetU(&ms_imf.quad[2], u4, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[2], v4, ms_imf.recipCameraZ);
    RwIm2DVertexSetU(&ms_imf.quad[3], u3, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[3], v3, ms_imf.recipCameraZ);
}

void CPostEffects::DrawQuadSetPixelUVs(RwReal u1, RwReal v1, RwReal u2, RwReal v2, RwReal u3, RwReal v3, RwReal u4,
                                       RwReal v4)
{
    RwReal oosx = 1.0f / ms_imf.sizeDrawBufferX;
    RwReal oosy = 1.0f / ms_imf.sizeDrawBufferY;
    DrawQuadSetUVs(u1 * oosx, v1 * oosy, u2 * oosx, v2 * oosy, u3 * oosx, v3 * oosy, u4 * oosx, v4 * oosy);
}

void CPostEffects::DrawQuadSetDefaultUVs()
{
    DrawQuadSetUVs(0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
}

void CPostEffects::Close()
{
    if (pRasterFrontBuffer)
    {
        RwRasterDestroy(pRasterFrontBuffer);
        pRasterFrontBuffer = NULL;
    }
}

void CPostEffects::ScriptResetForEffects()
{
    m_bNightVision = false;
    m_bInfraredVision = false;
    m_bHeatHazeFX = false;
    m_bDarknessFilter = false;
    m_bCCTV = false;
    CWaterLevel::ScriptWaterFogToggle(true);
}

void CPostEffects::ScriptNightVisionSwitch(bool n)
{
    if (n == true)
    {
        m_bNightVision = true;
        m_bInfraredVision = false;
    }
    else
        m_bNightVision = false;
}

void CPostEffects::ScriptInfraredVisionSwitch(bool n)
{
    if (n == true)
    {
        m_bInfraredVision = true;
        m_bNightVision = false;
    }
    else
        m_bInfraredVision = false;
}

void CPostEffects::ScriptHeatHazeFXSwitch(bool n)
{
    m_bHeatHazeFX = n;
}

void CPostEffects::ScriptDarknessFilterSwitch(bool n, Int32 alpha)
{
    m_bDarknessFilter = n;
    if (alpha == -1)
        m_DarknessFilterAlpha = m_DarknessFilterAlphaDefault;
    else
        m_DarknessFilterAlpha = MIN(MAX(alpha, 0), 255);
}

void CPostEffects::ScriptCCTVSwitch(bool n)
{
    m_bCCTV = n;
}

void CPostEffects::NightVision(RwRGBA colour)
{
    RwRaster *pDrawBuffer = ms_imf.pRasterDrawBuffer;

    if (m_fNightVisionSwitchOnFXCount > 0.0f)
    {
        m_fNightVisionSwitchOnFXCount -= CTimer::GetTimeStep();
        if (m_fNightVisionSwitchOnFXCount <= 0.0f)
            m_fNightVisionSwitchOnFXCount = 0.0f;

        ImmediateModeRenderStatesStore();
        ImmediateModeRenderStatesSet();
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);

        Int32 fxLoop = m_fNightVisionSwitchOnFXCount;
        for (Int32 i = 0; i < fxLoop; i++)
            DrawQuad(0.0f, 0.0f, ms_imf.sizeDrawBufferX, ms_imf.sizeDrawBufferY, 8, 8, 8, 255, pDrawBuffer);

        ImmediateModeRenderStatesReStore();
    }

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDSRCCOLOR);
    DrawQuad(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, 32, 255, 32, 255, NULL);
    ImmediateModeRenderStatesReStore();
}

void CPostEffects::NightVisionSetLights()
{
    if (m_bNightVision && !m_bInCutscene)
        SetLightsForNightVision();
}

void CPostEffects::InfraredVision(RwRGBA colour, RwRGBA colourMain)
{
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();

    RwRaster *pDrawBuffer;
    RwUInt8 r, g, b, a;
    RwReal shift = m_fInfraredVisionFilterRadius * 100.0f;
    RwReal uShift[4];
    RwReal vShift[4];

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);

    r = colour.red;
    g = colour.green;
    b = colour.blue;
    a = 255;

    for (Int32 i = 1; i < 5; i++)
    {
        float n = shift * i;
        float m = n * 2.0f;
        pDrawBuffer = ms_imf.pRasterDrawBuffer;
        DrawQuadSetUVs(ms_imf.fFrontBufferU1, ms_imf.fFrontBufferV1, ms_imf.fFrontBufferU2, ms_imf.fFrontBufferV1,
                       ms_imf.fFrontBufferU2, ms_imf.fFrontBufferV2, ms_imf.fFrontBufferU1, ms_imf.fFrontBufferV2);
        DrawQuad(-n, -n, m + RsGlobal.screenWidth, m + RsGlobal.screenHeight, r, g, b, a, pDrawBuffer);
    }

    DrawQuadSetDefaultUVs();
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDSRCCOLOR);
    DrawQuad(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, 255, 64, 255, 255, NULL);
    ImmediateModeRenderStatesReStore();

    SetFilterMainColour(pRasterFrontBuffer, colourMain);
}

void CPostEffects::InfraredVisionSetLightsForHeatObjects()
{
    if (m_bInfraredVision && !m_bInCutscene)
        SetLightsForInfraredVisionHeatObjects();
}

void CPostEffects::InfraredVisionStoreAndSetLightsForHeatObjects(CPed *pPed)
{
    if (m_bInfraredVision && !m_bInCutscene)
    {
        RwRGBAReal fOriginalColor = m_fInfraredVisionHeatObjectCol;

        if (pPed->GetPedState() == PED_DEAD)
        {
            Int32 deathTime = CTimer::GetTimeInMilliseconds() - pPed->m_nTimeOfDeath;
            if (deathTime < 0)
                deathTime = -deathTime;
            float fColorChanger = deathTime / 10000.0f;
            m_fInfraredVisionHeatObjectCol.red = MAX(m_fInfraredVisionHeatObjectCol.red - fColorChanger, 0.0f);
            m_fInfraredVisionHeatObjectCol.green = 0.0f;
            m_fInfraredVisionHeatObjectCol.blue = MIN(m_fInfraredVisionHeatObjectCol.blue + fColorChanger, 1.0f);
        }

        StoreAndSetLightsForInfraredVisionHeatObjects();
        m_fInfraredVisionHeatObjectCol = fOriginalColor;
    }
}

void CPostEffects::InfraredVisionRestoreLightsForHeatObjects()
{
    if (m_bInfraredVision && !m_bInCutscene)
        RestoreLightsForInfraredVisionHeatObjects();
}

void CPostEffects::InfraredVisionSetLightsForDefaultObjects()
{
    if (m_bInfraredVision && !m_bInCutscene)
        SetLightsForInfraredVisionDefaultObjects();
}

static Int32 hpX[180];
static Int32 hpY[180];
static Int32 hpS[180];

void CPostEffects::HeatHazeFXInit()
{
    if (m_HeatHazeFXType == m_HeatHazeFXTypeLast)
        return;

    switch (m_HeatHazeFXType)
    {
    case 0:
        m_HeatHazeFXIntensity = 80;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin = 12;
        m_HeatHazeFXSpeedMax = 18;
        m_HeatHazeFXScanSizeX = SCREEN_SCALE_X(47.0f);
        m_HeatHazeFXScanSizeY = SCREEN_SCALE_Y(47.0f);
        m_HeatHazeFXRenderSizeX = SCREEN_SCALE_X(50.0f);
        m_HeatHazeFXRenderSizeY = SCREEN_SCALE_Y(50.0f);
        break;
    case 1:
        m_HeatHazeFXIntensity = 32;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin = 6;
        m_HeatHazeFXSpeedMax = 10;
        m_HeatHazeFXScanSizeX = SCREEN_SCALE_X(100.0f);
        m_HeatHazeFXScanSizeY = SCREEN_SCALE_Y(52.0f);
        m_HeatHazeFXRenderSizeX = SCREEN_SCALE_X(100.0f);
        m_HeatHazeFXRenderSizeY = SCREEN_SCALE_Y(60.0f);
        break;
    case 2:
        m_HeatHazeFXIntensity = 32;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin = 4;
        m_HeatHazeFXSpeedMax = 8;
        m_HeatHazeFXScanSizeX = SCREEN_SCALE_X(70.0f);
        m_HeatHazeFXScanSizeY = SCREEN_SCALE_Y(70.0f);
        m_HeatHazeFXRenderSizeX = SCREEN_SCALE_X(80.0f);
        m_HeatHazeFXRenderSizeY = SCREEN_SCALE_Y(80.0f);
        break;
    case 3:
        m_HeatHazeFXIntensity = 150;
        m_HeatHazeFXRandomShift = 0;
        m_HeatHazeFXSpeedMin = 5;
        m_HeatHazeFXSpeedMax = 8;
        m_HeatHazeFXScanSizeX = SCREEN_SCALE_X(60.0f);
        m_HeatHazeFXScanSizeY = SCREEN_SCALE_Y(24.0f);
        m_HeatHazeFXRenderSizeX = SCREEN_SCALE_X(62.0f);
        m_HeatHazeFXRenderSizeY = SCREEN_SCALE_Y(24.0f);
        break;
    case 4:
        m_HeatHazeFXIntensity = 150;
        m_HeatHazeFXRandomShift = 1;
        m_HeatHazeFXSpeedMin = 5;
        m_HeatHazeFXSpeedMax = 8;
        m_HeatHazeFXScanSizeX = SCREEN_SCALE_X(60.0f);
        m_HeatHazeFXScanSizeY = SCREEN_SCALE_Y(24.0f);
        m_HeatHazeFXRenderSizeX = SCREEN_SCALE_X(62.0f);
        m_HeatHazeFXRenderSizeY = SCREEN_SCALE_Y(24.0f);
        break;
    }

    m_HeatHazeFXTypeLast = m_HeatHazeFXType;

    for (Int32 i = 0; i < 180; i++)
    {
        hpX[i] = CGeneral::GetRandomNumberInRange(0, RwRasterGetWidth(pRasterFrontBuffer) - m_HeatHazeFXScanSizeX);
        hpY[i] = CGeneral::GetRandomNumberInRange(0, RwRasterGetHeight(pRasterFrontBuffer) - m_HeatHazeFXScanSizeY);
        hpS[i] = CGeneral::GetRandomNumberInRange(m_HeatHazeFXSpeedMin, m_HeatHazeFXSpeedMax);
    }
}

void CPostEffects::HeatHazeFX(float fIntensity, bool bAlphaMaskMode)
{
    bool bStencil = RwCameraGetRaster(Scene.camera)->depth != 16;

    if (bAlphaMaskMode == true)
    {
        CRGBA colDummy(0, 0, 0, 0);
        RwCameraClear(Scene.camera, &colDummy, rwCAMERACLEARZ);
        ImmediateModeRenderStatesStore();
        ImmediateModeRenderStatesSet();
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
        if (bStencil)
        {
            RwRenderStateSet(rwRENDERSTATESTENCILENABLE, (void *)TRUE);
            RwRenderStateSet(rwRENDERSTATESTENCILFAIL, (void *)rwSTENCILOPERATIONKEEP);
            RwRenderStateSet(rwRENDERSTATESTENCILZFAIL, (void *)rwSTENCILOPERATIONKEEP);
            RwRenderStateSet(rwRENDERSTATESTENCILPASS, (void *)rwSTENCILOPERATIONREPLACE);
            RwRenderStateSet(rwRENDERSTATESTENCILFUNCTIONREF, (void *)0);
            RwRenderStateSet(rwRENDERSTATESTENCILFUNCTION, (void *)rwSTENCILFUNCTIONALWAYS);
            DrawQuad(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, 0, 0, 0, 255, NULL);
            RwRenderStateSet(rwRENDERSTATESTENCILFUNCTIONREF, (void *)1);
        }
        else
            DrawQuad(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, 0, 0, 0, 255, NULL);
        g_fx.Render(TheCamera.m_pRwCamera, true);
        ImmediateModeRenderStatesReStore();
    }
    else
        m_bHeatHazeMaskModeTest = false;

    HeatHazeFXInit();

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    RwCameraEndUpdate(Scene.camera);
    RwRasterPushContext(pRasterFrontBuffer);
    RwRasterRenderFast(RwCameraGetRaster(Scene.camera), 0, 0);
    RwRasterPopContext();
    RsCameraBeginUpdate(Scene.camera);

    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);

    float u, v;
    Int32 intensity = MIN(MAX(fIntensity, 0.0f), 1.0f) * m_HeatHazeFXIntensity;
    TempBufferVerticesStored = 0;

    if (bStencil)
    {
        RwRenderStateSet(rwRENDERSTATESTENCILPASS, (void *)rwSTENCILOPERATIONKEEP);
        RwRenderStateSet(rwRENDERSTATESTENCILFUNCTIONREF, (void *)1);
        RwRenderStateSet(rwRENDERSTATESTENCILFUNCTION, (void *)rwSTENCILFUNCTIONEQUAL);
    }

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);

    if (m_bHeatHazeMaskModeTest)
    {
        RwIm2DVertex *pVertex = &TempVertexBuffer.m_2d[TempBufferVerticesStored];
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                               RwRasterGetWidth(pRasterFrontBuffer));
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], 0.0f);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2],
                               RwRasterGetHeight(pRasterFrontBuffer));
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], RwIm2DGetNearScreenZ());
        // the original sets the first two vertices' rhw again instead of the last two's
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3],
                               RwRasterGetWidth(pRasterFrontBuffer));
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3],
                               RwRasterGetHeight(pRasterFrontBuffer));
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 255, 0, 0, intensity);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 255, 0, 0, intensity);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], 255, 0, 0, intensity);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], 255, 0, 0, intensity);
        TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
        TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 2;
        TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 1;
        TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 1;
        TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 2;
        TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
        TempBufferIndicesStored += 6;
        TempBufferVerticesStored += 4;
    }
    else
    {
        Int32 numHeatParticles = 180;
        Int32 scanSizeX = m_HeatHazeFXScanSizeX;
        Int32 scanSizeY = m_HeatHazeFXScanSizeY;
        Int32 renderSizeX = m_HeatHazeFXRenderSizeX;
        Int32 renderSizeY = m_HeatHazeFXRenderSizeY;
        Int32 renderCenterShiftX = (renderSizeX - scanSizeX) / 2;
        Int32 renderCenterShiftY = (renderSizeY - scanSizeY) / 2;

        for (Int32 i = 0; i < numHeatParticles; i++)
        {
            Int32 scanX = hpX[i];
            Int32 scanY = hpY[i];
            Int32 renderX = scanX - renderCenterShiftX;
            Int32 renderY = scanY - renderCenterShiftY;

            if (m_HeatHazeFXRandomShift > 0)
            {
                renderX += CGeneral::GetRandomNumberInRange(-m_HeatHazeFXRandomShift, m_HeatHazeFXRandomShift);
                renderY += CGeneral::GetRandomNumberInRange(-m_HeatHazeFXRandomShift, m_HeatHazeFXRandomShift);
            }

            if (renderX < 0)
            {
                scanX += renderCenterShiftX;
                renderX = 0;
            }
            if (renderX > RwRasterGetWidth(pRasterFrontBuffer) - renderSizeX)
            {
                scanX -= renderCenterShiftX;
                renderX = RwRasterGetWidth(pRasterFrontBuffer) - renderSizeX;
            }
            if (renderY < 0)
            {
                scanY += renderCenterShiftY;
                renderY = 0;
            }
            if (renderY > RwRasterGetHeight(pRasterFrontBuffer) - renderSizeY)
            {
                scanY -= renderCenterShiftY;
                renderY = RwRasterGetHeight(pRasterFrontBuffer) - renderSizeY;
            }

            u = (float)scanX / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)scanY / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], renderX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], renderY);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], v, 1.0f);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = (float)(scanX + scanSizeX) / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)scanY / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], renderX + renderSizeX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], renderY);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = (float)scanX / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)(scanY + scanSizeY) / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], renderX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], renderY + renderSizeY);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], v, 1.0f);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = (float)(scanX + scanSizeX) / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)(scanY + scanSizeY) / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], renderX + renderSizeX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], renderY + renderSizeY);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], v, 1.0f);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 255, 255, 255, intensity);
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 255, 255, 255, intensity);
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], 255, 255, 255, intensity);
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], 255, 255, 255, intensity);
            TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
            TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 2;
            TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 1;
            TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 1;
            TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 2;
            TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
            TempBufferIndicesStored += 6;
            TempBufferVerticesStored += 4;

            hpY[i] -= (Int32)(CTimer::GetTimeStep() * 0.5f * hpS[i]);
            if (hpY[i] < 0)
            {
                hpX[i] = CGeneral::GetRandomNumberInRange(0, RwRasterGetWidth(pRasterFrontBuffer) - scanSizeX);
                hpY[i] = RwRasterGetHeight(pRasterFrontBuffer) - scanSizeY;
                hpS[i] = CGeneral::GetRandomNumberInRange(m_HeatHazeFXSpeedMin, m_HeatHazeFXSpeedMax);
            }
        }
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);
    if (TempBufferVerticesStored)
        RwIm2DRenderIndexedPrimitive_BUGFIX(rwPRIMTYPETRILIST, TempVertexBuffer.m_2d, TempBufferVerticesStored,
                                            TempBufferRenderIndexList, TempBufferIndicesStored);
    TempBufferVerticesStored = 0;

    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    if (bStencil)
        RwRenderStateSet(rwRENDERSTATESTENCILENABLE, (void *)FALSE);
}

void CPostEffects::DarknessFilter(Int32 alpha)
{
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    DrawQuad(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, 0, 0, 0, alpha, NULL);
    ImmediateModeRenderStatesReStore();
}

void CPostEffects::CCTV()
{
    Int32 lineY, lineHeight, numLines;

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    RwCameraEndUpdate(Scene.camera);
    RwRasterPushContext(pRasterFrontBuffer);
    RwRasterRenderFast(RwCameraGetRaster(Scene.camera), 0, 0);
    RwRasterPopContext();
    RsCameraBeginUpdate(Scene.camera);

    lineY = 0;
    lineHeight = SCREEN_SCALE_Y(2.0f);
    numLines = RsGlobal.screenHeight / (lineHeight * 2);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);

    Int32 intensity;
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    for (Int32 i = 0; i < numLines; i++)
    {
        DrawQuad(0.0f, lineY, RsGlobal.screenWidth, lineHeight, m_CCTVcol.red, m_CCTVcol.green, m_CCTVcol.blue, 255,
                 pRasterFrontBuffer);
        lineY += lineHeight * 2;
    }
    ImmediateModeRenderStatesReStore();
}

static float gfFogRadius;
static float gfFogAngle;

void CPostEffects::Fog()
{
    RwRaster *pRaster = RwTextureGetRaster(CClouds::ms_vc.pTexture[0]);

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);

    float cx = RsGlobal.screenWidth * 0.5f;
    float cy = RsGlobal.screenHeight * 0.5f;
    float sx = RsGlobal.screenWidth / 1.5f;
    float sy = RsGlobal.screenHeight / 1.5f;
    float fAlpha;
    float fSpeed = FindPlayerSpeed(-1).Magnitude();
    float fFadeSpeed = CTimer::GetTimeStep() * 0.25f;
    float fMaxMoveRadius = 160.0f;

    if (fSpeed > 0.06f)
    {
        gfFogRadius += fFadeSpeed;
        if (gfFogRadius > fMaxMoveRadius)
            gfFogRadius = fMaxMoveRadius;
    }
    else
    {
        gfFogRadius -= fFadeSpeed;
        if (gfFogRadius < 0.0f)
            gfFogRadius = 0.0f;
    }

    Int32 alpha = 11;
    Int32 r = CTimeCycle::GetFogRed(), g = CTimeCycle::GetFogGreen(), b = CTimeCycle::GetFogBlue();
    Int32 fxLoop = 10;

    for (Int32 i = 0; i < fxLoop; i++)
    {
        float radX = cx * 0.5f + gfFogRadius;
        float radY = cy * 0.5f + gfFogRadius;
        float n = (i * 36.0f + gfFogAngle) * 3.1415927f / 180.0f;
        float x = cx + radX * CMaths::Cos(n);
        float y = cy + radY * CMaths::Sin(n);
        DrawQuad(x - sx * 0.5f, y - sy * 0.5f, sx, sy, r, g, b, alpha, pRaster);
    }

    for (Int32 i = 0; i < fxLoop; i++)
    {
        float radX = cx * 0.7f + gfFogRadius;
        float radY = cy * 0.7f + gfFogRadius;
        float n = (i * 36.0f + gfFogAngle) * -3.1415927f / 180.0f;
        float x = cx + radX * CMaths::Cos(n);
        float y = cy + radY * CMaths::Sin(n);
        DrawQuad(x - sx * 0.5f, y - sy * 0.5f, sx, sy, r, g, b, alpha, pRaster);
    }

    gfFogAngle += CTimer::GetTimeStep() / 6.0f;

    ImmediateModeRenderStatesReStore();
}

static float fDayNightBalanceParamOld;

void CPostEffects::FilterFX_StoreAndSetDayNightBalance()
{
    if (!m_bInCutscene)
    {
        fDayNightBalanceParamOld = cbrGetDayNightBalanceParam();
        cbrSetDayNightBalanceParam(m_VisionFXDayNightBalance);
    }
}

void CPostEffects::FilterFX_RestoreDayNightBalance()
{
    if (!m_bInCutscene)
        cbrSetDayNightBalanceParam(fDayNightBalanceParamOld);
}

bool CPostEffects::IsVisionFXActive()
{
    if (m_bInCutscene)
        return false;
    if (m_bNightVision || m_bInfraredVision)
        return true;
    return false;
}

void CPostEffects::SetFilterMainColour(RwRaster *pRaster, RwRGBA colour)
{
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);

    RwIm2DVertexSetIntRGBA(&pe_vertex[0], colour.red, colour.green, colour.blue, colour.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[1], colour.red, colour.green, colour.blue, colour.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[2], colour.red, colour.green, colour.blue, colour.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[3], colour.red, colour.green, colour.blue, colour.alpha);

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDDESTALPHA);
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, pe_vertex, 4, pe_index, 6);

    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
}

void CPostEffects::ColourFilter(RwRGBA col1, RwRGBA col2)
{
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);

    RwIm2DVertexSetIntRGBA(&pe_vertex[0], col1.red, col1.green, col1.blue, col1.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[1], col1.red, col1.green, col1.blue, col1.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[2], col1.red, col1.green, col1.blue, col1.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[3], col1.red, col1.green, col1.blue, col1.alpha);
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, pe_vertex, 4, pe_index, 6);

    RwIm2DVertexSetIntRGBA(&pe_vertex[0], col2.red, col2.green, col2.blue, col2.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[1], col2.red, col2.green, col2.blue, col2.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[2], col2.red, col2.green, col2.blue, col2.alpha);
    RwIm2DVertexSetIntRGBA(&pe_vertex[3], col2.red, col2.green, col2.blue, col2.alpha);
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, pe_vertex, 4, pe_index, 6);

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
}

void CPostEffects::Grain(int32 strengthMask, bool update)
{
}

void CPostEffects::UnderWaterRipple(RwRGBA col, float xoffset, float yoffset, int32 strength, float speed, float freq)
{
    RwCameraEndUpdate(Scene.camera);
    RsCameraBeginUpdate(Scene.camera);

    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);

    Int32 r = col.red;
    Int32 g = col.green;
    Int32 b = col.blue;
    RwInt32 y = 0;
    float xofs, u, v;

    Int32 xCorrect = xoffset * 2.0f;

    while (y < RwRasterGetHeight(pRasterFrontBuffer))
    {
        xofs = CMaths::Sin(y * freq + CTimer::GetTimeInMilliseconds() * speed) * xoffset;
        v = (float)y / RwRasterGetHeight(pRasterFrontBuffer);

        u = (xofs + xoffset) / RwRasterGetWidth(pRasterFrontBuffer);
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], y);
        RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], u, 1.0f);
        RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], v, 1.0f);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));

        u = (xofs + RwRasterGetWidth(pRasterFrontBuffer) - xoffset) / RwRasterGetWidth(pRasterFrontBuffer);
        RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
        RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                               RwRasterGetWidth(pRasterFrontBuffer) + xCorrect);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], y);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RwIm2DGetNearScreenZ());
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));

        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], r, g, b, 255);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], r, g, b, 255);
        TempBufferVerticesStored += 2;

        y += yoffset;
    }

    // the last row's offset isn't scaled by xoffset, as in the original
    xofs = CMaths::Sin(y * freq + CTimer::GetTimeInMilliseconds() * speed);

    v = (float)y / RwRasterGetHeight(pRasterFrontBuffer);

    u = (xofs + xoffset) / RwRasterGetWidth(pRasterFrontBuffer);
    RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
    RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], y);
    RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], u, 1.0f);
    RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], v, 1.0f);
    RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                1.0f / RwCameraGetNearClipPlane(Scene.camera));

    u = (xofs + RwRasterGetWidth(pRasterFrontBuffer) - xoffset) / RwRasterGetWidth(pRasterFrontBuffer);
    RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
    RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
    RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                           RwRasterGetWidth(pRasterFrontBuffer) + xCorrect);
    RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], y);
    RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RwIm2DGetNearScreenZ());
    RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                1.0f / RwCameraGetNearClipPlane(Scene.camera));

    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], r, g, b, 255);
    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], r, g, b, 255);
    TempBufferVerticesStored += 2;

    if (TempBufferVerticesStored > 2)
        RwIm2DRenderPrimitive_BUGFIX(rwPRIMTYPETRISTRIP, TempVertexBuffer.m_2d, TempBufferVerticesStored);

    ImmediateModeRenderStatesReStore();
}

void CPostEffects::UnderWaterRippleFadeToFX()
{
}
