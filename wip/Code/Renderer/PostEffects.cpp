// Work in progress (#73): every function is drafted; 36 of 45 match (with the static initializer and all the data),
// and the .text function order is the original's.
// Not matching yet:
// - Tail calls whose offset depends on the sizes of the functions in between (the code is otherwise identical):
//   Fog and DarknessFilter (need Render's size), NightVision (also SpeedFX's), CCTV and
//   UnderWaterRipple (also InfraredVision's), InfraredVision (its tail call to SetFilterMainColour)
//   and SpeedFX (its tail call to ImmediateModeRenderStatesReStore).
// - Render: 3608 bytes against 3656 (idiff 0.920). The prologue, the colour clamps, the heat-haze chain (2917-2944)
//   and the water block (2959-3026, rebuilt from its line table and DWARF locals) are the original's code. Left:
//   1. Lines 2711-2716 (MobileRender: 3222-3227) store col.red ... col2.blue again with the clamped values (the
//      same registers as the clamps' stores), after the clamps (2689-2696) and a gap with no code. Both groups are at
//      two tabs (2688's columns are too). Debug traces (2026-10-31 journal) show why every spelling tried dies: a
//      right-hand side that InstCombine reduces to the field's own load is a no-op store (`X = load P; store X -> P`
//      within 6 instructions) before GVN ever forwards the clamped value; a form InstCombine can't reduce (e.g.
//      `(UInt8)MIN((float)col.red, 255.0f)`) is forwarded by GVN, and then the clamps' stores of col.red..col2.green
//      survive (DSE is block-local and the clamps are still branches at DSE time) but col2.blue's is deleted (same
//      block as 2716's) and the vmin code stays. So the original's right-hand sides only became the clamped value
//      after GVN and their code went away after DSE (ADCE, the last SimplifyCFG/InstCombine), with a block boundary
//      or a read between 2696 and 2716 at DSE time. Tried (no extra stores, all 3608 bytes): self-assignment,
//      `* prefsMultiplier`, `*= ...`, int/float MIN, MAX, MAX(MIN()), MIN(MAX()), PE_CLAMP again (int and float),
//      peid() forms, the union's col[] array either side, a RwRGBA& cast; float MIN/MAX(MIN()) forms leave code.
//   2. SpeedFX (2767-2830): the fFwdSpeed path falls into the else's `vmov r0, s0; blx SpeedFX` (2830), the
//      FindPlayerSpeed().Magnitude() block (2819-2823) is cold at the end, sharing only the blx (line 0: merged).
//      The vmov keeps 2830:4, so it was never merged with code of another line: the fFwdSpeed path runs the 2830
//      statement's own code (the same IR block or a clone), not a SpeedFX call of its own (that would merge to line
//      0, as ours does); how the source routes it there is open. SimplifyCFG here never sinks void calls (canSinkInstructions wants one use), so the sharing is
//      all machine-level. Ours shares one blx between the three paths and the vmov between Magnitude and else (~-22
//      bytes). The fFwdSpeed clamp is now the DWARF's shape (fFwdSpeed's location list has the const 1.0f of an
//      `if (fFwdSpeed > 1.0f) fFwdSpeed = 1.0f;`, SpeedFXManualSpeedForThisFrame clamps at 0 in PostEffects.h, no
//      CMaths inlines); same bytes. Source variants tried (cutscene test inside or outside `if (pVehicle)`, `&&`
//      order either way, separate if, braces, `bUseSpeedFX && pVehicle`, the range test as ==3||..||==6) give the
//      same bytes.
//   The DWARF has prefsMultiplier as const 1.0f for the whole function, and line 2688 reads
//   `multiplier = m_colour1Multiplier * extraMultiplier` by its columns.
// - MobileRender: 3268 against 3292 (idiff 0.947); the same clamps and re-stores. Its colour-normalise, camera-flash
//   and pause blocks now follow the line table's columns and the DWARF (no `flash` local: `red.w += MIN(camFlash,
//   1.0f)` per channel after an if-clamp at 0; `red.x *= (colNorm.x + 1.5f) * 0.4f`; RQMin for pauseAmt; pauseAmt
//   declared before the brightness block); same bytes. Also left: red/green/blue's stack slots (0x1c/0x3c) swapped.
// Radiosity matches: the first vertex pair is set up in both arms of the strip-mode if/else (the hoisted stores have
// no line in the original), the debug colours are an if/else (sunk stores, no line), and the strip-mode block is a
// separate `if (renderPasses > 0 && m_bRadiosityStripCopyMode)` after the renderPasses block (the && at column 23),
// whose loop reads RsGlobal directly (quadSizeX/Y are only read by the other loop: no DWARF location).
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
#include "../Peds/PlayerPed.h"
#include "../Core/Timer.h"
#include "../Core/TimeCycle.h"
#include "../Core/player.h"
#include "clouds.h"
#include "Sprite.h"
#include "../Core/Camera.h"
#include "../Effects/fx.h"
#include "../Effects/fxManager.h"
#include "../Core/fileMgr.h"
#include "../Core/Debug.h"
#include "../Animation/CutsceneMgr.h"
#include "../Vehicles/Automobile.h"
#include "../Weapons/Weapon.h"
#include "../FrontEnd/MobileMenu.h"
#include "../FrontEnd/Frontend.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "zonecull.h"
#include "../FrontEnd/MobileSettings.h"
#include "../../RWMBR/SDK/gl2toes2/emuinternal.h"
#include <stdio.h>

#define SCREEN_SCALE_X(a) ((float)RsGlobal.screenWidth / 640.0f * (a))
#define SCREEN_SCALE_Y(a) ((float)RsGlobal.screenHeight / 448.0f * (a))
// FAKEMATCH: the original clamps are MAX(MIN(x, hi), lo) with the MIN in the condition kept as a branch until after
// inlining (then jump-threaded); peid() is an invented identity inline that reproduces exactly that code (the DWARF
// can't tell: an identity inline leaves no instructions, so no inlined-subroutine entry). The real spelling is unknown.
// Cleanup: #956.
static inline float peid(float v)
{
    return v;
}
#define PE_CLAMP(x, lo, hi) (((x) < (hi) ? peid(x) : (hi)) > (lo) ? ((x) < (hi) ? (x) : (hi)) : (lo))

// defined in Globals.cpp
extern float gfLaRiotsLightMult;
// defined in MobileMenu.cpp
extern MobileMenu gMobileMenu;
// defined in EmuRenderTarget.cpp
void emu_SetAltRTContrast(GLfloat multR, GLfloat multG, GLfloat multB, GLfloat addR, GLfloat addG, GLfloat addB);
void emu_SetAltRTGrading(const RQVector &rGrade, const RQVector &gGrade, const RQVector &bGrade);
void emu_SetAltBlurAmt(float amt);
// defined in jpeg.cpp
void JPegCompressScreenToFile(RwCamera *pCamera, const char *pFilename);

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

    RwReal fScreenSizeX = (RwReal)ms_imf.sizeDrawBufferX;
    RwReal fScreenSizeY = (RwReal)ms_imf.sizeDrawBufferY;
    Int32 iScreenSizeX;
    Int32 iScreenSizeY;

    RwIm2DVertexSetScreenX(&ms_imf.triangle[0], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.triangle[0], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.triangle[0], ms_imf.screenZ);
    RwIm2DVertexSetU(&ms_imf.triangle[0], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.triangle[0], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.triangle[0], ms_imf.recipCameraZ);

    RwIm2DVertexSetScreenX(&ms_imf.triangle[1], 2.0f * fScreenSizeX);
    RwIm2DVertexSetScreenY(&ms_imf.triangle[1], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.triangle[1], ms_imf.screenZ);
    RwIm2DVertexSetU(&ms_imf.triangle[1], 2.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.triangle[1], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.triangle[1], ms_imf.recipCameraZ);

    RwIm2DVertexSetScreenX(&ms_imf.triangle[2], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.triangle[2], 2.0f * fScreenSizeY);
    RwIm2DVertexSetScreenZ(&ms_imf.triangle[2], ms_imf.screenZ);
    RwIm2DVertexSetU(&ms_imf.triangle[2], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.triangle[2], 2.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.triangle[2], ms_imf.recipCameraZ);

    r = 0;
    g = 200;
    b = 0;
    a = 255;

    RwIm2DVertexSetScreenX(&ms_imf.quad[0], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[0], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[0], ms_imf.screenZ);
    // The line table has two lines with no code here (1487-1488); without these stores (which
    // DrawQuadSetDefaultUVs overwrites) the code differs, but their values are unknown.
    RwIm2DVertexSetU(&ms_imf.quad[0], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[0], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[0], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[0], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[1], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[1], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[1], ms_imf.screenZ);
    RwIm2DVertexSetU(&ms_imf.quad[1], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[1], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[1], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[1], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[2], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[2], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[2], ms_imf.screenZ);
    RwIm2DVertexSetU(&ms_imf.quad[2], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[2], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[2], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[2], r, g, b, a);

    RwIm2DVertexSetScreenX(&ms_imf.quad[3], 0.0f);
    RwIm2DVertexSetScreenY(&ms_imf.quad[3], 0.0f);
    RwIm2DVertexSetScreenZ(&ms_imf.quad[3], ms_imf.screenZ);
    RwIm2DVertexSetU(&ms_imf.quad[3], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetV(&ms_imf.quad[3], 0.0f, ms_imf.recipCameraZ);
    RwIm2DVertexSetRecipCameraZ(&ms_imf.quad[3], ms_imf.recipCameraZ);
    RwIm2DVertexSetIntRGBA(&ms_imf.quad[3], r, g, b, a);

    DrawQuadSetDefaultUVs();

    RwRaster *pRaster = RwCameraGetRaster(Scene.camera);
    iScreenSizeX = RwRasterGetWidth(pRaster);
    iScreenSizeY = RwRasterGetHeight(pRaster);
    RwInt32 logWidth, logHeight;
    RwInt32 w;
    RwInt32 h;
    logWidth = (RwUInt32)(log((float)iScreenSizeX) / log(2.0f));
    logHeight = (RwUInt32)(log((float)iScreenSizeY) / log(2.0f));
    w = (RwUInt32)pow(2.0f, (float)(logWidth + 1));
    h = (RwUInt32)pow(2.0f, (float)(logHeight + 1));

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

void CPostEffects::Render()
{
    if (m_bDisableAllPostEffect)
        return;

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    RwCameraEndUpdate(Scene.camera);
    RwRasterPushContext(pRasterFrontBuffer);
    RwRasterRenderFast(RwCameraGetRaster(Scene.camera), 0, 0);
    RwRasterPopContext();
    RsCameraBeginUpdate(Scene.camera);

    static float extraMultiplierLocal = SCREEN_EXTRA_MULT_BASE_CAP;
    static Int32 currentStrength;
    float extraMultiplier;
    float prefsMultiplier = 1.0f;
    float multiplier;

    if (m_bFog)
        Fog();

    CRGBA col(CTimeCycle::GetPostFx1Red(), CTimeCycle::GetPostFx1Green(), CTimeCycle::GetPostFx1Blue(),
              CTimeCycle::GetPostFx1Alpha());
    CRGBA col2(CTimeCycle::GetPostFx2Red(), CTimeCycle::GetPostFx2Green(), CTimeCycle::GetPostFx2Blue(),
               CTimeCycle::GetPostFx2Alpha());
    CRGBA fogcol(127, 127, 127, 0);

    if (m_bNightVision)
    {
        col.red = 64;
        col.green = 64;
        col.blue = 64;
        col2.red = 64;
        col2.green = 64;
        col2.blue = 64;
    }
    if (m_bInfraredVision)
    {
        col.red = 64;
        col.green = 64;
        col.blue = 64;
        col2.red = 64;
        col2.green = 64;
        col2.blue = 64;
    }

    col.red *= gfLaRiotsLightMult;
    col.green *= gfLaRiotsLightMult;
    col.blue *= gfLaRiotsLightMult;

    extraMultiplier = 1.0f;
    if (FindPlayerPed(-1))
    {
        float extraMultiplierChangeRate = SCREEN_EXTRA_MULT_CHANGE_RATE * CTimer::GetTimeStep();
        if (CMaths::Abs(FindPlayerPed(-1)->GetLightingFromCol(false) - extraMultiplierLocal) <
            extraMultiplierChangeRate)
            extraMultiplierLocal = FindPlayerPed(-1)->GetLightingFromCol(false);
        else if (FindPlayerPed(-1)->GetLightingFromCol(false) > extraMultiplierLocal)
            extraMultiplierLocal += extraMultiplierChangeRate;
        else
            extraMultiplierLocal -= extraMultiplierChangeRate;

        if (extraMultiplierLocal > SCREEN_EXTRA_MULT_BASE_CAP)
            extraMultiplierLocal = SCREEN_EXTRA_MULT_BASE_CAP;
        extraMultiplier =
            SCREEN_EXTRA_MULT_BASE_MULT * (1.0f - extraMultiplierLocal / SCREEN_EXTRA_MULT_BASE_CAP) + 1.0f;
    }

    multiplier = m_colour1Multiplier * extraMultiplier;
    col.red = PE_CLAMP(multiplier * col.red, 0.0f, 255.0f);
    col.green = PE_CLAMP(multiplier * col.green, 0.0f, 255.0f);
    col.blue = PE_CLAMP(multiplier * col.blue, 0.0f, 255.0f);
    multiplier = m_colour2Multiplier * extraMultiplier;
    col2.red = PE_CLAMP(multiplier * col2.red, 0.0f, 255.0f);
    col2.green = PE_CLAMP(multiplier * col2.green, 0.0f, 255.0f);
    col2.blue = PE_CLAMP(multiplier * col2.blue, 0.0f, 255.0f);

    if (m_bColorEnable)
        ColourFilter(col, col2);

    if (m_bDarknessFilter && !m_bNightVision && !m_bInfraredVision)
    {
        DarknessFilter(m_DarknessFilterAlpha);
        Radiosity(m_DarknessFilterRadiosityIntensityLimit, 0, 2, 255);
    }

    if (m_bSpeedFXTestMode)
        SpeedFXManualSpeedForThisFrame(1.0f);

    if (m_bSpeedFX && m_bSpeedFXUserFlag && m_bSpeedFXUserFlagCurrentFrame)
    {
        CVehicle *pVehicle = FindPlayerVehicle(-1, false);
        bool bUseSpeedFX = true;

        if (m_fSpeedFXManualSpeedCurrentFrame == 0.0f)
        {
            if (pVehicle)
            {
                Int32 vehicleType = pVehicle->GetVehicleType();
                if (vehicleType >= 3 && vehicleType <= 6)
                    bUseSpeedFX = false;
                else if (vehicleType == 0)
                {
                    CAutomobile *pCar = (CAutomobile *)pVehicle;
                    if ((pVehicle->hFlagsLocal & 0x80000) && pCar->m_fTyreTemp < 0.0f)
                    {
                        float fFwdSpeed = DotProduct(pCar->m_vecMoveSpeed, pCar->GetMatrix().GetForward());
                        if (fFwdSpeed > 0.2f)
                        {
                            fFwdSpeed = fFwdSpeed * 2.0f * (pCar->GetGasPedal() + 1.0f);
                            if (fFwdSpeed > 1.0f)
                                fFwdSpeed = 1.0f;
                            SpeedFXManualSpeedForThisFrame(fFwdSpeed);
                            SpeedFX(m_fSpeedFXManualSpeedCurrentFrame);
                            bUseSpeedFX = false;
                        }
                    }
                }
            }
            else
                bUseSpeedFX = false;
            if (CCutsceneMgr::IsCutsceneRunning())
                bUseSpeedFX = false;
            if (bUseSpeedFX)
                SpeedFX(FindPlayerSpeed(-1).Magnitude());
        }
        else
            SpeedFX(m_fSpeedFXManualSpeedCurrentFrame);
    }

    m_bSpeedFXUserFlagCurrentFrame = true;
    m_fSpeedFXManualSpeedCurrentFrame = 0.0f;
    m_bInCutscene = CCutsceneMgr::IsCutsceneRunning() | CCutsceneMgr::IsCutsceneProcessing();

    if (m_bNightVision)
    {
        if (!m_bInCutscene)
        {
            NightVision(m_NightVisionMainCol);
            Grain(m_NightVisionGrainStrength, true);
        }
    }
    else
        m_fNightVisionSwitchOnFXCount = m_fNightVisionSwitchOnFXTime;

    if (m_bInfraredVision && !m_bInCutscene)
    {
        InfraredVision(m_InfraredVisionCol, m_InfraredVisionMainCol);
        Grain(m_InfraredVisionGrainStrength, true);
    }

    if (m_bRadiosity && !m_bDarknessFilter)
    {
        if (m_bRadiosityBypassTimeCycleIntensityLimit)
            Radiosity(m_RadiosityIntensityLimit, m_RadiosityFilterPasses, m_RadiosityRenderPasses,
                      m_RadiosityIntensity);
        else
            Radiosity(CTimeCycle::GetHighLightMinIntensity(), m_RadiosityFilterPasses, m_RadiosityRenderPasses,
                      m_RadiosityIntensity);
    }

    if (m_bRainEnable || currentStrength)
    {
        if (CWeather::Rain * 128.0f > currentStrength)
            currentStrength++;
        if (CWeather::Rain * 128.0f < currentStrength)
            currentStrength--;
        currentStrength = MAX(currentStrength, 0);
        if (!CCullZones::CamNoRain())
            CCullZones::PlayerNoRain();
    }

    if (CWeather::HeatHaze > 0.0f || g_fxMan.m_foundHeatHazeInfo || m_bHeatHazeFX ||
        CWeather::UnderWaterness >= GetWaterFXStartUnderWaterness())
    {
        if (m_bHeatHazeFX)
        {
            HeatHazeFX(1.0f, false);
        }
        else if (CWeather::UnderWaterness >= GetWaterFXStartUnderWaterness())
        {
            HeatHazeFX(1.0f, false);
        }
        else if (CWeather::HeatHaze > 0.0f)
        {
            HeatHazeFX(CWeather::HeatHazeFXControl, false);
        }
        else if (g_fxMan.m_foundHeatHazeInfo)
        {
            HeatHazeFX(1.0f, true);
        }
    }

    static float gfWaterGreen;
    float fWaterGreenMax = 24.0f;

    if (m_waterEnable || CWeather::UnderWaterness >= GetWaterFXStartUnderWaterness())
    {
        float fDarknessMult = 1.0f;

        if (m_bWaterDepthDarkness)
        {
            float fCurrentDepth = CWeather::WaterDepth;
            if (fCurrentDepth > m_fWaterFullDarknessDepth)
                fCurrentDepth = m_fWaterFullDarknessDepth;

            fDarknessMult = 1.0f - fCurrentDepth / m_fWaterFullDarknessDepth;
        }

        RwRGBA col;
        float fXoffsetFactor;

        Int32 r = m_waterCol.red;
        Int32 g = m_waterCol.green;
        Int32 b = m_waterCol.blue;

        Int32 plusR = 184;
        Int32 plusG = 184 + gfWaterGreen;
        Int32 plusB = 184;

        r += plusR;
        if (r > 255)
            r = 255;
        g += plusG;
        if (g > 255)
            g = 255;
        b += plusB;
        if (b > 255)
            b = 255;

        col.red = (float)r * fDarknessMult;
        col.green = (float)g * fDarknessMult;
        col.blue = (float)b * fDarknessMult;

        gfWaterGreen += CTimer::GetTimeStep();
        if (gfWaterGreen > fWaterGreenMax)
            gfWaterGreen = fWaterGreenMax;

        fXoffsetFactor = gfWaterGreen / fWaterGreenMax;

        UnderWaterRipple(col, m_xoffset * fXoffsetFactor * (RsGlobal.screenWidth / 640.0f),
                         m_yoffset * (RsGlobal.screenHeight / 448.0f), m_waterStrength, m_waterSpeed, m_waterFreq);
    }
    else
        gfWaterGreen = 0.0f;

    if (m_bCCTV)
        CCTV();

    static bool8 done_wait_one_frame;
    static bool8 m_SavePhotoInGallery;
    if (CWeapon::ms_bTakePhoto)
    {
        if (gMobileMenu.IsActive())
        {
            m_bSavePhotoFromScript = false;
            CWeapon::ms_bTakePhoto = false;
        }
        else if (done_wait_one_frame)
        {
            done_wait_one_frame = false;
            CTimer::Suspend();
            if (m_SavePhotoInGallery == true)
            {
                bool8 createdDir;
                CVisibilityPlugins::RenderWeaponPedsForPC();
                CVisibilityPlugins::ResetWeaponPedsForPC();
                CFileMgr::SetDirMyDocuments();
                uint32 file_count = 1;
                sprintf(gString, "Gallery\\gallery%d.jpg", file_count);
                FILE *fp = fopen(gString, "r");
                while (fp)
                {
                    file_count++;
                    sprintf(gString, "Gallery\\gallery%d.jpg", file_count);
                    fclose(fp);
                    fp = fopen(gString, "r");
                }
                JPegCompressScreenToFile(TheCamera, gString);
                CFileMgr::SetDir("");
            }
            CTimer::Resume();
            if (!gMobileMenu.IsActive())
                CSpecialFX::TriggerCameraFlash();
            m_SavePhotoInGallery = false;
            CWeapon::ms_bTakePhoto = false;
            m_bSavePhotoFromScript = false;
        }
        else
        {
            if (FrontEndMenuManager.m_PrefsSavePhotosToGallery)
                m_SavePhotoInGallery = true;
            done_wait_one_frame = true;
        }
    }
}

void CPostEffects::MobileRender()
{
    RQVector red = CTimeCycle::GetRedGrade();
    RQVector green = CTimeCycle::GetGreenGrade();
    RQVector blue = CTimeCycle::GetBlueGrade();
    float blurAmt = 0.0f;
    float flashAmt = 0.0f;

    static float extraMultiplierLocal = SCREEN_EXTRA_MULT_BASE_CAP;
    Int32 currentStrength;
    float extraMultiplier;
    float prefsMultiplier = 1.0f;
    float multiplier;

    CRGBA col(CTimeCycle::GetPostFx1Red(), CTimeCycle::GetPostFx1Green(), CTimeCycle::GetPostFx1Blue(),
              CTimeCycle::GetPostFx1Alpha());
    CRGBA col2(CTimeCycle::GetPostFx2Red(), CTimeCycle::GetPostFx2Green(), CTimeCycle::GetPostFx2Blue(),
               CTimeCycle::GetPostFx2Alpha());

    if (m_bNightVision)
    {
        col.red = 64;
        col.green = 64;
        col.blue = 64;
        col2.red = 64;
        col2.green = 64;
        col2.blue = 64;
    }
    if (m_bInfraredVision)
    {
        col.red = 64;
        col.green = 64;
        col.blue = 64;
        col2.red = 64;
        col2.green = 64;
        col2.blue = 64;
    }

    col.red *= gfLaRiotsLightMult;
    col.green *= gfLaRiotsLightMult;
    col.blue *= gfLaRiotsLightMult;

    extraMultiplier = 1.0f;
    if (FindPlayerPed(-1))
    {
        float extraMultiplierChangeRate = SCREEN_EXTRA_MULT_CHANGE_RATE * CTimer::GetTimeStep();
        if (CMaths::Abs(FindPlayerPed(-1)->GetLightingFromCol(false) - extraMultiplierLocal) <
            extraMultiplierChangeRate)
            extraMultiplierLocal = FindPlayerPed(-1)->GetLightingFromCol(false);
        else if (FindPlayerPed(-1)->GetLightingFromCol(false) > extraMultiplierLocal)
            extraMultiplierLocal += extraMultiplierChangeRate;
        else
            extraMultiplierLocal -= extraMultiplierChangeRate;

        if (extraMultiplierLocal > SCREEN_EXTRA_MULT_BASE_CAP)
            extraMultiplierLocal = SCREEN_EXTRA_MULT_BASE_CAP;
        extraMultiplier =
            SCREEN_EXTRA_MULT_BASE_MULT * (1.0f - extraMultiplierLocal / SCREEN_EXTRA_MULT_BASE_CAP) + 1.0f;
    }

    multiplier = m_colour1Multiplier * extraMultiplier;
    col.red = PE_CLAMP(multiplier * col.red, 0.0f, 255.0f);
    col.green = PE_CLAMP(multiplier * col.green, 0.0f, 255.0f);
    col.blue = PE_CLAMP(multiplier * col.blue, 0.0f, 255.0f);
    multiplier = m_colour2Multiplier * extraMultiplier;
    col2.red = PE_CLAMP(multiplier * col2.red, 0.0f, 255.0f);
    col2.green = PE_CLAMP(multiplier * col2.green, 0.0f, 255.0f);
    col2.blue = PE_CLAMP(multiplier * col2.blue, 0.0f, 255.0f);

    {
        RQVector colNorm(col.red * col.alpha + col2.red * col2.alpha, col.green * col.alpha + col2.green * col2.alpha,
                         col.blue * col.alpha + col2.blue * col2.alpha, 0.0f);
        colNorm.normalizeXYZ();
        colNorm *= 1.7320508f;
        red.x *= (colNorm.x + 1.5f) * 0.4f;
        green.y *= (colNorm.y + 1.5f) * 0.4f;
        blue.z *= (colNorm.z + 1.5f) * 0.4f;
    }

    if (m_bDarknessFilter && !m_bNightVision && !m_bInfraredVision)
    {
        float alphaAmt = (255.0f - m_DarknessFilterAlpha) / 255.0f;
        red *= alphaAmt;
        green *= alphaAmt;
        blue *= alphaAmt;
    }

    m_bInCutscene = false;
    if (CCutsceneMgr::IsCutsceneRunning() | CCutsceneMgr::IsCutsceneProcessing())
        m_bInCutscene = true;
    else
    {
        if (m_bNightVision)
        {
            if (m_fNightVisionSwitchOnFXCount > 0.0f)
                m_fNightVisionSwitchOnFXCount -= CTimer::GetTimeStep();
            if (m_fNightVisionSwitchOnFXCount < 0.0f)
                m_fNightVisionSwitchOnFXCount = 0.0f;
            red *= 0.125f;
            blue *= 0.125f;
            green *= 1.0f + m_fNightVisionSwitchOnFXCount * 0.02f;
            green.w += m_fNightVisionSwitchOnFXCount * 0.007f;
        }
        else if (m_fNightVisionSwitchOnFXCount != m_fNightVisionSwitchOnFXTime)
        {
            if (m_fNightVisionSwitchOnFXCount < m_fNightVisionSwitchOnFXTime)
                m_fNightVisionSwitchOnFXCount += CTimer::GetTimeStep() * 0.5f;
            if (m_fNightVisionSwitchOnFXCount > m_fNightVisionSwitchOnFXTime)
                m_fNightVisionSwitchOnFXCount = m_fNightVisionSwitchOnFXTime;
            if (!m_bDarknessFilter)
                flashAmt = (50.0f - m_fNightVisionSwitchOnFXCount) / 100.0f;
        }

        if (m_bInfraredVision)
        {
            if (m_fInfraredVisionSwitchOnFXCount > 0.0f)
                m_fInfraredVisionSwitchOnFXCount -= CTimer::GetTimeStep();
            if (m_fInfraredVisionSwitchOnFXCount < 0.0f)
                m_fInfraredVisionSwitchOnFXCount = 0.0f;
            green *= 0.125f;
            red *= 6.0f;
            blue *= 6.0f;
            red.w += m_fInfraredVisionSwitchOnFXCount * 0.017f;
            blue.w += m_fInfraredVisionSwitchOnFXCount * 0.017f;
        }
        else if (m_fInfraredVisionSwitchOnFXCount != m_fNightVisionSwitchOnFXTime)
        {
            if (m_fInfraredVisionSwitchOnFXCount < m_fNightVisionSwitchOnFXTime)
                m_fInfraredVisionSwitchOnFXCount += CTimer::GetTimeStep() * 0.5f;
            if (m_fInfraredVisionSwitchOnFXCount > m_fNightVisionSwitchOnFXTime)
                m_fInfraredVisionSwitchOnFXCount = m_fNightVisionSwitchOnFXTime;
            if (!m_bDarknessFilter)
                flashAmt = (50.0f - m_fInfraredVisionSwitchOnFXCount) / 180.0f;
        }

        if (flashAmt != 0.0f)
        {
            red.x += flashAmt * 2.6f;
            green.y += flashAmt * 2.6f;
            blue.z += flashAmt * 2.6f;
            red.w += flashAmt * 0.4f;
            green.w += flashAmt * 0.4f;
            blue.w += flashAmt * 0.4f;
        }
    }

    if (m_bCCTV)
        CCTV();

    static float pauseAmt;

    if (MobileSettings::Get(MS_Brightness) != 60)
    {
        float brightAmt = MobileSettings::Get(MS_Brightness) - 60.0f;
        if (brightAmt < 0.0f)
        {
            float chAmt = brightAmt / 240.0f + 1.0f;
            red *= chAmt;
            green *= chAmt;
            blue *= chAmt;
        }
        else
        {
            float chAmt = brightAmt / 320.0f;
            red.w += chAmt;
            green.w += chAmt;
            blue.w += chAmt;
        }
    }

    static float camFlash;
    if (CWeapon::ms_bTakePhoto)
        camFlash = 3.0f;
    if (camFlash != 0.0f)
    {
        camFlash = camFlash / 1.9f + -0.06f;
        if (camFlash < 0.0f)
            camFlash = 0.0f;
        red.w += MIN(camFlash, 1.0f);
        green.w += MIN(camFlash, 1.0f);
        blue.w += MIN(camFlash, 1.0f);
    }

    if ((CTimer::m_UserPause | CTimer::m_CodePause) && MobileSettings::Get(MS_DebugCam) == 0)
    {
        pauseAmt = RQMin(pauseAmt + 0.032f, 0.8f);
        red = red * (1.0f - pauseAmt) + RQVector(0.54f, 0.33f, 0.33f, 0.0f) * pauseAmt;
        green = green * (1.0f - pauseAmt) + RQVector(0.33f, 0.54f, 0.33f, 0.0f) * pauseAmt;
        blue = blue * (1.0f - pauseAmt) + RQVector(0.33f, 0.33f, 0.54f, 0.0f) * pauseAmt;
    }
    else
        pauseAmt = 0.0f;

    const bool useContrast = MobileSettings::Get(MS_Visuals) <= 2;
    if (useContrast)
    {
        float mR = red.x + red.y + red.z;
        float mG = green.x + green.y + green.z;
        float mB = blue.x + blue.y + blue.z;
        emu_SetAltRTContrast(mR, mG, mB, red.w, green.w, blue.w);
    }
    else
    {
        emu_SetAltRTGrading(red, green, blue);
        blurAmt += pauseAmt * 3.4f;
        emu_SetAltBlurAmt(blurAmt);
    }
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
        DrawQuadSetUVs(ms_imf.fFrontBufferU1, ms_imf.fFrontBufferV1, ms_imf.fFrontBufferU2, ms_imf.fFrontBufferV1,
                       ms_imf.fFrontBufferU2, ms_imf.fFrontBufferV2, ms_imf.fFrontBufferU1, ms_imf.fFrontBufferV2);
        float n = i;
        float m = shift;
        DrawQuad(-m * n, -m * n, m * n * 2.0f + RsGlobal.screenWidth, m * n * 2.0f + RsGlobal.screenHeight, r, g, b, a,
                 ms_imf.pRasterDrawBuffer);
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
    bool bStencil = true;

    if (RwRasterGetDepth(RwCameraGetRaster(Scene.camera)) == 16)
        bStencil = false;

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
        Int32 debugR = 255;
        Int32 debugG = 0;
        Int32 debugB = 0;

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
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], debugR, debugG, debugB, intensity);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], debugR, debugG, debugB, intensity);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], debugR, debugG, debugB, intensity);
        RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], debugR, debugG, debugB, intensity);
        TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
        TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 2;
        TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 1;
        TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 1;
        TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 2;
        TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
        TempBufferVerticesStored += 4;
        TempBufferIndicesStored += 6;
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
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], renderX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], renderY);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = (float)(scanX + scanSizeX) / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)scanY / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], renderX + renderSizeX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], renderY);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = (float)scanX / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)(scanY + scanSizeY) / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], renderX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], renderY + renderSizeY);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2], RwIm2DGetNearScreenZ());
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 2],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = (float)(scanX + scanSizeX) / RwRasterGetWidth(pRasterFrontBuffer);
            v = (float)(scanY + scanSizeY) / RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], renderX + renderSizeX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 3], renderY + renderSizeY);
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
            TempBufferVerticesStored += 4;
            TempBufferIndicesStored += 6;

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

void CPostEffects::Radiosity(Int32 intensityLimit, Int32 filterPasses, Int32 renderPasses, Int32 intensity)
{
    Int32 i = 0;
    float u, v;
    Int32 downsampleSizeX = m_RadiosityPixelsX;
    Int32 downsampleSizeY = m_RadiosityPixelsY;
    Int32 downsampleSizeLastX;
    Int32 downsampleSizeLastY;
    Int32 finalSizeX;
    Int32 finalSizeY;
    Int32 quadSizeX;
    Int32 quadSizeY;
    Int32 quadPosX = 0;
    Int32 quadPosY = 0;

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pRasterFrontBuffer);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);

    TempBufferVerticesStored = 0;
    if (!m_bRadiosityStripCopyMode)
    {
        RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
        RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
        RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 1.0f, 1.0f);
        RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 1.0f, 1.0f);
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], downsampleSizeX);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], downsampleSizeY);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
    }
    else
    {
        RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
        RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
        RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 1.0f, 1.0f);
        RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 1.0f, 1.0f);
        RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RsGlobal.screenWidth);
        RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RsGlobal.screenHeight);
        RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
        RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                    1.0f / RwCameraGetNearClipPlane(Scene.camera));
    }

    TempBufferVerticesStored = 0;
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);

    if (filterPasses > 0)
    {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);

        for (i = 0; i < filterPasses; i++)
        {
            downsampleSizeLastX = downsampleSizeX;
            downsampleSizeLastY = downsampleSizeY;
            downsampleSizeX /= 2;
            downsampleSizeY /= 2;

            u = m_RadiosityFilterUCorrection / (float)RwRasterGetWidth(pRasterFrontBuffer);
            v = m_RadiosityFilterVCorrection / (float)RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = downsampleSizeLastX / (float)RwRasterGetWidth(pRasterFrontBuffer);
            v = downsampleSizeLastY / (float)RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 1 + downsampleSizeX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 1 + downsampleSizeY);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 255, 255, 255, 255);
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 255, 255, 255, 255);
            TempBufferVerticesStored += 2;
        }
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);

    finalSizeX = downsampleSizeX;
    finalSizeY = downsampleSizeY;

    RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
    RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
    RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
    RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], finalSizeX + 1);
    RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], finalSizeY + 1);
    RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
    RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                1.0f / RwCameraGetNearClipPlane(Scene.camera));
    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], intensityLimit, intensityLimit,
                           intensityLimit, 128);
    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], intensityLimit, intensityLimit,
                           intensityLimit, 128);
    TempBufferVerticesStored += 2;

    // `>= 1`: the strip-mode test after this block repeats `renderPasses > 0` (16 characters before its && at column
    // 23), and the original's second strip test after the non-strip loop only survives if the two compares are
    // separate instructions (docs/symptoms/test-after-a-loop-kept-by-an-and-with-a-repeated-guard.md)
    if (renderPasses >= 1)
    {
        if (TempBufferVerticesStored > 2)
            RwIm2DRenderPrimitive_BUGFIX(rwPRIMTYPETRISTRIP, TempVertexBuffer.m_2d, TempBufferVerticesStored);
        TempBufferVerticesStored = 0;

        if (m_bRadiosityLinearFilter)
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
        else
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERMIPNEAREST);

        quadSizeX = RsGlobal.screenWidth;
        quadSizeY = RsGlobal.screenHeight;

        if (!m_bRadiosityStripCopyMode)
        {
            for (i = 0; i < renderPasses; i++, TempBufferVerticesStored += 2)
            {
                RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
                RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
                RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], quadPosX);
                RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], quadPosY);
                RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
                RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                            1.0f / RwCameraGetNearClipPlane(Scene.camera));

                u = finalSizeX / (float)RwRasterGetWidth(pRasterFrontBuffer);
                v = finalSizeY / (float)RwRasterGetHeight(pRasterFrontBuffer);
                RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
                RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
                RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], quadSizeX);
                RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], quadSizeY);
                RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
                RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                            1.0f / RwCameraGetNearClipPlane(Scene.camera));
                if (m_bRadiosityDebug)
                {
                    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 255, 255, 255, 255);
                    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 255, 255, 255, 255);
                }
                else
                {
                    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0, 0, 0, intensity);
                    RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0, 0, 0, intensity);
                }
            }
        }
    }

    if (renderPasses > 0 && m_bRadiosityStripCopyMode)
    {
        for (i = 0; i < renderPasses; i++)
        {
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored], quadPosX);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored], quadPosY);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0.0f);
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));

            u = finalSizeX / (float)RwRasterGetWidth(pRasterFrontBuffer);
            v = finalSizeY / (float)RwRasterGetHeight(pRasterFrontBuffer);
            RwIm2DVertexSetU(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], u, 1.0f);
            RwIm2DVertexSetV(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], v, 1.0f);
            RwIm2DVertexSetScreenX(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RsGlobal.screenWidth);
            RwIm2DVertexSetScreenY(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], RsGlobal.screenHeight);
            RwIm2DVertexSetScreenZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0.0f);
            RwIm2DVertexSetRecipCameraZ(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1],
                                        1.0f / RwCameraGetNearClipPlane(Scene.camera));
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored], 0, 0, 0, intensity);
            RwIm2DVertexSetIntRGBA(&TempVertexBuffer.m_2d[TempBufferVerticesStored + 1], 0, 0, 0, intensity);
            TempBufferVerticesStored += 2;
        }
    }

    if (TempBufferVerticesStored > 2)
        RwIm2DRenderPrimitive_BUGFIX(rwPRIMTYPETRISTRIP, TempVertexBuffer.m_2d, TempBufferVerticesStored);
    TempBufferVerticesStored = 0;

    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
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

void CPostEffects::SpeedFX(float speed)
{
    bool bDrawFXAsStrips = true;
    bool bLeftView = false;
    bool bRightView = false;
    Int32 stripWidth;
    Int32 numStrips = 1;
    if (TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == 1)
        bLeftView = true;
    if (TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == 2)
        bRightView = true;
    RwRaster *pDrawBuffer;
    Int32 fxLoop, shift, speedFXShake;

    {
        int i;
        for (i = 6; i >= 0; i--)
            if (speed >= FX_SPEED_VARS[i].fSpeedThreshHold)
                break;
        if (i < 0)
            return;
        fxLoop = FX_SPEED_VARS[i].nLoops;
        shift = FX_SPEED_VARS[i].nShift;
        speedFXShake = FX_SPEED_VARS[i].nShake;
    }

    if (bLeftView || bRightView)
    {
        shift = shift / 2;
        speedFXShake = 0;
    }

    if (fxLoop < 1)
        return;

    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();

    float fU1Rand = 0.0f;
    float fV1Rand = 0.0f;
    float fU2Rand = 0.0f;
    float fV2Rand = 0.0f;
    if (speedFXShake > 0)
    {
        float fShakeTweak = 250.0f;
        float fShakeRange = speedFXShake / fShakeTweak;
        float fShakeRangeU = fShakeRange * ms_imf.fFrontBufferU2;
        float fShakeRangeV = fShakeRange * ms_imf.fFrontBufferV2;
        fU1Rand = CGeneral::GetRandomNumberInRange(0.0f, fShakeRangeU);
        fV1Rand = CGeneral::GetRandomNumberInRange(0.0f, fShakeRangeV);
        fU2Rand = fU1Rand;
        fV2Rand = fV1Rand;
    }

    float fShiftTweak = shift;
    float fShiftU = ms_imf.fFrontBufferU2 * fShiftTweak / 400.0f;
    float fShiftV = ms_imf.fFrontBufferV2 * fShiftTweak / 400.0f;
    float fv1uShift = fShiftU;
    float fv1vShift = fShiftV;
    float fv2uShift = -fShiftU;
    float fv2vShift = fShiftV;
    float fv3uShift = -fShiftU;
    float fv3vShift = -fShiftV;
    float fv4uShift = fShiftU;
    float fv4vShift = -fShiftV;

    for (Int32 i = 0; i < fxLoop; i++)
    {
        if (bLeftView)
        {
            fv2uShift = 0.0f;
            fv3uShift = 0.0f;
            fv1vShift = 0.0f;
            fv2vShift = 0.0f;
            fv3vShift = 0.0f;
            fv4vShift = 0.0f;
            fU1Rand = 0.0f;
            fV1Rand = 0.0f;
            fU2Rand = 0.0f;
            fV2Rand = 0.0f;
        }
        if (bRightView)
        {
            fv1uShift = 0.0f;
            fv4uShift = 0.0f;
            fv1vShift = 0.0f;
            fv2vShift = 0.0f;
            fv3vShift = 0.0f;
            fv4vShift = 0.0f;
            fU1Rand = 0.0f;
            fV1Rand = 0.0f;
            fU2Rand = 0.0f;
            fV2Rand = 0.0f;
        }

        // the last v takes the u shake, as in the original
        DrawQuadSetUVs(ms_imf.fFrontBufferU1 + fv1uShift + fU1Rand, ms_imf.fFrontBufferV1 + fv1vShift + fV1Rand,
                       ms_imf.fFrontBufferU2 + fv2uShift - fU2Rand, ms_imf.fFrontBufferV1 + fv2vShift + fV1Rand,
                       ms_imf.fFrontBufferU2 + fv3uShift - fU2Rand, ms_imf.fFrontBufferV2 + fv3vShift - fV2Rand,
                       ms_imf.fFrontBufferU1 + fv4uShift + fU1Rand, ms_imf.fFrontBufferV2 + fv4vShift - fU2Rand);
        DrawQuad(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight, 255, 255, 255, m_SpeedFXAlpha,
                 pRasterFrontBuffer);
        fv1uShift += fShiftU;
        fv1vShift += fShiftV;
        fv2uShift -= fShiftU;
        fv2vShift += fShiftV;
        fv3uShift -= fShiftU;
        fv3vShift -= fShiftV;
        fv4uShift += fShiftU;
        fv4vShift -= fShiftV;
    }

    DrawQuadSetDefaultUVs();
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
