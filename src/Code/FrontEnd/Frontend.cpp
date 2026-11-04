#include "Frontend.h"
#include "CloudSaves.h"
#include "Menus.h"
#include "hud_colour.h"
#include "MobileMenu.h"
#include "MobileSettings.h"
#include "../Audio/AEAudioUtility.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Camera.h"
#include "../Core/Debug.h"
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
#include "../RwStuff/MemoryMgr.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/setup.h"
#include "../SaveLoad/GenericGameStorage.h"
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
    SetDefaultPreferences(27);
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
    SetDefaultPreferences(4);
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
    CurrentScreen = 43;
    InOptionsMenu = true;
    oldMousePosX = 0;
    oldMousePosY = 0;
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
    for (int Counter = 0; Counter < 13; Counter++)
    {
        FrontEndSprites[Counter].SetTexture(FrontEndFilenames[Counter][0], FrontEndFilenames[Counter][1]);
        FrontEndSprites[Counter].SetAddressing(rwTEXTUREADDRESSCLAMP);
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
    for (int Counter = 23; Counter < 25; Counter++)
    {
        FrontEndSprites[Counter].SetTexture(FrontEndFilenames[Counter][0], FrontEndFilenames[Counter][1]);
        FrontEndSprites[Counter].SetAddressing(rwTEXTUREADDRESSCLAMP);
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
    for (int Counter = 13; Counter < 21; Counter++)
    {
        FrontEndSprites[Counter].SetTexture(FrontEndFilenames[Counter][0], FrontEndFilenames[Counter][1]);
        FrontEndSprites[Counter].SetAddressing(rwTEXTUREADDRESSCLAMP);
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
    for (int Counter = 0; Counter < 13; Counter++)
        FrontEndSprites[Counter].Delete();
    CTxdStore::RemoveTxd(txdSlot);

    txdSlot = CTxdStore::FindTxdSlot("frontend_pc");
    for (int Counter = 23; Counter < 25; Counter++)
        FrontEndSprites[Counter].Delete();
    CTxdStore::RemoveTxd(txdSlot);

    txdSlot = CTxdStore::FindTxdSlot("frontend2");
    for (int Counter = 13; Counter < 21; Counter++)
        FrontEndSprites[Counter].Delete();
    CTxdStore::RemoveTxd(txdSlot);

    TexturesLoaded = false;
}

void CMenuManager::SwapTexturesRound(bool8 loadMap)
{
    static bool8 TexturesSwapped;
    if (TexturesSwapped == loadMap)
        return;
    TexturesSwapped = loadMap;

    if (!loadMap && CTxdStore::FindTxdSlot("frontend3"))
    {
        int32 txdSlot = CTxdStore::FindTxdSlot("frontend3");
        for (int Counter = 21; Counter < 23; Counter++)
            FrontEndSprites[Counter].Delete();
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
        for (int Counter = 13; Counter < 21; Counter++)
        {
            FrontEndSprites[Counter].SetTexture(FrontEndFilenames[Counter][0], FrontEndFilenames[Counter][1]);
            FrontEndSprites[Counter].SetAddressing(rwTEXTUREADDRESSCLAMP);
        }
    }
    else
    {
        int32 txdSlot = CTxdStore::FindTxdSlot("frontend2");
        for (int Counter = 13; Counter < 21; Counter++)
            FrontEndSprites[Counter].Delete();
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
        for (int Counter = 21; Counter < 23; Counter++)
        {
            FrontEndSprites[Counter].SetTexture(FrontEndFilenames[Counter][0], FrontEndFilenames[Counter][1]);
            FrontEndSprites[Counter].SetAddressing(rwTEXTUREADDRESSCLAMP);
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
            // The French case between two groups that call SetNormalGame: their tail merge then leaves French,
            // Russian and Japanese before the join on arm64 (`docs/symptoms/arm64-case-order-splits-a-tail-merged-group.md`).
            // Several groupings give these bytes: this one fits the original's lines (cases from 608, French's call at
            // 614), unconfirmed
            switch (m_PrefsLanguage)
            {
            case LANGUAGE_ENGLISH:
            case LANGUAGE_GERMAN:
            case LANGUAGE_ITALIAN:
                CLocalisation::SetNormalGame();
                break;
            case LANGUAGE_FRENCH:
                CLocalisation::SetFrenchGame();
                break;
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

    // FAKEMATCH: the original's lines 731-772 leave no code but declare backgroundToDraw (uint8, line 737) and
    // BackGroundBox (CRect, line 741), both without a location, and its function order has StretchX before StretchY
    // and PrintMap before DrawStandardMenus (clang places a function where it is first referenced). This dead code
    // stands in for what the original computed and threw away, referencing them in that order.
    // Traced: a function's place in the module (and .text) is fixed when GetOrCreateLLVMFunction first creates it,
    // at its first reference, even for an external one defined later; EmitIfStmt drops a constant-false `if` body
    // without labels, so the original's references weren't under `if (0)`: they reached the IR and the optimiser
    // removed them (arm64 has the same order). Nothing left in the binary says what they computed (#1106).
    uint8 backgroundToDraw = CurrentScreen;
    CRect BackGroundBox(StretchX(0.0f), StretchY(0.0f), StretchX(640.0f), StretchY(448.0f));
    PrintMap();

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
        static int dir;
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

void CMenuManager::DrawStandardMenus(bool8 DrawingCurrentScreen)
{
    float Y;
    Int32 OptionLoop;
    GxtChar *pMainString, *pExtraString;
    GxtChar PrintString[64];
    bool OptionHighlighted;
    UInt32 PIXELSPERLINE = 29;

    Y = 0.0f;
    OptionHighlighted = true;

    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetOrientation(FO_LEFT);
    CFont::SetWrapx(RsGlobal.screenWidth - 10);
    CFont::SetRightJustifyWrap(10.0f);
    CFont::SetCentreSize(RsGlobal.screenWidth);

    if (DrawingCurrentScreen && aScreens[CurrentScreen].m_szTitle[0] != '\0')
    {
        if (CurrentScreen != 5 || !InOptionsMenu)
        {
            CFont::SetOrientation(FO_LEFT);
            CFont::SetFontStyle(FO_FONT_STYLE_BANK);
            CFont::SetScale(StretchY(2.1f));
            CFont::SetEdge(1);
            CFont::SetColor(HudColour.GetRGBA(3));
            CFont::SetDropColor(HudColour.GetRGBA(6));
            CFont::PrintString(StretchX(40.0f), StretchY(28.0f), TheText.Get(aScreens[CurrentScreen].m_szTitle));
        }
    }

    if (aScreens[CurrentScreen].m_aEntries[0].m_nAction == 1)
    {
        CFont::SetWrapx(RsGlobal.screenWidth - 40);
        CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
        CFont::SetScale(StretchY(1.2f));
        CFont::SetOrientation(FO_LEFT);
        CFont::SetEdge(2);
        CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        CFont::SetColor(CRGBA(74, 90, 107, 255));
        switch (CurrentScreen)
        {
        case 6:
            if (m_MainMenu)
                pMainString = TheText.Get("FESZ_QQ");
            else
                pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[0].m_szName);
            break;
        case 35:
            if (m_MainMenu)
                pMainString = TheText.Get("FEQ_SRW");
            else
                pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[0].m_szName);
            break;
        case 17:
            switch (CGenericGameStorage::GetSlot(gMobileMenu.SelectedSlot))
            {
            case 0:
                pMainString = TheText.Get("FESZ_QO");
                break;
            case 2:
                pMainString = TheText.Get("FESZ_QC");
                break;
            default:
                pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[0].m_szName);
                break;
            }
            break;
        case 11:
            if (m_MainMenu)
                pMainString = TheText.Get("FES_LCG");
            else
                pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[0].m_szName);
            break;
        case 12:
            pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[0].m_szName);
            break;
        default:
            pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[0].m_szName);
            break;
        }
        CFont::PrintString(StretchX(60.0f), StretchY(97.0f), pMainString);
        CFont::SetWrapx(RsGlobal.screenWidth - 10);
        CFont::SetRightJustifyWrap(10.0f);
    }

    if (CurrentScreen == 39)
    {
        if (m_EditingControlOptions)
            OptionHighlighted = false;
        DrawContollerScreenExtraText(-8);
    }

    Int32 MenuOptionStartingX = 320;
    Int32 MenuOptionStartingY = 130;
    Int32 MenuOptionTextSpace = 30;
    int16 ArrowPosition = 0;
    Int32 starting_count;
    if (aScreens[CurrentScreen].m_aEntries[0].m_nAction == 1)
        starting_count = 1;
    else
        starting_count = 0;
    for (OptionLoop = 0; OptionLoop < 12; OptionLoop++)
    {
        pMainString = NULL;
        pExtraString = NULL;
        ArrowPosition = 0;

        if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 >= 1 &&
            aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 <= 10)
        {
            CFont::SetFontStyle(FO_FONT_STYLE_SPACEAGE);
            CFont::SetEdge(1);
            CFont::SetScale(StretchY(0.95f));
            CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        }
        else
        {
            CFont::SetFontStyle(FO_FONT_STYLE_SPACEAGE);
            CFont::SetScale(StretchY(1.0f));
            CFont::SetEdge(2);
            CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        }

        if (OptionLoop == CurrentOption && InOptionsMenu)
            CFont::SetColor(CRGBA(172, 203, 241, 255));
        else
            CFont::SetColor(CRGBA(74, 90, 107, 255));

        if (CurrentScreen == 42 && !IsPlayingGame())
        {
            if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nTargetMenu == 16 ||
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nTargetMenu == 5)
                CFont::SetColor(CRGBA(50, 50, 50, 255));
        }

        switch (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown10[0])
        {
        case 1:
            CFont::SetOrientation(FO_LEFT);
            break;
        case 2:
            CFont::SetOrientation(FO_RIGHT);
            break;
        default:
            CFont::SetOrientation(FO_CENTRE);
            break;
        }

        if ((aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX == 0 &&
             aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY == 0) ||
            aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 == 12)
        {
            if (OptionLoop == 0 || (OptionLoop == 1 && starting_count == 1))
            {
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX = 320;
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY = 130;
            }
            else
            {
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX =
                    aScreens[CurrentScreen].m_aEntries[OptionLoop - 1].m_nX;
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY =
                    aScreens[CurrentScreen].m_aEntries[OptionLoop - 1].m_nY + 30;
            }
        }

        if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction != 1 &&
            aScreens[CurrentScreen].m_aEntries[OptionLoop].m_szName[0] != '\0')
        {
            bool IsCloudSlot = false;
            if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 >= 1 &&
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 <= 10)
            {
                aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX = 80;
                CFont::SetOrientation(FO_LEFT);

                int tempOptionLoop;
                tempOptionLoop = OptionLoop == 1 ? 8 : OptionLoop - 2;
                IsCloudSlot = tempOptionLoop == 6 || tempOptionLoop == 7;
                if ((tempOptionLoop == 6 || tempOptionLoop == 7) && IsSCCloudAvailable() == true)
                {
                    if (NewSCCloudSaveAvailable(tempOptionLoop - 6) == true)
                        PcSaveHelper.PopulateSlotInfo();
                }
                if (CGenericGameStorage::GetSlot(tempOptionLoop) == 0)
                {
                    static GxtChar pEmpty[1];
                    if (CurrentScreen == 16 && !IsSCCloudAvailable() && (tempOptionLoop == 6 || tempOptionLoop == 7))
                        pMainString = pEmpty;
                    else
                        pMainString = CGenericGameStorage::GetNameOfSavedGame(tempOptionLoop);
                    if (GxtCharStrlen(pMainString) >= 254)
                    {
                        AsciiToGxtChar("...", gGxtString2);
                        GxtCharStrcat(pMainString, gGxtString2);
                    }
                    pExtraString = GetSavedGameDateAndTime(tempOptionLoop);
                }
                else if (CGenericGameStorage::GetSlot(tempOptionLoop) == 2)
                    pMainString = TheText.Get("FESZ_CS");

                if (pMainString == NULL || !pMainString[0])
                {
                    if (tempOptionLoop == 6 || tempOptionLoop == 7)
                    {
                        if (IsSCCloudAvailable() == true)
                            sprintf(gString, "FEM_CS%d", tempOptionLoop + 1);
                        else
                            sprintf(gString, "FEM_NC", tempOptionLoop);
                        if (OptionLoop != CurrentOption)
                            CFont::SetColor(CRGBA(76, 196, 232, 255));
                    }
                    else
                        sprintf(gString, "FEM_SL%d", tempOptionLoop + 1);
                    CFont::SetOrientation(FO_CENTRE);
                    aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX = 320;
                    pMainString = TheText.Get(gString);
                    ArrowPosition = StretchX(40.0f);
                }

                if ((tempOptionLoop == 8 || tempOptionLoop == 9) && OptionLoop != CurrentOption)
                    CFont::SetColor(CRGBA(0, 204, 255, 255));
                else if (IsCloudSlot && OptionLoop != CurrentOption)
                    CFont::SetColor(CloudColor);
            }
            else if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 == 12)
            {
                if (MissionPack[OptionLoop - 2].id != 0)
                {
                    AsciiToGxtChar(MissionPack[OptionLoop - 2].name, gGxtString);
                    pMainString = gGxtString;
                    aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction = 11;
                }
                else
                {
                    aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction = 20;
                    aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY =
                        aScreens[CurrentScreen].m_aEntries[OptionLoop - 1].m_nY;
                }
            }
            else if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 == 13)
            {
                if (m_ControlMethod == 0)
                    pMainString = TheText.Get("FEC_MOU");
                else if (m_ControlMethod == 1)
                    pMainString = TheText.Get("FEJ_TIT");
                else if (m_ControlMethod == 2)
                    pMainString = TheText.Get("FEC_MOU");
            }
            else
                pMainString = TheText.Get(aScreens[CurrentScreen].m_aEntries[OptionLoop].m_szName);

            switch (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction)
            {
            case 31:
                if (m_PrefsAutoRetune)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 30:
                if (m_PrefsUseBass)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 33:
                if (m_PrefsShowLegend)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 25:
                if (m_PrefsShowSubtitles)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 26:
                if (m_PrefsUseWideScreen)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 36:
                switch (m_PrefsLanguage)
                {
                case 0:
                    pExtraString = TheText.Get("FEL_ENG");
                    break;
                case 1:
                    pExtraString = TheText.Get("FEL_FRE");
                    break;
                case 2:
                    pExtraString = TheText.Get("FEL_GER");
                    break;
                case 3:
                    pExtraString = TheText.Get("FEL_ITA");
                    break;
                case 4:
                    pExtraString = TheText.Get("FEL_SPA");
                    break;
                case 5:
                    pExtraString = TheText.Get("FEL_RUS");
                    break;
                case 6:
                    pExtraString = TheText.Get("FEL_JPN");
                    break;
                case 7:
                    pExtraString = TheText.Get("FEL_KOR");
                    break;
                }
                break;
            case 35:
                if (m_PrefsDisplayHud)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 68:
                if (m_PrefsSavePhotosToGallery)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 66:
                switch (m_PrefsPlayMode)
                {
                case 0:
                    pExtraString = TheText.Get("FEA_PR1");
                    break;
                case 1:
                    pExtraString = TheText.Get("FEA_PR2");
                    break;
                case 2:
                    pExtraString = TheText.Get("FEA_PR3");
                    break;
                }
                break;
            case 45:
                switch (g_fx.GetFxQuality())
                {
                case FX_QUALITY_LOW:
                    pExtraString = TheText.Get("FED_FXL");
                    break;
                case FX_QUALITY_MEDIUM:
                    pExtraString = TheText.Get("FED_FXM");
                    break;
                case FX_QUALITY_HIGH:
                    pExtraString = TheText.Get("FED_FXH");
                    break;
                case FX_QUALITY_VERY_HIGH:
                    pExtraString = TheText.Get("FED_FXV");
                    break;
                }
                break;
            case 24:
                if (m_PrefsFrameLimiter)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 46:
                if (m_PrefsMipMap)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                if (!m_MainMenu)
                    CFont::SetColor(CRGBA(14, 30, 47, 255));
                break;
            case 67:
                if (m_PrefsAutoMediaScan)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 49:
                if (MousePointerStateHelper.m_bUpAndDownInverted)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 50:
                if (m_PrefsJoyLeftXInvert)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 51:
                if (m_PrefsJoyLeftYInvert)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 52:
                if (m_PrefsJoyRightXInvert)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 53:
                if (m_PrefsJoyRightYInvert)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 54:
                if (m_PrefsJoyLeftAxisInvert)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 55:
                if (m_PrefsJoyRightAxisInvert)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 62:
                pExtraString = TheText.Get("FEM_OFF");
                if (m_ControlMethod == 1)
                    CFont::SetColor(CRGBA(14, 30, 47, 255));
                break;
            case 63:
                pExtraString = TheText.Get("FEM_OFF");
                if (m_ControlMethod == 1)
                    CFont::SetColor(CRGBA(14, 30, 47, 255));
                break;
            case 47:
            {
                RwChar *pStr = (RwChar *)CMemoryMgr::Calloc(100, 1);
                if (m_PrefsAntiAliasingDisp >= 2)
                {
                    RWSRCGLOBAL(stringFuncs).vecSprintf(pStr, "%d", m_PrefsAntiAliasingDisp - 1);
                    AsciiToGxtChar(pStr, PrintString);
                    pExtraString = PrintString;
                }
                else
                    pExtraString = TheText.Get("FEM_OFF");
                CMemoryMgr::Free(pStr);
                break;
            }
            case 61:
                switch (m_ControlMethod)
                {
                case 0:
                    pExtraString = TheText.Get("FET_SCN");
                    break;
                case 1:
                    pExtraString = TheText.Get("FET_CCN");
                    break;
                case 2:
                    pExtraString = TheText.Get("FET_TCH");
                    break;
                }
                break;
            case 70:
                if (FrontEndMenuManager.m_PrefsMarketing)
                    pExtraString = TheText.Get("FEM_ON");
                else
                    pExtraString = TheText.Get("FEM_OFF");
                break;
            case 71:
            case 74:
            case 75:
            case 76:
            case 77:
            case 78:
            case 79:
            case 80:
            case 81:
            case 82:
            {
                MobileSetting curSetting =
                    (MobileSetting)(aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction - 71);
                pExtraString = TheText.Get(MobileSettings::GetValueName(curSetting));
                if (curSetting == MS_SteerType && MobileSettings::Get(MS_SteerType) == -1)
                    pExtraString = TheText.Get("FET_NOT");
                break;
            }
            }

            if (pMainString)
                CFont::PrintString(StretchX(aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX),
                                   StretchY(aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY), pMainString);

            if (pExtraString)
            {
                CFont::SetFontStyle(FO_FONT_STYLE_SPACEAGE);
                CFont::SetEdge(1);
                CFont::SetOrientation(FO_RIGHT);
                if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 >= 1 &&
                    aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown9 <= 10)
                    CFont::SetScale(StretchY(0.95f));
                else
                    CFont::SetScale(StretchY(1.0f));
                CFont::PrintString(RsGlobal.screenWidth - StretchX(40.0f),
                                   StretchY(aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY), pExtraString);
            }

            if (pMainString && OptionLoop == CurrentOption)
            {
                if (CurrentScreen != 2 && CurrentScreen != 5)
                {
                    if (ArrowPosition == 0)
                    {
                        switch (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_Unknown10[0])
                        {
                        case 1:
                            ArrowPosition =
                                RsGlobal.screenWidth / 640.0f * aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX -
                                StretchX(40.0f);
                            break;
                        case 2:
                            ArrowPosition =
                                RsGlobal.screenWidth / 640.0f * aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX +
                                StretchX(40.0f);
                            break;
                        default:
                            ArrowPosition =
                                RsGlobal.screenWidth / 640.0f * aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nX -
                                StretchX(40.0f) - CFont::GetStringWidth(pMainString, true, false) / 2;
                            break;
                        }
                    }
                    if (InOptionsMenu && CurrentScreen != 13 && CurrentScreen != 14 && CurrentScreen != 18)
                        FrontEndSprites[0].Draw(
                            CRect(ArrowPosition,
                                  RsGlobal.screenHeight / 448.0f * aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY -
                                      StretchX(5.0f),
                                  StretchX(32.0f) + ArrowPosition,
                                  RsGlobal.screenHeight / 448.0f * aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nY +
                                      StretchX(47.0f)),
                            CRGBA(255, 255, 255, 255));
                }
            }

            if (m_PrefsResolutionDisp == m_PrefsResolution &&
                !strcmp(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_szName, "FED_RES"))
            {
                if (CurrentHelperMessage == 1)
                    ResetHelperText();
            }
            if (m_PrefsAntiAliasingDisp == m_PrefsAntiAliasing &&
                !strcmp(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_szName, "FED_AAS"))
            {
                if (CurrentHelperMessage == 1)
                    ResetHelperText();
            }
            if (m_PrefsResolutionDisp != m_PrefsResolution &&
                !strcmp(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_szName, "FED_RES"))
                SetHelperText(1);
            if (m_PrefsAntiAliasingDisp != m_PrefsAntiAliasing &&
                !strcmp(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_szName, "FED_AAS"))
                SetHelperText(1);
            if (m_PrefsAntiAliasingDisp != m_PrefsAntiAliasing &&
                strcmp(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_szName, "FED_AAS"))
            {
                if (CurrentScreen == 27 || CurrentScreen == 4)
                {
                    m_PrefsAntiAliasingDisp = m_PrefsAntiAliasing;
                    SetHelperText(3);
                }
            }
            if (m_PrefsResolutionDisp != m_PrefsResolution &&
                strcmp(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_szName, "FED_RES"))
            {
                if (CurrentScreen == 27 || CurrentScreen == 4)
                {
                    m_PrefsResolutionDisp = m_PrefsResolution;
                    SetHelperText(3);
                }
            }

            Int32 xbound = 0;
            int8 y_pos = 0;
            switch (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction)
            {
            case 28:
                y_pos = 95;
                xbound = DisplaySlider(StretchX(500.0f), StretchY(y_pos), StretchY(4.0f), StretchY(20.0f),
                                       StretchX(100.0f), m_PrefsMusicVolume / 64.0f, StretchX(3.0f));
                if (OptionLoop == CurrentOption && OptionHighlighted)
                {
                    if (CheckHover(0, xbound - StretchX(3.0f), StretchY(y_pos), StretchY(y_pos + 25)))
                        MouseInBounds = 11;
                    else if (CheckHover(xbound + StretchX(3.0f), StretchX(RsGlobal.screenWidth), StretchY(y_pos),
                                        StretchY(y_pos + 25)))
                    {
                        MouseInBounds = 10;
                        if (MousePosX < StretchX(500.0f) || MousePosY < StretchY(y_pos) ||
                            MousePosY > StretchY(y_pos + 25))
                            MouseInBounds = 16;
                    }
                    else
                        MouseInBounds = 16;
                }
                break;
            case 29:
                y_pos = 125;
                xbound = DisplaySlider(StretchX(500.0f), StretchY(y_pos), StretchY(4.0f), StretchY(20.0f),
                                       StretchX(100.0f), m_PrefsSfxVolume / 64.0f, StretchX(3.0f));
                if (OptionLoop == CurrentOption && OptionHighlighted)
                {
                    if (CheckHover(0, xbound - StretchX(3.0f), StretchY(y_pos), StretchY(y_pos + 25)))
                        MouseInBounds = 13;
                    else if (CheckHover(xbound + StretchX(3.0f), StretchX(RsGlobal.screenWidth), StretchY(y_pos),
                                        StretchY(y_pos + 25)))
                    {
                        MouseInBounds = 12;
                        if (MousePosX < StretchX(500.0f) || MousePosY < StretchY(y_pos) ||
                            MousePosY > StretchY(y_pos + 25))
                            MouseInBounds = 16;
                    }
                    else
                        MouseInBounds = 16;
                }
                break;
            case 64:
                y_pos = 125;
                xbound = DisplaySlider(StretchX(500.0f), StretchY(y_pos), StretchY(4.0f), StretchY(20.0f),
                                       StretchX(100.0f), (m_PrefsLOD - 0.875f) / 0.875f, StretchX(3.0f));
                if (OptionLoop == CurrentOption && OptionHighlighted)
                {
                    if (CheckHover(0, xbound - StretchX(3.0f), StretchY(y_pos), StretchY(y_pos + 25)))
                        MouseInBounds = 9;
                    else if (CheckHover(xbound + StretchX(3.0f), StretchX(RsGlobal.screenWidth), StretchY(y_pos),
                                        StretchY(y_pos + 25)))
                    {
                        MouseInBounds = 8;
                        if (MousePosX < StretchX(500.0f) || MousePosY < StretchY(y_pos) ||
                            MousePosY > StretchY(y_pos + 25))
                            MouseInBounds = 16;
                    }
                    else
                        MouseInBounds = 16;
                }
                break;
            case 65:
                y_pos = 125;
                xbound = DisplaySlider(StretchX(500.0f), StretchY(y_pos), StretchY(4.0f), StretchY(20.0f),
                                       StretchX(100.0f), CCamera::m_fMouseAccelHorzntl / 0.005f, StretchX(3.0f));
                if (OptionLoop == CurrentOption && OptionHighlighted)
                {
                    if (CheckHover(0, xbound - StretchX(3.0f), StretchY(y_pos), StretchY(y_pos + 25)))
                        MouseInBounds = 15;
                    else if (CheckHover(xbound + StretchX(3.0f), StretchX(RsGlobal.screenWidth), StretchY(y_pos),
                                        StretchY(y_pos + 25)))
                    {
                        MouseInBounds = 14;
                        if (MousePosX < StretchX(500.0f))
                            MouseInBounds = 16;
                    }
                    else
                        MouseInBounds = 16;
                }
                break;
            }

            if (pMainString)
                Y += CFont::GetNumberLines(60.0f, Y, pMainString) * PIXELSPERLINE;

            if (aScreens[CurrentScreen].m_aEntries[OptionLoop].m_nAction == 32)
                Y += 70.0f;
        }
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
    switch (NewScreen)
    {
    case 20:
        aScreens[CurrentScreen].m_aEntries[1].m_nTargetMenu = 1;
        break;
    case 21:
        aScreens[CurrentScreen].m_aEntries[1].m_nTargetMenu = 16;
        break;
    }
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

void CMenuManager::ProcessMenuOptions(int8 LeftRight, bool8 *GoBackOneMenu, bool8 EnterMenuOption)
{
    bool8 action_done = false;
    int y_pos = aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nY;

    if (DisplayTheMouse)
    {
        if (!CheckHover(0, StretchX(640.0f), StretchY(y_pos), StretchY(y_pos + 25)))
            return;
    }
    if (ProcessPCMenuOptions(LeftRight, EnterMenuOption))
        return;

    switch (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction)
    {
    case 2:
        *GoBackOneMenu = true;
        break;
    case 25:
        m_PrefsShowSubtitles = !m_PrefsShowSubtitles;
        SaveSettings();
        break;
    case 33:
        m_PrefsShowLegend = !m_PrefsShowLegend;
        break;
    case 26:
        m_PrefsUseWideScreen = !m_PrefsUseWideScreen;
        SaveSettings();
        break;
    case 35:
        m_PrefsDisplayHud = !m_PrefsDisplayHud;
        SaveSettings();
        break;
    // two empty cases, here (lines 2061-2062 are free) and before case 3 (2098-2105): SimplifyCFG drops them and
    // moves the last cases (70, then 14) into their slots, which gives the original's literal pool order; unconfirmed
    // which values they were (any unhandled ones match)
    case 34:
        break;
    case 23:
        m_DisplayControllerOnFoot = !m_DisplayControllerOnFoot;
        break;
    case 31:
        m_PrefsAutoRetune = !m_PrefsAutoRetune;
        AudioEngine.SetRadioAutoRetuneOnOff(m_PrefsAutoRetune);
        SaveSettings();
        break;
    case 30:
        m_PrefsUseBass = !m_PrefsUseBass;
        AudioEngine.SetBassEnhanceOnOff(m_PrefsUseBass);
        SaveSettings();
        break;
    case 32:
        ScrollRadioStations(LeftRight);
        break;
    case 36:
        // the store in both arms: no row of its own in the original (the merged store has no location) and the
        // constants load in the original's order, where one before or after the `if` changes one or the other
        if (LeftRight > 0)
        {
            if (m_PrefsLanguage == 4)
                m_PrefsLanguage = 0;
            else
                m_PrefsLanguage++;
            m_previousLanguage = -99;
        }
        else
        {
            if (m_PrefsLanguage == 0)
                m_PrefsLanguage = 4;
            else
                m_PrefsLanguage--;
            m_previousLanguage = -99;
        }
        // after the new language: arm64's line table stores it at 2094, just before the call (2095)
        bFrontEnd_ReloadObrTxtGxt = true;
        InitialiseChangedLanguageSettings(false);
        SaveSettings();
        break;
    case 6:
        break;
    case 3:
    case 4:
    case 5:
        SwitchToNewScreen(aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nTargetMenu);
        break;
    case 11:
        CurrentSelectedMissionPack = MissionPack[CurrentOption - 2].id;
        SwitchToNewScreen(8);
        break;
    case 10:
        ProcessMissionPackNewGame();
        break;
    case 13:
        if (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_Unknown9 >= 1 &&
            aScreens[CurrentScreen].m_aEntries[CurrentOption].m_Unknown9 <= 10)
        {
            gMobileMenu.SelectedSlot = CurrentOption == 1 ? 8 : CurrentOption - 2;
            switch (CurrentScreen)
            {
            case 9:
                if (CGenericGameStorage::GetSlot(gMobileMenu.SelectedSlot) != 1 &&
                    CGenericGameStorage::GetSlot(gMobileMenu.SelectedSlot) != 2)
                    SwitchToNewScreen(11);
                break;
            case 10:
                if (CGenericGameStorage::GetSlot(gMobileMenu.SelectedSlot) != 1)
                    SwitchToNewScreen(12);
                break;
            }
        }
        break;
    case 18:
        if (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_Unknown9 >= 1 &&
            aScreens[CurrentScreen].m_aEntries[CurrentOption].m_Unknown9 <= 10)
        {
            gMobileMenu.SelectedSlot = CurrentOption == 1 ? 8 : CurrentOption - 2;
            SwitchToNewScreen(17);
        }
        break;
    case 12:
        CGame::bMissionPackGame = CurrentSelectedMissionPack;
        break;
    case 14:
        CGame::bMissionPackGame = 0;
        break;
    case 70:
        m_PrefsMarketing = !m_PrefsMarketing;
        break;
    }
}

void CMenuManager::CheckSliderMovement(int8 LeftRight)
{
    // SaveSettings in every case: the tail merge joins the copies (line 0 in the original), and each case's register
    // copy for the call counts in its scheduling region (`docs/symptoms/arm64-merged-tail-call-counts-in-the-scheduler.md`)
    switch (aScreens[CurrentScreen].m_aEntries[CurrentOption].m_nAction)
    {
    case 28:
        m_PrefsMusicVolume += LeftRight * 4;
        if (m_PrefsMusicVolume < 0)
            m_PrefsMusicVolume = 0;
        if (m_PrefsMusicVolume > 64)
            m_PrefsMusicVolume = 64;
        AudioEngine.SetMusicMasterVolume(m_PrefsMusicVolume);
        SaveSettings();
        break;
    case 29:
        m_PrefsSfxVolume += LeftRight * 4;
        if (m_PrefsSfxVolume < 0)
            m_PrefsSfxVolume = 0;
        if (m_PrefsSfxVolume > 64)
            m_PrefsSfxVolume = 64;
        AudioEngine.SetEffectsMasterVolume(m_PrefsSfxVolume);
        SaveSettings();
        break;
    case 64:
        m_PrefsLOD += LeftRight > 0 ? 0.0546875f : -0.0546875f;
        if (m_PrefsLOD > 1.75f)
            m_PrefsLOD = 1.75f;
        if (m_PrefsLOD < 0.875f)
            m_PrefsLOD = 0.875f;
        CRenderer::SetLodDistanceScale(m_PrefsLOD);
        SaveSettings();
        break;
    case 65:
        CCamera::m_fMouseAccelHorzntl += LeftRight * 0.005f / 15.0f;
        CCamera::m_fMouseAccelHorzntl = MAX(CCamera::m_fMouseAccelHorzntl, 0.0003125f);
        CCamera::m_fMouseAccelHorzntl = MIN(CCamera::m_fMouseAccelHorzntl, 0.005f);
        SaveSettings();
        break;
    }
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

    // the && is at column 23 (with tabs), right after `newCurrentScreen`: the truthiness test comes first. It and
    // the `!newCurrentScreen` below are one compare after CSE, which keeps clang from folding these tests into one
    // switch with the -2/0 ones below
    if (newCurrentScreen && newCurrentScreen != -2)
    {
        CurrentOption = 0;
        CurrentScreen = newCurrentScreen;
    }

    if (newCurrentScreen == -2)
    {
        if (m_MainMenu)
        {
            // case 1 first: its block comes right after the dispatch, so it's compared last (35, 33, then 1, as in the
            // original)
            switch (CurrentScreen)
            {
            case 1:
                CurrentOption = 0;
                break;
            case 33:
                CurrentOption = 1;
                break;
            case 35:
                CurrentOption = 2;
                break;
            default:
                CurrentOption = aScreens[CurrentScreen].m_nParentOption;
                break;
            }
        }
        else
            CurrentOption = aScreens[CurrentScreen].m_nParentOption;
        CurrentScreen = aScreens[CurrentScreen].m_nParentScreen;
    }
    // the line table has this test at the start of its own line (column 6 with tabs): the original likely had the
    // `else` on the line before. Two separate `if`s keep the -2 path's re-test of newCurrentScreen
    else if (!newCurrentScreen)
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

void CMenuManager::ProcessFileActions()
{
    bool8 action_done = false;

    switch (CurrentScreen)
    {
    case 14:
        static bool8 CurrentlyDeleting = false;
        if (!CurrentlyDeleting)
            CurrentlyDeleting = true;
        else
        {
            bool DeleteSuccessFull = false;
            if (PcSaveHelper.DeleteSlot(gMobileMenu.SelectedSlot) == true)
            {
                PcSaveHelper.PopulateSlotInfo();
                SwitchToNewScreen(15);
                CurrentOption = 1;
            }
            else
                JumpToGenericMessageScreen(20, "FES_DEL", "FES_DEE");
            CurrentlyDeleting = false;
        }
        break;
    case 18:
        static bool8 CurrentlySaving = false;
        if (!CurrentlySaving)
            CurrentlySaving = true;
        else
        {
            Int8 SaveSucessFull = 0;
            bool8 found_pack = true;
            if (CGame::bMissionPackGame)
            {
                CFileMgr::SetDirMyDocuments();
                sprintf(gString, "MPACK//MPACK%d//SCR.SCM", CGame::bMissionPackGame);
                u_native fid = CFileMgr::OpenFile(gString, "rb");
                if (fid)
                    CFileMgr::CloseFile(fid);
                else
                    found_pack = false;
            }
            if (found_pack || CGame::bMissionPackGame == 0)
            {
                SaveSucessFull = PcSaveHelper.SaveSlot(gMobileMenu.SelectedSlot, SaveGameFromMenu);
                PcSaveHelper.PopulateSlotInfo();
            }
            if (SaveSucessFull == 0 && (found_pack || CGame::bMissionPackGame == 0))
                SwitchToNewScreen(19);
            // The pack test first and `!found_pack` put FES_NIM's aScreens entry first in the literal pool;
            // `found_pack == false && ...` swaps them unless bMissionPackGame is spelt `!= 0`. The original's `&&` is
            // at column 39 (the found_pack test's row; the pack test has line 0), which fits a 23-character left
            // operand better than `found_pack == false` (#702)
            else if (CGame::bMissionPackGame && !found_pack)
                JumpToGenericMessageScreen(21, "FET_SG", "FES_NIM");
            else
                JumpToGenericMessageScreen(21, "FET_SG", "FES_CMP");
            CurrentlySaving = false;
        }
        break;
    case 13:
        static bool8 CurrentlyLoading = false;
        if (!CurrentlyLoading)
            CurrentlyLoading = true;
        else
        {
            if (CGenericGameStorage::CheckSlotDataValid(gMobileMenu.SelectedSlot, true) == true)
            {
                CGame::bMissionPackGame = 0;
                gMobileMenu.WantsToLoad = true;
            }
            else
                JumpToGenericMessageScreen(20, "FET_LG", "FES_LCE");
            CurrentlyLoading = false;
        }
        break;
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
    float pos;

    if (background)
        CSprite2d::DrawRect(Rectangle, colour);
    if (Header && Header[0])
    {
        CFont::SetWrapx(Rectangle.right);
        CFont::SetColor(CRGBA(225 - FadedAmount, 225 - FadedAmount, 225 - FadedAmount, 255));
        CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        CFont::SetEdge(2);
        CFont::SetOrientation(FO_LEFT);
        CFont::SetFontStyle(FO_FONT_STYLE_BANK);
        CFont::SetScale(RsGlobal.screenHeight / 448.0f * 1.4f);
        CFont::SetProportional(true);
        // the DWARF's `pos` (2756); the test is on its own line (2777:17, the bottom's column)
        if (Rectangle.bottom < Rectangle.top)
            pos = Rectangle.bottom;
        else
            pos = Rectangle.top;
        CFont::PrintString(Rectangle.left + RsGlobal.screenWidth / 640.0f * 10.0f,
                           pos + RsGlobal.screenHeight / 448.0f * -16.0f, TheText.Get(Header));
    }
}

void CMenuManager::DrawWindowedText(float x, float y, float width, char *Header, char *Body, uint8 align)
{
    CRect TextBox;

    CFont::SetWrapx(x + width - RsGlobal.screenWidth / 640.0f * 10.0f);
    CFont::SetRightJustifyWrap(x - width + RsGlobal.screenWidth / 640.0f * 10.0f);
    CFont::SetCentreSize(width + RsGlobal.screenWidth / 640.0f * 10.0f * -2.0f);
    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetOrientation(align);
    CFont::SetScale(StretchY(1.0f));
    CFont::GetTextRect(&TextBox, x, y, TheText.Get(Body));
    TextBox.left -= 4.0f;
    TextBox.bottom += StretchY(22.0f);
    CSprite2d::DrawRect(TextBox, CRGBA(0, 0, 0, 190));

    CFont::SetColor(CRGBA(225, 225, 225, 255));
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetEdge(2);
    CFont::SetOrientation(FO_LEFT);
    CFont::SetFontStyle(FO_FONT_STYLE_BANK);
    CFont::SetScale(RsGlobal.screenHeight / 448.0f * 1.4f);
    CFont::SetWrapx(TextBox.right);
    if (Header && Header[0])
        CFont::PrintString(TextBox.left + RsGlobal.screenWidth / 640.0f * 20.0f,
                           TextBox.top - RsGlobal.screenHeight / 448.0f * 16.0f, TheText.Get(Header));

    if (Body && Body[0])
    {
        CFont::SetWrapx(x + width - RsGlobal.screenWidth / 640.0f * 10.0f);
        CFont::SetRightJustifyWrap(x - width + RsGlobal.screenWidth / 640.0f * 10.0f);
        CFont::SetCentreSize(width + RsGlobal.screenWidth / 640.0f * 10.0f * -2.0f);
        CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
        CFont::SetOrientation(align);
        CFont::SetScale(StretchY(1.0f));
        CFont::SetColor(HudColour.GetRGBA(3));
        CFont::SetDropShadowPosition(2);
        CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        CFont::PrintString(x, RsGlobal.screenHeight / 448.0f * 15.0f + y, TheText.Get(Body));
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
    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetCentreSize(RsGlobal.screenWidth / 640.0f * 430.0f);
    CFont::SetOrientation(FO_CENTRE);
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
