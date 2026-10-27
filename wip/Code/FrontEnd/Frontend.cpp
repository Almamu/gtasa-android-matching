// Not matching yet: DrawStandardMenus (9 KB), ProcessMenuOptions, ProcessFileActions, DrawWindowedText and the static
// initializer (CloudColor, FrontEndMenuManager and its atexit) aren't drafted. SwitchToNewScreen follows the line
// table but is 300 bytes against 320 (its block layout differs); ProcessUserInput has the original's flow and differs
// only in register allocation (the original keeps LeftRight in r8 from the prologue). The rest match.
#include "Frontend.h"
#include "CloudSaves.h"
#include "Menus.h"
#include "hud_colour.h"
#include "MobileMenu.h"
#include "../Audio/AEAudioUtility.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Camera.h"
#include "../Core/Game.h"
#include "../Core/Pad.h"
#include "../Core/Renderer.h"
#include "../Core/fileMgr.h"
#include "../Maths/Maths.h"
#include "../Core/localisation.h"
#include "../Effects/fx.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/sprite2d.h"
#include "../skeleton/skeleton.h"
#include "../Renderer/color.h"
#include "../Renderer/font.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/setup.h"
#include "../SaveLoad/pcsave.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include "../../OSWrapper/OS_BASE/OS/OSSystem.h"

// defined in the GL ES emulation (gl2toes2/EmuRenderTarget.cpp)
int emu_IsAltRenderTarget();
void emu_FlushAltRenderTarget();
void emu_SetAltRenderTarget(int width, int height);
// defined in RwStuff/handy.cpp
void DefinedState2d();
// defined in the OS wrapper
void OS_ServiceOpenLink(const char *pURL);
bool IsPlayingGame();

CRGBA CloudColor(0x4c, 0xc4, 0xe8, 0xff);
CMousePointerStateHelper MousePointerStateHelper;
bool SaveGameFromMenu;
CMenuManager FrontEndMenuManager;
bool gbModelViewer;
bool bSaveSettings;

char *FrontEndFilenames[25][2] = {
    {"arrow", "arrowA"},
    {"radio_playback", ""},
    {"radio_krose", ""},
    {"radio_KDST", ""},
    {"radio_bounce", ""},
    {"radio_SFUR", ""},
    {"radio_RLS", ""},
    {"radio_RADIOX", ""},
    {"radio_csr", ""},
    {"radio_kjah", ""},
    {"radio_mastersounds", ""},
    {"radio_WCTR", ""},
    {"radio_TPLAYER", ""},
    {"back2", ""},
    {"back3", ""},
    {"back4", ""},
    {"back5", ""},
    {"back6", ""},
    {"back7", ""},
    {"back8", ""},
    {"map", ""},
    {"back8_top", ""},
    {"back8_right", ""},
    {"mouse", "mousea"},
    {"crosshair", "crosshaira"},
};

CMenuManager::CMenuManager()
{
    m_DeleteAllBoundControls = false;
    m_DeleteAllNextDefine = false;
    m_PrefsSubSystem = 0;
    SetDefaultPreferences(4);
    SetDefaultPreferences(37);
    pControlEdit = NULL;
    OS_Language = 0;
    m_PrefsLastUserTrackID = 0;
    ListSelection = 0;
    m_MainMenu = true;
    MousePosX = WinMousePosX;
    MousePosY = WinMousePosY;
    oldMousePosX = 0;
    oldMousePosY = 0;
    DisplayTheMouse = false;
    MouseInBounds = 16;
    bPauseWhenInWidescreen = false;
    SetDefaultPreferences(3);
    SetDefaultPreferences(27);
    m_PrefsRadioStation = CAEAudioUtility::GetRandomNumberInRange(1, 13);
    m_KeyPressedCode = -1;
    bFrontEnd_ReloadObrTxtGxt = false;
    m_PrefsLanguage = LANGUAGE_ENGLISH;
    m_PrefsKeyboardLanguage = LANGUAGE_ENGLISH;
    m_previousLanguage = LANGUAGE_ENGLISH;
    m_SystemLanguage = LANGUAGE_ENGLISH;
    m_PrefsUseVibration = true;
    m_DisplayControllerOnFoot = false;
    m_UseDebugScripts = false;
    m_PrefsMarketing = false;
}

CMenuManager::~CMenuManager()
{
    UnloadTextures();
}

void CMenuManager::Initialise()
{
    bSaveSettings = false;
    emu_SetAltRenderTarget(OS_ScreenGetWidth(), OS_ScreenGetHeight());
    TimeToStopPadShaking = 0;
    CurrentOption = 0;
    gMobileMenu.SelectedSlot = 0;
    BriefDisplay = 3;
    CPad::StopPadsShaking();
    // FAKEMATCH (#562): the line table has oldMousePosX first (274, 275); written that way, the two stores come out swapped
    oldMousePosY = 0;
    oldMousePosX = 0;
    InOptionsMenu = true;
    CurrentScreen = 43;
    DisplayTheMouse = false;
    m_PrefsRadioStation = AudioEngine.GetCurrentRadioStationID();
    CFileMgr::SetDir("");
    PcSaveHelper.PopulateSlotInfo();
    CTimer::StartUserPause();
}

void CMenuManager::LoadAllTextures()
{
    if (TexturesLoaded)
        return;

    CTimer::Stop();
    CStreaming::MakeSpaceFor(0x21000);
    CStreaming::ImGonnaUseStreamingMemory();
    CGame::TidyUpMemory(false, true);
    CTxdStore::PushCurrentTxd();
    int32 txdSlot = CTxdStore::FindTxdSlot("frontend1");
    if (txdSlot == -1)
        txdSlot = CTxdStore::AddTxdSlot("frontend1", "txd", false);
    CTxdStore::LoadTxd(txdSlot, "MODELS\\FRONTEN1.TXD");
    CTxdStore::AddRef(txdSlot);
    CTxdStore::SetCurrentTxd(txdSlot, NULL);
    for (int i = 0; i < 13; i++)
    {
        FrontEndSprites[i].SetTexture(FrontEndFilenames[i][0], FrontEndFilenames[i][1]);
        FrontEndSprites[i].SetAddressing(rwTEXTUREADDRESSCLAMP);
    }
    CTxdStore::PopCurrentTxd();
    CStreaming::IHaveUsedStreamingMemory();

    CStreaming::MakeSpaceFor(0x3000);
    CStreaming::ImGonnaUseStreamingMemory();
    CGame::TidyUpMemory(false, true);
    CTxdStore::PushCurrentTxd();
    txdSlot = CTxdStore::FindTxdSlot("frontend_pc");
    if (txdSlot == -1)
        txdSlot = CTxdStore::AddTxdSlot("frontend_pc", "txd", false);
    CTxdStore::LoadTxd(txdSlot, "MODELS/FRONTEN_pc.TXD");
    CTxdStore::AddRef(txdSlot);
    CTxdStore::SetCurrentTxd(txdSlot, NULL);
    for (int i = 23; i < 25; i++)
    {
        FrontEndSprites[i].SetTexture(FrontEndFilenames[i][0], FrontEndFilenames[i][1]);
        FrontEndSprites[i].SetAddressing(rwTEXTUREADDRESSCLAMP);
    }
    CTxdStore::PopCurrentTxd();
    CStreaming::IHaveUsedStreamingMemory();

    CStreaming::MakeSpaceFor(0x4c000);
    CStreaming::ImGonnaUseStreamingMemory();
    CTxdStore::PushCurrentTxd();
    txdSlot = CTxdStore::FindTxdSlot("frontend2");
    if (txdSlot == -1)
        txdSlot = CTxdStore::AddTxdSlot("frontend2", "txd", false);
    CTxdStore::LoadTxd(txdSlot, "MODELS\\FRONTEN2.TXD");
    CTxdStore::AddRef(txdSlot);
    CTxdStore::SetCurrentTxd(txdSlot, NULL);
    for (int i = 13; i < 21; i++)
    {
        FrontEndSprites[i].SetTexture(FrontEndFilenames[i][0], FrontEndFilenames[i][1]);
        FrontEndSprites[i].SetAddressing(rwTEXTUREADDRESSCLAMP);
    }
    CTxdStore::PopCurrentTxd();
    CStreaming::IHaveUsedStreamingMemory();

    TexturesLoaded = true;
    CTimer::Update();
}

void CMenuManager::UnloadTextures()
{
    if (!TexturesLoaded)
        return;

    SwapTexturesRound(false);
    int32 txdSlot = CTxdStore::FindTxdSlot("frontend1");
    for (int i = 0; i < 13; i++)
        FrontEndSprites[i].Delete();
    CTxdStore::RemoveTxd(txdSlot);

    txdSlot = CTxdStore::FindTxdSlot("frontend_pc");
    for (int i = 23; i < 25; i++)
        FrontEndSprites[i].Delete();
    CTxdStore::RemoveTxd(txdSlot);

    txdSlot = CTxdStore::FindTxdSlot("frontend2");
    for (int i = 13; i < 21; i++)
        FrontEndSprites[i].Delete();
    CTxdStore::RemoveTxd(txdSlot);

    TexturesLoaded = false;
}

void CMenuManager::SwapTexturesRound(bool8 loadMap)
{
    static bool8 TexturesSwapped;
    if (TexturesSwapped == loadMap)
        return;
    TexturesSwapped = loadMap;

    if (loadMap || !CTxdStore::FindTxdSlot("frontend3"))
    {
        int32 txdSlot = CTxdStore::FindTxdSlot("frontend2");
        for (int i = 13; i < 21; i++)
            FrontEndSprites[i].Delete();
        CTxdStore::RemoveTxd(txdSlot);

        CStreaming::MakeSpaceFor(0x6800);
        CStreaming::ImGonnaUseStreamingMemory();
        CTxdStore::PushCurrentTxd();
        txdSlot = CTxdStore::FindTxdSlot("frontend3");
        if (txdSlot == -1)
            txdSlot = CTxdStore::AddTxdSlot("frontend3", "txd", false);
        CTxdStore::LoadTxd(txdSlot, "MODELS/FRONTEN3.TXD");
        CTxdStore::AddRef(txdSlot);
        CTxdStore::SetCurrentTxd(txdSlot, NULL);
        for (int i = 21; i < 23; i++)
        {
            FrontEndSprites[i].SetTexture(FrontEndFilenames[i][0], FrontEndFilenames[i][1]);
            FrontEndSprites[i].SetAddressing(rwTEXTUREADDRESSCLAMP);
        }
    }
    else
    {
        int32 txdSlot = CTxdStore::FindTxdSlot("frontend3");
        for (int i = 21; i < 23; i++)
            FrontEndSprites[i].Delete();
        CTxdStore::RemoveTxd(txdSlot);

        CStreaming::MakeSpaceFor(0x4c000);
        CStreaming::ImGonnaUseStreamingMemory();
        CTxdStore::PushCurrentTxd();
        txdSlot = CTxdStore::FindTxdSlot("frontend2");
        if (txdSlot == -1)
            txdSlot = CTxdStore::AddTxdSlot("frontend2", "txd", false);
        CTxdStore::LoadTxd(txdSlot, "MODELS/FRONTEN2.TXD");
        CTxdStore::AddRef(txdSlot);
        CTxdStore::SetCurrentTxd(txdSlot, NULL);
        for (int i = 13; i < 21; i++)
        {
            FrontEndSprites[i].SetTexture(FrontEndFilenames[i][0], FrontEndFilenames[i][1]);
            FrontEndSprites[i].SetAddressing(rwTEXTUREADDRESSCLAMP);
        }
    }
    CTxdStore::PopCurrentTxd();
    CStreaming::IHaveUsedStreamingMemory();
}

void CMenuManager::InitialiseChangedLanguageSettings(bool ReInitControls)
{
    if (bFrontEnd_ReloadObrTxtGxt)
    {
        bFrontEnd_ReloadObrTxtGxt = false;
        CTimer::Stop();
        char szMissionText[8];
        TheText.GetNameOfLoadedMissionText(szMissionText);
        if (CGame::bMissionPackGame)
            TheText.Load(true);
        else
            TheText.Load(false);
        if (szMissionText[0])
            TheText.LoadMissionText(szMissionText);
        CTimer::Update();

        if (m_SystemLanguage != LANGUAGE_FRENCH && m_SystemLanguage != LANGUAGE_GERMAN)
        {
            switch (m_PrefsLanguage)
            {
            case LANGUAGE_ENGLISH:
                CLocalisation::SetNormalGame();
                break;
            case LANGUAGE_FRENCH:
                CLocalisation::SetFrenchGame();
                break;
            case LANGUAGE_GERMAN:
            case LANGUAGE_ITALIAN:
            case LANGUAGE_SPANISH:
                CLocalisation::SetNormalGame();
                break;
            case LANGUAGE_RUSSIAN:
                CFont::AddRussianTexture();
                break;
            case LANGUAGE_JAPANESE:
                CFont::AddJapaneseTexture();
                break;
            }
        }
        if (m_PrefsLanguage != LANGUAGE_RUSSIAN && m_PrefsLanguage != LANGUAGE_JAPANESE &&
            m_PrefsLanguage != LANGUAGE_KOREAN)
            CFont::AddEFIGSFont();
        if (m_SystemLanguage == LANGUAGE_FRENCH)
            CLocalisation::SetFrenchGame();
        if (ReInitControls == true)
            ControlsManager.ReinitControls();
    }
}

void CMenuManager::DrawFrontEnd()
{
    if (emu_IsAltRenderTarget())
        emu_FlushAltRenderTarget();
    SCCloudSaveStateUpdate();
    CFont::SetAlphaFade(255.0f);
    CSprite2d::InitPerFrame();
    CFont::InitPerFrame();
    DefinedState2d();
    SetFrontEndRenderStates();
    MenuIsAbleToQuit = true;
    if (AudioEngine.IsRadioRetuneInProgress())
        MenuIsAbleToQuit = false;
    if (CurrentScreen == 43)
        CurrentScreen = m_MainMenu ? 34 : 42;
    if (CurrentOption == 0 && aScreens[CurrentScreen].m_aEntries[0].m_nAction == 1)
        CurrentOption = 1;
    DrawBackground();
}

void CMenuManager::DrawBackground()
{
    if (!TexturesLoaded)
        return;

    CSprite2d::DrawRect(CRect(-5.0f, -5.0f, RsGlobal.screenWidth + 5, RsGlobal.screenHeight + 5), CRGBA(0, 0, 0, 255));

    if (CurrentScreen == 34)
    {
        GxtChar outputString[256];
        AsciiToGxtChar("v1.01", outputString);
        CFont::SetScale(StretchY(0.5f));
        CFont::SetColor(CRGBA(255, 255, 255, 100));
        CFont::PrintStringFromBottom(StretchX(590.0f), RsGlobal.screenHeight - StretchY(10.0f), outputString);
    }

    switch (CurrentScreen)
    {
    case 39:
        DrawControllerSetupScreen();
        break;
    case 44:
        DrawQuitGameScreen();
        break;
    default:
        DrawStandardMenus(true);
        break;
    }

    if (DisplayWarningScreenForUnboundControls)
    {
        static UInt32 LastFrame = GETTIMEINMILLISECONDS();
        static bool8 GetNewTime;
        if (GetNewTime == true)
        {
            GetNewTime = false;
            LastFrame = GETTIMEINMILLISECONDS();
        }

        switch (DisplayWarningScreenForUnboundControls)
        {
        case 1:
            MessageScreen("FEC_ER3", false, false);
            break;
        case 2:
            MessageScreen("FEC_ER2", false, false);
            break;
        default:
            MessageScreen("FEC_ERI", false, false);
            break;
        }

        CFont::RenderFontBuffer();
        if (GETTIMEINMILLISECONDS() - LastFrame > 7000 ||
            (CPad::GetPad(0)->GetEscapeJustDown() == true && GETTIMEINMILLISECONDS() - LastFrame > 1000))
        {
            DisplayWarningScreenForUnboundControls = false;
            GetNewTime = true;
        }
    }
    else if (DisplayWarningScreenForUserTrackScanning)
    {
        static UInt32 LastFrame = GETTIMEINMILLISECONDS();
        static bool8 GetNewTime;
        MessageScreen("FEA_SMP", false, false);

        static int anim_x = 320;
        static bool8 dir;
        if (CTimer::m_FrameCounter & 4)
        {
            anim_x -= dir ? 1 : -1;
            if (anim_x >= 370)
                dir = true;
            else if (anim_x <= 270)
                dir = false;
        }
        CSprite2d::DrawRect(CRect(StretchX(270.0f), StretchY(245.0f), StretchX(375.0f), StretchY(250.0f)),
                            CRGBA(50, 50, 50, 255));
        CSprite2d::DrawRect(CRect(StretchX(anim_x), StretchY(245.0f), StretchX(anim_x + 5), StretchY(250.0f)),
                            CRGBA(225, 225, 225, 255));
        CFont::RenderFontBuffer();
        ResetHelperText();
        if (!GetNewTime)
            GetNewTime = true;
    }
}

void CMenuManager::PrintRadioStationList()
{
    for (uint8 c = 1; c < 13; c++)
    {
        if (c != m_PrefsRadioStation)
            FrontEndSprites[c].Draw(StretchX(47 * c - 3), StretchY(300.0f), StretchX(35.0f), StretchY(35.0f),
                                    CRGBA(255, 255, 255, 30));
    }
    if (m_PrefsRadioStation > 0 && m_PrefsRadioStation < 13)
        FrontEndSprites[m_PrefsRadioStation].Draw(StretchX(47 * m_PrefsRadioStation - 15), StretchY(290.0f),
                                                  StretchX(60.0f), StretchY(60.0f), CRGBA(255, 255, 255, 255));
}

void CMenuManager::PrintStats()
{
}

void CMenuManager::PrintMap()
{
}

void CMenuManager::PrintBrief()
{
}

Int32 CMenuManager::DisplaySlider(float ScreenX, float ScreenY, float StartHeight, float EndHeight, float Length,
                                  float Value, int seg_size)
{
    const int32 SEGMENTS_IN_SLIDER = 16;
    int32 SLIDER_BAR_WIDTH = seg_size;
    Int32 xpos_value = 0;
    CRGBA Colour;
    for (Int32 Segment = 0; Segment < SEGMENTS_IN_SLIDER; Segment++)
    {
        float BarX = Segment * Length / SEGMENTS_IN_SLIDER + ScreenX;
        float BarHeight = (Segment * EndHeight + (SEGMENTS_IN_SLIDER - Segment) * StartHeight) / SEGMENTS_IN_SLIDER;
        if (Segment / (float)SEGMENTS_IN_SLIDER + 1.0f / (SEGMENTS_IN_SLIDER * 2) < Value)
        {
            Colour = CRGBA(172, 203, 241, 255);
            xpos_value = BarX;
        }
        else
            Colour = CRGBA(74, 90, 107, 255);
        CSprite2d::DrawRect(
            CRect(BarX + StretchX(2.0f), (MAX(StartHeight, EndHeight) + ScreenY) - BarHeight + StretchY(2.0f),
                  BarX + SLIDER_BAR_WIDTH + StretchX(2.0f), (MAX(StartHeight, EndHeight) + ScreenY) + StretchY(2.0f)),
            CRGBA(0, 0, 0, 200));
        CSprite2d::DrawRect(CRect(BarX, (MAX(StartHeight, EndHeight) + ScreenY) - BarHeight, BarX + SLIDER_BAR_WIDTH,
                                  (MAX(StartHeight, EndHeight) + ScreenY)),
                            Colour);
    }
    return xpos_value;
}

void CMenuManager::JumpToGenericMessageScreen(int8 NewScreen, const char *HeadingText, const char *ErrorText)
{
    SwitchToNewScreen(NewScreen);
    if (NewScreen == 20)
        aScreens[CurrentScreen].m_aEntries[1].m_nTargetMenu = 1;
    else if (NewScreen == 21)
        aScreens[CurrentScreen].m_aEntries[1].m_nTargetMenu = 16;
    strncpy(aScreens[CurrentScreen].m_szTitle, HeadingText, 8);
    strncpy(aScreens[CurrentScreen].m_aEntries[0].m_szName, ErrorText, 8);
}

void CMenuManager::ChangeLanguage(int8 newLang)
{
    m_PrefsLanguage = newLang;
    bFrontEnd_ReloadObrTxtGxt = true;
}

void CMenuManager::Process()
{
    InitialiseChangedLanguageSettings(false);
    UserInput();
    ProcessFileActions();
    if (CurrentScreen == 50)
    {
        OS_ServiceOpenLink("http://www.rockstarwarehouse.com/");
        CurrentScreen = 43;
    }
}

void CMenuManager::ProcessUserInput(bool8 GoDownMenu, bool8 GoUpMenu, bool8 EnterMenuOption, bool8 GoBackOneMenu,
                                    Int8 LeftRight)
{
    if (CurrentScreen == 44)
        return;
    if (CheckRedefineControlInput())
        return;

    Int32 old_CurrentOption = CurrentOption;
    if (GetNumberOfMenuOptions() > 1 && GoDownMenu)
    {
        if (CurrentScreen != 5)
            CurrentOption++;
        while (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction == 20)
            CurrentOption++;
        if (CurrentOption > 11 || aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction == 0)
            CurrentOption = aScreens[CurrentScreen].m_aEntries[0].m_nAction == 1 ? 1 : 0;
    }

    if (GetNumberOfMenuOptions() > 1 && GoUpMenu)
    {
        Int32 starting_option = aScreens[CurrentScreen].m_aEntries[0].m_nAction == 1 ? 1 : 0;
        if (CurrentOption > starting_option)
        {
            do
                CurrentOption--;
            while (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction == 20);
        }
        else
        {
            while (CurrentOption < 11 && aScreens[CurrentScreen].m_aEntries[CurrentOption + 1].m_nAction != 0)
                CurrentOption++;
            while (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction == 20)
                CurrentOption--;
        }
    }

    if (EnterMenuOption)
    {
        if (CurrentScreen == 39)
        {
            m_bJustEnteredOption = true;
            m_EditingControlOptions = true;
            pControlEdit = &m_KeyPressedCode;
            MouseInBounds = 16;
        }
        ProcessMenuOptions(0, &GoBackOneMenu, EnterMenuOption);
    }

    if (LeftRight)
    {
        if (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_Unknown9 == 15)
        {
            ProcessMenuOptions(LeftRight, &GoBackOneMenu, false);
            CheckSliderMovement(LeftRight);
        }
    }
}

void CMenuManager::SwitchMenuOnAndOff()
{
}

void CMenuManager::DoSettingsBeforeStartingAGame()
{
}

float CMenuManager::StretchX(float x)
{
    if (RsGlobal.screenWidth == 640)
        return x;
    else
    {
        float new_size = x / 640.0f * RsGlobal.screenWidth;
        return new_size;
    }
}

float CMenuManager::StretchY(float y)
{
    if (RsGlobal.screenHeight == 448)
        return y;
    else
    {
        float new_size = y / 448.0f * RsGlobal.screenHeight;
        return new_size;
    }
}

void CMenuManager::CheckSliderMovement(int8 LeftRight)
{
    switch (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction)
    {
    case 28:
        m_PrefsMusicVolume += LeftRight * 4;
        if (m_PrefsMusicVolume < 0)
            m_PrefsMusicVolume = 0;
        if (m_PrefsMusicVolume > 64)
            m_PrefsMusicVolume = 64;
        AudioEngine.SetMusicMasterVolume(m_PrefsMusicVolume);
        break;
    case 29:
        m_PrefsSfxVolume += LeftRight * 4;
        if (m_PrefsSfxVolume < 0)
            m_PrefsSfxVolume = 0;
        if (m_PrefsSfxVolume > 64)
            m_PrefsSfxVolume = 64;
        AudioEngine.SetEffectsMasterVolume(m_PrefsSfxVolume);
        break;
    case 64:
        m_PrefsLOD += LeftRight > 0 ? 0.0546875f : -0.0546875f;
        if (m_PrefsLOD > 1.75f)
            m_PrefsLOD = 1.75f;
        if (m_PrefsLOD < 0.875f)
            m_PrefsLOD = 0.875f;
        CRenderer::SetLodDistanceScale(m_PrefsLOD);
        break;
    case 65:
        CCamera::m_fMouseAccelHorzntl += LeftRight * 0.005f / 15.0f;
        CCamera::m_fMouseAccelHorzntl = MIN(MAX(CCamera::m_fMouseAccelHorzntl, 0.0003125f), 0.005f);
        break;
    default:
        return;
    }
    SaveSettings();
}

void CMenuManager::SwitchToNewScreen(Int8 newCurrentScreen)
{
    if (newCurrentScreen == 16 || newCurrentScreen == 5)
    {
        if (IsPlayingGame() != true)
            return;
        if (newCurrentScreen == 16 && CurrentScreen == 42)
            SaveGameFromMenu = true;
    }

    PreviousScreen = CurrentScreen;
    DisplayWarningScreenForUnboundControls = false;
    ResetHelperText();
    if (CurrentScreen == 4)
    {
        m_PrefsAntiAliasingDisp = m_PrefsAntiAliasing;
        m_PrefsResolutionDisp = m_PrefsResolution;
    }

    if (newCurrentScreen != -2 && newCurrentScreen != 0)
    {
        CurrentOption = 0;
        CurrentScreen = newCurrentScreen;
    }

    if (newCurrentScreen == -2)
    {
        if (m_MainMenu)
        {
            if (CurrentScreen == 35)
                CurrentOption = 2;
            else if (CurrentScreen == 33)
                CurrentOption = 1;
            else if (CurrentScreen == 1)
                CurrentOption = 0;
            else
                CurrentOption = aScreens[CurrentScreen].m_nParentOption;
        }
        else
            CurrentOption = aScreens[CurrentScreen].m_nParentOption;
        CurrentScreen = aScreens[CurrentScreen].m_nParentScreen;
    }

    if (newCurrentScreen == 0)
    {
        CurrentScreen = aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nTargetMenu;
        CurrentOption = 0;
    }

    if (CurrentScreen == 16)
        CurrentOption = 9;

    if (m_MainMenu)
    {
        switch (CurrentScreen)
        {
        case 6:
            CGame::bMissionPackGame = 0;
            break;
        case 8:
            CGame::bMissionPackGame = CurrentSelectedMissionPack;
            break;
        case 11:
            CurrentScreen = 13;
            break;
        }
    }
}

bool8 CMenuManager::CheckFrontEndUpInput()
{
    return CPad::GetPad(0)->GetUpArrowJustDown() || CPad::GetPad(0)->DPadUpJustDown();
}

bool8 CMenuManager::CheckFrontEndDownInput()
{
    if (CPad::GetPad(0)->GetDownArrowJustDown() || CPad::GetPad(0)->DPadDownJustDown())
        return true;
    return false;
}

bool8 CMenuManager::CheckFrontEndLeftInput()
{
    return CPad::GetPad(0)->GetLeftArrowJustDown() || CPad::GetPad(0)->DPadLeftJustDown();
}

bool8 CMenuManager::CheckFrontEndRightInput()
{
    return CPad::GetPad(0)->GetRightArrowJustDown() || CPad::GetPad(0)->DPadRightJustDown();
}

void CMenuManager::ScrollRadioStations(Int8 direction)
{
    if (m_PrefsRadioStation && !AudioEngine.IsCutsceneTrackActive())
    {
        m_PrefsRadioStation += direction;
        if (m_PrefsRadioStation < 1)
            m_PrefsRadioStation = 13;
        if (m_PrefsRadioStation > 13)
            m_PrefsRadioStation = 1;
        SaveSettings();
    }
}

void CMenuManager::AdditionalOptionInput(bool8 *pGoUpMenu, bool8 *pGoDownMenu)
{
    if (CurrentScreen == 2)
    {
        if (CheckFrontEndUpInput())
        {
            if (BriefDisplay < 19 && CMessages::PreviousBriefs[BriefDisplay + 1].pMessage)
            {
                BriefDisplay++;
                *pGoUpMenu = true;
            }
        }
        if (CheckFrontEndDownInput())
        {
            if (BriefDisplay > 3)
            {
                BriefDisplay--;
                *pGoDownMenu = true;
            }
        }
    }
}

void CMenuManager::SetFrontEndRenderStates()
{
}

void CMenuManager::SetDefaultPreferences(int8 ScreenToDefault)
{
    switch (ScreenToDefault)
    {
    case 3:
        m_PrefsAudioOutputMode = 1;
        m_PrefsSfxVolume = 64;
        m_PrefsMusicVolume = 64;
        m_PrefsUseBass = true;
        m_PrefsAutoRetune = true;
        m_PrefsAutoMediaScan = false;
        m_PrefsPlayMode = 0;
        AudioEngine.SetMusicMasterVolume(FrontEndMenuManager.m_PrefsMusicVolume);
        AudioEngine.SetEffectsMasterVolume(FrontEndMenuManager.m_PrefsSfxVolume);
        AudioEngine.SetBassEnhanceOnOff(FrontEndMenuManager.m_PrefsUseBass);
        AudioEngine.SetRadioAutoRetuneOnOff(FrontEndMenuManager.m_PrefsAutoRetune);
        break;
    case 4:
    case 27:
        g_fx.SetFxQuality(FX_QUALITY_HIGH);
        m_PrefsLOD = 1.25f;
        CRenderer::SetLodDistanceScale(m_PrefsLOD);
        m_PrefsUseWideScreen = false;
        m_PrefsShowLegend = false;
        m_PrefsFrameLimiter = true;
        m_PrefsShowFPS = false;
        m_PrefsDisplayHud = true;
        m_PrefsSavePhotosToGallery = true;
        m_PrefsMipMap = true;
        m_PrefsAntiAliasing = 1;
        m_PrefsAntiAliasingDisp = 1;
        m_PrefsResolutionDisp = m_PrefsResolution;
        m_PrefsShowSubtitles = true;
        m_PrefsMobileEffects = 2;
        break;
    case 37:
        m_ControlMethod = 2;
        MousePointerStateHelper.SetUpAndDownInverted(false);
        CVehicle::m_bEnableMouseSteering = false;
        CVehicle::m_bEnableMouseFlying = false;
        CCamera::m_fMouseAccelHorzntl = 0.0025f;
        m_PrefsJoyLeftXInvert = false;
        m_PrefsJoyLeftYInvert = false;
        m_PrefsJoyRightXInvert = false;
        m_PrefsJoyRightYInvert = false;
        m_PrefsJoyLeftAxisInvert = false;
        m_PrefsJoyRightAxisInvert = false;
        break;
    }
}

bool8 CMenuManager::HasLanguageChanged()
{
    if (m_previousLanguage == m_PrefsLanguage)
        return false;
    m_previousLanguage = m_PrefsLanguage;
    return true;
}

void CMenuManager::ProcessStreaming(bool8 bLoadAllModels)
{
}

uint8 CMenuManager::GetNumberOfMenuOptions()
{
    static int32 oldCurrentScreen = -99;
    static uint8 num_options = 0;

    if (CurrentScreen == 2 || CurrentScreen == 5)
        return 2;
    if (oldCurrentScreen == CurrentScreen)
        return num_options;

    num_options = 0;
    for (uint8 c = 0; c < 12; c++)
    {
        if (aScreens[CurrentScreen].m_aEntries[c].m_nAction == 0)
            break;
        if (aScreens[CurrentScreen].m_aEntries[c].m_nAction != 1 &&
            aScreens[CurrentScreen].m_aEntries[c].m_nAction != 20)
            num_options++;
    }
    oldCurrentScreen = CurrentScreen;
    return num_options;
}

void CMenuManager::DrawWindow(const CRect &Rectangle, char *Header, uint8 FadedAmount, CRGBA colour, uint8 swirls,
                              bool8 background)
{
    if (background)
        CSprite2d::DrawRect(Rectangle, colour);
    if (Header && Header[0])
    {
        CFont::SetWrapx(Rectangle.right);
        CFont::SetColor(CRGBA(225 - FadedAmount, 225 - FadedAmount, 225 - FadedAmount, 255));
        CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        CFont::SetEdge(2);
        CFont::SetOrientation(1);
        CFont::SetFontStyle(0);
        CFont::SetScale(RsGlobal.screenHeight / 448.0f * 1.4f);
        CFont::SetProportional(true);
        CFont::PrintString(Rectangle.left + RsGlobal.screenWidth / 640.0f * 10.0f,
                           MIN(Rectangle.bottom, Rectangle.top) + RsGlobal.screenHeight / 448.0f * -16.0f,
                           TheText.Get(Header));
    }
}

void CMenuManager::MessageScreen(char *pMsg, bool bClearScreen, bool bLoadingScreen)
{
    if (!bLoadingScreen)
    {
        if (!RsCameraBeginUpdate(Scene.camera))
            return;
        if (bClearScreen)
            CSprite2d::DrawRect(CRect(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight), CRGBA(0, 0, 0, 255));
    }
    CSprite2d::SetRecipNearClip();
    CSprite2d::InitPerFrame();
    CFont::InitPerFrame();
    DefinedState2d();
    CRect ScreenRect(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight);  // unused: line 2873 left no code
    CRGBA ScreenColor(255, 255, 255, 255);
    if (bClearScreen)
        CSprite2d::DrawRect(CRect(0.0f, 0.0f, RsGlobal.screenWidth, RsGlobal.screenHeight), CRGBA(0, 0, 0, 255));
    SmallMessageScreen(pMsg);
    CFont::RenderFontBuffer();
}

void CMenuManager::SmallMessageScreen(const char *pMsg)
{
    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetFontStyle(1);
    CFont::SetCentreSize(RsGlobal.screenWidth / 640.0f * 430.0f);
    CFont::SetOrientation(0);
    CFont::SetColor(HudColour.GetRGBA(5));
    CFont::SetDropShadowPosition(0);
    CFont::SetScale(StretchY(1.0f));
    DrawWindow(CRect(StretchX(95.0f), StretchY(125.0f), RsGlobal.screenWidth - StretchX(95.0f),
                     RsGlobal.screenHeight - StretchY(165.0f)),
               NULL, 0, CRGBA(0, 0, 0, 255), false, true);

    Int32 num_lines = CFont::GetNumberLines(StretchX(320.0f), StretchY(135.0f), TheText.Get(pMsg));
    Int32 y_position;
    if (num_lines > 1)
        y_position = StretchY(200.0f) - num_lines * StretchY(9.0f);
    else
        y_position = StretchY(190.0f);

    GxtChar *pMessageString = TheText.Get(pMsg);
    if (!TheText.IsBasicTextLoaded())
    {
        if (strcasecmp("NOCD", pMsg) || strcasecmp("OPENCD", pMsg) || strcasecmp("WRONGCD", pMsg) ||
            strcasecmp("CDERROR", pMsg))
            AsciiToGxtChar(TheText.GetLoadedCDErrorText(), pMessageString);
    }
    CFont::PrintString(StretchX(320.0f), y_position, pMessageString);
}
