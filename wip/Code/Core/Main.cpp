// Doesn't match yet: 28 of the unit's 32 functions match (with the static initializer). Left:
// - RenderScene (672 bytes) is drafted but 4 bytes longer: the original tests CWeather::UnderWaterness before
//   reloading CMirrors::TypeOfMirror in the first water block, and doesn't fold the second TypeOfMirror == 3 test on
//   the path that already knows it (`movs r0, #3; cmp r0, #3`); ours tests the mirror first and threads the jump.
//   Tried: the conditions swapped, nested ifs, an if/else with two RenderFadingInEntities calls, bUnderWater set by
//   an if.
// - NewTileRendererCB (1136 bytes), TemporaryFPSVisualization (888) and Idle (1084) aren't drafted.
// - ToggleDebugFPS is its own 16-aligned .text input section in the piece (build/split/obj/.../Main.o): check
//   that a compiled unit relinks identically before moving the unit to src/.
#include "Game.h"
#include "Camera.h"
#include "Debug.h"
#include "player.h"
#include "Timer.h"
#include "TimeCycle.h"
#include "../Collision/CollisionPlugin.h"
#include "../Maths/Maths.h"
#include "../Maths/Rect.h"
#include "../Peds/PlayerPed.h"
#include "../Pipes/CarFXRenderer.h"
#include "../Pipes/CustomBuildingRenderer.h"
#include "../Renderer/2DEffect.h"
#include "../Renderer/Draw.h"
#include "../Renderer/clouds.h"
#include "../Renderer/color.h"
#include "../Renderer/font.h"
#include "../Renderer/specialfx.h"
#include "../Renderer/sprite2d.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../RwStuff/setup.h"
#include "../Weapons/Weapon.h"
#include "../skeleton/skeleton.h"
#include "../../RWMBR/SDK/include/mbr/rpskin.h"
#include "../../RWMBR/SDK/plugin/hanim/rphanim.h"
#include "../../RWMBR/SDK/plugin/matfx/rpmatfx.h"
#include "../../RWMBR/SDK/plugin/uvanim/rpuvanim.h"
#include "../../RWMBR/SDK/tool/anim/rtanim.h"
#include "../../RWMBR/SDK/tool/bmp/rtbmp.h"
#include "../../RWMBR/SDK/world/baworld.h"
#include "Pad.h"
#include "Renderer.h"
#include "ropes.h"
#include "user.h"
#include "../Audio/AudioEngine.h"
#include "../Control/darkel.h"
#include "../Control/garages.h"
#include "../Control/pickups.h"
#include "../Control/record.h"
#include "../Control/script.h"
#include "../Effects/fx.h"
#include "../FrontEnd/MobileMenu.h"
#include "../FrontEnd/MobileSettings.h"
#include "../FrontEnd/TouchInterface.h"
#include "../FrontEnd/hud.h"
#include "../FrontEnd/loadingscreen.h"
#include "../Peds/PopCycle.h"
#include "../Objects/BreakObject.h"
#include "../Pipes/PC_PlantsMgr.h"
#include "../Renderer/Shadows.h"
#include "../Renderer/weather.h"
#include "../Vehicles/WaterLevel.h"
#include "../Renderer/Coronas.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/birds.h"
#include "../Renderer/credits.h"
#include "../Renderer/fluff.h"
#include "../Renderer/glass.h"
#include "../Renderer/pointlights.h"
#include "../Renderer/skidmarks.h"
#include "../Renderer/watercannon.h"
#include "../Text/messages.h"
#include "../Vehicles/Heli.h"
#include "../Weapons/WeaponEffects.h"
#include "../../OSWrapper/OS_BASE/OS/OSThread.h"
#include "../../RWMBR/SDK/gl2toes2/emuinternal.h"
#include <stdio.h>
#include <string.h>

// Which headers declare these isn't in the DWARF
extern bool JustLoadedDontFadeInYet;
extern bool StillToFadeOut;
extern uint32 TimeStartedCountingForFade;
extern uint32 TimeToStayFadedBeforeFadeOut;
void CameraSize(RwCamera *camera, RwRect *rect, RwReal viewWindow, RwReal aspectRatio);
void FlushObrsPrintfs();
RwBool NodeNamePluginAttach();
RwBool RpAnimBlendPluginAttach();
RwBool BreakablePluginAttach();
RwBool PipelinePluginAttach();
void DefinedState();
void AsciiToGxtChar(const char *pAscii, GxtChar *pGxt);
uint32 OS_TimeMS();
void emu_GammaSet(bool8 enable);
extern RwBool RwInitialized;
void SecuromStateDisplay();
bool NeedsAmazonDownload();
void ProcessShaderCache();
RwBool Initialise3D(void *param);
void Idle(void *param, bool firstFrame);
void TemporaryFPSVisualization();
void emu_SetCameraPosition(float *pos);
void emu_BindShadowRenderTarget();
void emu_ResolveShadowTarget(float strength);

extern "C" const char *versionString;
const char *versionString = "69XXX6";
extern "C" int extraOffset;
int extraOffset = 25;
extern "C" RwBool SkipAllMPEGs;
RwBool SkipAllMPEGs;
extern "C" bool8 g_bUsingAnimViewer;
bool8 g_bUsingAnimViewer;
extern "C" float gHorZ;
float gHorZ;
extern "C" CRGBA gColourTop;
CRGBA gColourTop;
extern "C" CRGBA gColourBottom;
CRGBA gColourBottom;
extern "C" uint16 version_number;
uint16 version_number;
extern "C" char version_name[64];
char version_name[64];
extern "C" bool gameAlreadyInitialised;
bool gameAlreadyInitialised;

static bool displayFrameRate;

void ToggleDebugFPS()
{
    displayFrameRate = !displayFrameRate;
}

extern "C" unsigned int msCollected[40];
unsigned int msCollected[40];
extern "C" unsigned int curMS;
unsigned int curMS;
extern "C" unsigned int maxIndex;
unsigned int maxIndex;

float Diag_GetFPS()
{
    int totalMS = msCollected[(curMS - 1) % 40] - msCollected[curMS % 40];
    return 39000.0f / totalMS;
}

void DisplayFPS()
{
    GxtChar GxtTempString[200];
    char TempString[200];

    msCollected[curMS++ % 40] = OS_TimeMS();

    CFont::SetBackground(false, false);
    CFont::SetBackgroundColor(CRGBA(0, 0, 0, 128));
    CFont::SetScale(1.12f);
    CFont::SetOrientation(1);
    CFont::SetJustify(false);
    CFont::SetWrapx(640.0f);
    CFont::SetProportional(false);
    CFont::SetFontStyle(1);
    CFont::SetEdge(0);
    CFont::SetColor(CRGBA(255, 255, 255, 255));

    sprintf(TempString, "FPS: %.2f", Diag_GetFPS());
    AsciiToGxtChar(TempString, GxtTempString);
    CFont::PrintString(RsGlobal.screenWidth / 640.0f * 4.0f, RsGlobal.screenHeight / 448.0f * 200.0f, GxtTempString);
}

void IdleThread(void *pData)
{
    while (true)
        ;
}

void CreateIdleThread()
{
}

RwBool RwGrabScreen(RwCamera *camera, RwChar *filename)
{
    char temp[255];
    RwImage *pImage = RsGrabScreen(camera);
    RwBool rt;

    if (pImage)
    {
        strcpy(temp, filename);

        rt = RtBMPImageWrite(pImage, temp) != NULL;

        RwImageDestroy(pImage);

        return rt;
    }
    return FALSE;
}

bool TakeJPegPhoto(RwCamera *pCamera)
{
    return CWeapon::ms_bTakePhoto;
}

bool DoRWStuffStartOfFrame(Int16 TopRed, Int16 TopGreen, Int16 TopBlue, Int16 BottomRed, Int16 BottomGreen,
                           Int16 BottomBlue, Int16 alpha)
{
    CDraw::CalculateAspectRatio();
    CRGBA ColourTop;
    CRGBA ColourBottom;

    CFont::SetAlphaFade(255.0f);

    ColourTop.red = TopRed;
    ColourTop.green = TopGreen;
    ColourTop.blue = TopBlue;
    ColourTop.alpha = alpha;
    ColourBottom.red = BottomRed;
    ColourBottom.green = BottomGreen;
    ColourBottom.blue = BottomBlue;
    ColourBottom.alpha = alpha;

    float ViewWindow = CMaths::Tan(CDraw::GetFOV() * (PI / 360.0f));

    CameraSize(Scene.camera, NULL, ViewWindow, CDraw::GetAspectRatio());

    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);

    RwCameraClear(Scene.camera, (RwRGBA *)&ColourTop, rwCAMERACLEARZ);

    if (!RsCameraBeginUpdate(Scene.camera))
        return false;

    CSprite2d::InitPerFrame();

    if (alpha != 0)
    {
        CSprite2d::DrawRect(CRect(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight), ColourBottom, ColourBottom,
                            ColourTop, ColourTop);
    }

    return true;
}

bool DoRWStuffStartOfFrame_Horizon(Int16 TopRed, Int16 TopGreen, Int16 TopBlue, Int16 BottomRed, Int16 BottomGreen,
                                   Int16 BottomBlue, Int16 alpha)
{
    float ViewWindow = CMaths::Tan(CDraw::GetFOV() * (PI / 360.0f));

    CDraw::CalculateAspectRatio();

    CameraSize(Scene.camera, NULL, ViewWindow, CDraw::GetAspectRatio());

    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);

    CPlayerPed *ped = FindPlayerPed(-1);
    float playerZ = 0.0f;
    if (ped)
        playerZ = ped->GetPosition().z;

    unsigned int flags = rwCAMERACLEARZ;
    if (playerZ > 500.0f || TheCamera.GetPosition().z < 0.1f || (ped && !ped->IsAlive()))
        flags = rwCAMERACLEARIMAGE | rwCAMERACLEARZ;

    CRGBA clearColor(CTimeCycle::GetSkyTopRed(), CTimeCycle::GetSkyTopGreen(), CTimeCycle::GetSkyTopBlue(), 255);

    RwCameraClear(Scene.camera, (RwRGBA *)&clearColor, flags);

    if (!RsCameraBeginUpdate(Scene.camera))
        return false;

    DefinedState();
    TheCamera.UpdateViewMatrix();

    CClouds::RenderSkyPolys();

    return true;
}

void DoFade()
{
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;

    if (JustLoadedDontFadeInYet)
    {
        TimeStartedCountingForFade = CTimer::GetTimeInMilliseconds();
        JustLoadedDontFadeInYet = false;
    }

    if (StillToFadeOut)
    {
        if (CTimer::GetTimeInMilliseconds() - TimeStartedCountingForFade > TimeToStayFadedBeforeFadeOut)
        {
            StillToFadeOut = false;
            TheCamera.Fade(3.0f, 1);
            TheCamera.ProcessFade();
            TheCamera.ProcessMusicFade();
        }
        else
        {
            TheCamera.SetFadeColour(0, 0, 0);
            TheCamera.Fade(0.0f, 0);
            TheCamera.ProcessFade();
        }
    }

    if (CDraw::FadeValue != 0)
    {
        CRGBA FadeColour;
        Int32 FadeVal32;
        CRect ScreenRect;

        if (TheCamera.m_FadeTargetIsSplashScreen)
        {
            FadeColour.red = 0;
            FadeColour.green = 0;
            FadeColour.blue = 0;
            FadeColour.alpha = 0;
        }
        else
        {
            FadeColour.red = CDraw::FadeRed;
            FadeColour.green = CDraw::FadeGreen;
            FadeColour.blue = CDraw::FadeBlue;
            FadeColour.alpha = CDraw::FadeValue;
        }

        ScreenRect.left = -5.0f;
        ScreenRect.right = RsGlobal.screenWidth + 5;
        ScreenRect.top = -5.0f;
        ScreenRect.bottom = RsGlobal.screenHeight + 5;

        CSprite2d::DrawRect(ScreenRect, FadeColour);
    }
}

void PrintMetrics()
{
}

void DoRWStuffEndOfFrame(bool fromIdle)
{
    CDebug::DebugDisplayTextBuffer();

    FlushObrsPrintfs();

    RwCameraEndUpdate(Scene.camera);

    if (!fromIdle)
        RsCameraShowRaster(Scene.camera);
}

RwBool PluginAttach()
{
    if (!RpWorldPluginAttach())
        return FALSE;

    if (!RpSkinPluginAttach())
        return FALSE;

    if (!RtAnimInitialize())
        return FALSE;

    if (!RpHAnimPluginAttach())
        return FALSE;

    if (!NodeNamePluginAttach())
        return FALSE;

    if (!CVisibilityPlugins::PluginAttach())
        return FALSE;

    if (!RpAnimBlendPluginAttach())
        return FALSE;

    if (CTxdStore::PluginAttach() != TRUE)
        return FALSE;

    if (!RpMatFXPluginAttach())
        return FALSE;

    if (!RpUVAnimPluginAttach())
        return FALSE;

    if (!CCustomBuildingRenderer::PluginAttach())
        return FALSE;

    if (!CCarFXRenderer::RegisterPlugins())
        return FALSE;

    if (!BreakablePluginAttach())
        return FALSE;

    if (CCollisionPlugin::PluginAttach() != TRUE)
        return FALSE;

    if (C2dEffect::PluginAttach() != TRUE)
        return FALSE;

    if (!PipelinePluginAttach())
        return FALSE;

    return TRUE;
}

static void Terminate3D(void *param)
{
    CGame::ShutdownRenderWare();

    RsRwTerminate();
}

char *GetLevelSplashScreen(int32 level)
{
    static char *splashScreens[4] = {NULL, "splash1", "splash2", "splash3"};

    return splashScreens[level];
}

void LoadingScreen(const char *pMsg, const char *pMsg2, const char *pSplashName)
{
    if (pMsg)
        CLoadingScreen::SetLoadingBarMsg(pMsg, pMsg2);

    CLoadingScreen::NewChunkLoaded();
}

void PrintRwUsageInfo()
{
    int32 line;
}

void MemoryCardVersionCheck()
{
}

void TheGame()
{
    CTimer::Initialise();

    CGame::Initialise("DATA\\GTA.DAT");

    LoadingScreen("Starting Game", NULL, NULL);
}

void RenderScene(bool setCamPos)
{
    if (setCamPos == true)
        emu_SetCameraPosition((float *)&TheCamera.GetPosition());

    bool bUnderWater = CWeather::UnderWaterness > 0.0f;

    float gBufferFixAmount;

    float smallestZUnit;

    {
        float zFix;
        float clipNearOld = RwCameraGetNearClipPlane(Scene.camera);
        float clipFarOld = RwCameraGetFarClipPlane(Scene.camera);
        float n = (clipFarOld - clipNearOld) * (1.0f / 16384.0f);

        RwCameraEndUpdate(Scene.camera);
        RwCameraSetNearClipPlane(Scene.camera, clipNearOld + n);
        RwCameraBeginUpdate(Scene.camera);

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);

        if (CMirrors::TypeOfMirror == 0)
        {
            CMovingThings::Render_BeforeClouds();
            CClouds::Render();
        }

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *)rwSHADEMODEGOURAUD);

        if (CMirrors::TypeOfMirror != 3)
            CCarFXRenderer::PreRenderUpdate();

        CRenderer::RenderRoads();

        if (CMirrors::TypeOfMirror != 3)
            CCoronas::RenderReflections();

        CRenderer::RenderEverythingBarRoads();

        if (CMirrors::TypeOfMirror != 3)
        {
            CRenderer::RenderFadingInUnderwaterEntities();

            if (!bUnderWater && CMirrors::TypeOfMirror != 3)
            {
                RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
                CWaterLevel::RenderWater();
                RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
            }
        }

        if (CMirrors::TypeOfMirror != 3 || MobileSettings::Get(MS_CarReflections) == 3)
            CRenderer::RenderFadingInEntities();

        g_breakMan.Render(false);

        if (!CMirrors::bRenderingReflection)
        {
            CShadows::UpdateStaticShadows();

            if (MobileSettings::Get(MS_Shadows) == 2)
                emu_BindShadowRenderTarget();

            if (MobileSettings::Get(MS_Shadows) != 0)
            {
                CShadows::RenderStaticShadows(false);
                CShadows::RenderStoredShadows(false);

                if (MobileSettings::Get(MS_Shadows) == 2)
                    emu_ResolveShadowTarget(CTimeCycle::GetShadowStrength() / 255.0f * 0.45f);
            }

            CShadows::RenderStaticShadows(true);
            CShadows::RenderStoredShadows(true);
        }

        g_breakMan.Render(true);

        if (CMirrors::TypeOfMirror != 3)
            CPlantMgr::Render();

        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

        if (CMirrors::TypeOfMirror == 0)
        {
            CClouds::RenderBottomFromHeight();
            CWeather::RenderRainStreaks();
        }

        if (MobileSettings::Get(MS_Visuals) == 3)
            CCoronas::RenderSunReflection();

        if (!bUnderWater && CMirrors::TypeOfMirror != 3)
        {
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
            CWaterLevel::RenderWater();
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
        }
    }
}

void RenderDebugShit()
{
}

void RenderEffects()
{
    if (MobileSettings::Get(MS_Visuals) >= 2)
        CBirds::Render();

    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSWRAP);

    if (MobileSettings::Get(MS_Visuals) >= 1)
        CSkidmarks::Render();

    CRopes::Render();

    if (MobileSettings::Get(MS_Visuals) >= 1)
        CGlass::Render();

    CMovingThings::Render();

    CVisibilityPlugins::RenderReallyDrawLastObjects();

    CCoronas::Render();

    g_fx.Render(TheCamera.m_pRwCamera, false);

    CWaterCannons::Render();

    if (CHeli::GetNumberOfHeliSearchLights() || CTheScripts::GetNumberOfSearchLights())
    {
        CHeli::Pre_SearchLightCone();
        CHeli::RenderAllHeliSearchLights();
        CTheScripts::RenderAllSearchLights();
        CHeli::Post_SearchLightCone();
    }

    CWeaponEffects::Render();

    if (!CPad::GetPad(0)->IsDisabled())
        FindPlayerPed(-1)->DrawTriangleForMouseRecruitPed();

    CSpecialFX::Render();
    CVehicleRecording::Render();

    CPointLights::RenderFogEffect();

    CRenderer::RenderFirstPersonVehicle();

    CPostEffects::MobileRender();
}

void Render2dStuff()
{
    if (emu_IsAltRenderTarget())
        emu_FlushAltRenderTarget();

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);

    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

    CPopCycle::Display();

    CPickups::RenderPickUpText();

    if (TheCamera.m_WideScreenOn)
    {
        TheCamera.DrawBordersForWideScreen();
    }

    AudioEngine.DisplayRadioStationName();

    CHud::Draw();

    CTouchInterface::DrawAll(false);

    emu_GammaSet(true);

    CSpecialFX::Render2DFXs();
    CUserDisplay::OnscnTimer.ProcessForDisplay();
    CMessages::Display(true);
    CDarkel::DrawMessages();
    CGarages::PrintMessages();
    CFont::RenderFontBuffer();

    emu_GammaSet(false);

    if (CPlayerPed::bDebugTargetting)
    {
        FindPlayerPed(-1)->DisplayTargettingDebug();
    }

    if (CPlayerPed::bDebugTapToTarget)
    {
        FindPlayerPed(-1)->HandleTapToTarget(0.0f, 0.0f, true);
    }
}

void RenderMenus()
{
    if (emu_IsAltRenderTarget())
        emu_FlushAltRenderTarget();

    if (gMobileMenu.IsActive())
        gMobileMenu.Render();
}

void Render2dStuffAfterFade()
{
    CHud::DrawAfterFade();

    TemporaryFPSVisualization();

    emu_GammaSet(true);

    CMessages::Display(false);
    CFont::RenderFontBuffer();
    CCredits::Render();

    emu_GammaSet(false);
}

extern "C" bool pumpHack;
bool pumpHack;
extern "C" int skipFrame;
int skipFrame;

void Pump_SwapBuffers()
{
    if (CDraw::FadeValue && RwInitialized)
    {
        pumpHack = true;
        Idle((void *)1, false);
        pumpHack = false;
    }
}

void FrontendIdle()
{
    CDraw::CalculateAspectRatio();
    CTimer::Update();
    CSprite2d::SetRecipNearClip();
    CSprite2d::InitPerFrame();
    CFont::InitPerFrame();
    CPad::UpdatePads();

    gMobileMenu.Update();

    if (RsGlobal.quit)
        return;

    OS_ThreadSleep(16000);

    if (!NeedsAmazonDownload())
        AudioEngine.Service();

    float ViewWindow = CMaths::Tan(CDraw::GetFOV() * (PI / 360.0f));
    CameraSize(Scene.camera, NULL, ViewWindow, CDraw::GetAspectRatio());
    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
    RwCameraClear(Scene.camera, (RwRGBA *)&gColourTop, rwCAMERACLEARZ);
    if (!RsCameraBeginUpdate(Scene.camera))
        return;

    DefinedState();

    gMobileMenu.Render();

    SecuromStateDisplay();

    DoFade();
    Render2dStuffAfterFade();
    CFont::RenderFontBuffer();
    DoRWStuffEndOfFrame(false);
}

void InitialiseGame()
{
    char *MultiPlayerMapDatFiles[8];

    ProcessShaderCache();

    CGame::Initialise("DATA\\GTA.DAT");

    AudioEngine.Restart();

    if (gMobileMenu.WantsToLoad)
    {
        gMobileMenu.m_WantsToRestartGame = true;
    }
}

RsEventStatus AppEventHandler(RsEvent event, void *param)
{
    static bool firstFrame;

    if (event != rsIDLE)
        firstFrame = false;

    switch (event)
    {
    case rsINITIALIZE:
        CGame::InitialiseOnceBeforeRW();
        return RsInitialize() ? rsEVENTPROCESSED : rsEVENTERROR;

    case rsCAMERASIZE:
    {
        float ViewWindow = CMaths::Tan(CDraw::GetFOV() * (PI / 360.0f));
        CameraSize(Scene.camera, (RwRect *)param, ViewWindow, 4.0f / 3.0f);
        return rsEVENTPROCESSED;
    }

    case rsRWINITIALIZE:
    {
        RwBool rt = Initialise3D(param);
        return rt ? rsEVENTPROCESSED : rsEVENTERROR;
    }

    case rsRWTERMINATE:
        Terminate3D(param);
        return rsEVENTPROCESSED;

    case rsTERMINATE:
        CGame::FinalShutdown();
        return rsEVENTPROCESSED;

    case rsPLUGINATTACH:
        return PluginAttach() ? rsEVENTPROCESSED : rsEVENTERROR;

    case rsIDLE:
        Idle(param, !firstFrame);
        firstFrame = true;
        return rsEVENTPROCESSED;

    case rsFRONTENDIDLE:
        FrontendIdle();
        return rsEVENTPROCESSED;

    default:
        return rsEVENTNOTPROCESSED;
    }
}
