#include "../Core/dma.h"
#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Core/Game.h"
#include "../Core/controllerconfig.h"
#include "../Audio/AudioEngine.h"
#include "../Control/cheat.h"
#include "../Control/script.h"
#include "../FrontEnd/Frontend.h"
#include "../FrontEnd/MobileMenu.h"
#include "../FrontEnd/MobileSettings.h"
#include "../FrontEnd/hud.h"
#include "../FrontEnd/loadingscreen.h"
#include "../SaveLoad/GenericGameStorage.h"
#include "../SaveLoad/pcsave.h"
#include "../Text/text.h"
#include "../skeleton/skeleton.h"

// defined in osw.cpp (no header of theirs is known)
extern uint32 gGameState;
extern int32 startupDeactivate;
extern RwBool RwInitialized;
extern int32 WasForegroundApp;
extern bool bFirstTime;
void CheckAniso();
void UpdateInput();

// defined elsewhere in the game (no header of theirs is known)
extern int32 SkipBankLoader;
bool NeedsAmazonDownload();
bool ProcessDataDownload();
void SendLanguageToSC();
void InitialiseGame();
void OS_ThreadSleep(int);
bool OS_ServiceAppCommand(const char *cmd, const char *args);

int AllowMissionReplay;

bool SkipIntroCutscene;

bool IsPlayingGame()
{
    return gGameState == 9;
}

void DoGameState()
{
    static bool needsDownload;
    bool isInDownload;
    int curPercent;
    bool InitInMovie;
    bool InitIsDone;

    switch (gGameState)
    {
        case 0:
        {
            gMobileMenu.Initialize();

            gGameState = 5;

            break;
        }

        case 1:
        {
            gGameState = 2;

            break;
        }

        case 2:
        {
            CPad::UpdatePads();

            if (startupDeactivate || ControlsManager.GetJoyButtonJustDown() ||
                CPad::GetPad(0)->NewState.CheckForInput() ||
                CPad::GetPad(0)->GetLeftMouseButtonJustDown() ||
                CPad::GetPad(0)->GetReturnJustDown() ||
                CPad::GetPad(0)->GetKeyJustDown(' ') ||
                CPad::GetPad(0)->GetAltJustDown() ||
                CPad::GetPad(0)->GetTabJustDown())
            {
                gGameState++;
            }

            break;
        }

        case 3:
        {
            gGameState = 4;

            break;
        }

        case 4:
        {
            CPad::UpdatePads();

            if (startupDeactivate || ControlsManager.GetJoyButtonJustDown() ||
                CPad::GetPad(0)->NewState.CheckForInput() ||
                CPad::GetPad(0)->GetLeftMouseButtonJustDown() ||
                CPad::GetPad(0)->GetReturnJustDown() ||
                CPad::GetPad(0)->GetKeyJustDown(' ') ||
                CPad::GetPad(0)->GetAltJustDown() ||
                CPad::GetPad(0)->GetTabJustDown())
            {
                gGameState++;
            }

            break;
        }

        case 5:
        {
            if (!CGame::InitialiseEssentialsAfterRW())
            {
                RsGlobal.quit = TRUE;
            }

            CGame::InitialiseCoreDataAfterRW();

            gGameState = 6;

            CheckAniso();

            break;
        }

        case 6:
        {
            needsDownload = NeedsAmazonDownload();

            if (!needsDownload)
            {
                gMobileMenu.InitForTitle();
            }
            else
            {
                gMobileMenu.InitForDownload();
            }

            SkipBankLoader = 0;
            gGameState = 7;

            SendLanguageToSC();

            break;
        }

        case 7:
        {
            RsGlobal.maxFPS = 30;

            RsEventHandler(rsFRONTENDIDLE, NULL);

            if (needsDownload)
            {
                needsDownload = ProcessDataDownload();
            }

            if (!gMobileMenu.WantsToLoad)
            {
                break;
            }
        }

        case 8:
        {
            AudioEngine.StartLoadingTune();

            CLoadingScreen::DoPCScreenChange(0, 1);

            if (gMobileMenu.WantsToLoad)
            {
                CLoadingScreen::SetChunksToLoad(30, true);
            }

            InitialiseGame();

            gGameState = 9;
            FrontEndMenuManager.m_MainMenu = false;

            AudioEngine.InitialisePostLoading();

            if (!gMobileMenu.WantsToLoad)
            {
                CLoadingScreen::Shutdown(false);
            }

            break;
        }

        case 9:
        {
            RsGlobal.maxFPS = (!gMobileMenu.IsActive() && MobileSettings::Get(MS_FrameLimiter)) ? 20 : 30;

            float microsecondsPassed =
                CTimer::GetCurrentTimeInCycles() / (CTimer::GetCyclesPerMillisecond() * 0.001f);

            if (RwInitialized && microsecondsPassed > 1000000.0f / RsGlobal.maxFPS)
            {
                UpdateInput();

                RsEventHandler(rsIDLE, (void *)TRUE);
            }
            else
            {
                OS_ThreadSleep(100);
            }

            break;
        }
    }

    if (!WasForegroundApp)
    {
        WasForegroundApp = TRUE;
    }
}

bool DoGameRestart()
{
    RwInitialized = FALSE;

    FrontEndMenuManager.UnloadTextures();

    if (gMobileMenu.m_WantsToRestartGame)
    {
        CCheat::ResetCheats();
        CPad::StopPadsShaking();

        CTimer::Stop();

        if (gMobileMenu.WantsToLoad)
        {
            CGame::ShutDownForRestart();
            CGame::InitialiseWhenRestarting();

            gMobileMenu.WantsToLoad = false;
        }
        else if (bFirstTime)
        {
            CTimer::Stop();

            gGameState = 8;
        }
        else
        {
            CCheat::ResetCheats();

            CGame::ShutDownForRestart();
            CTimer::Stop();

            CGame::InitialiseWhenRestarting();
            gMobileMenu.m_WantsToRestartGame = false;
        }

        bFirstTime = false;
        gMobileMenu.m_WantsToRestartGame = false;

        CLoadingScreen::Shutdown(false);

        return true;
    }

    if (gGameState == 9)
    {
        CGame::Shutdown();
    }

    if (!NeedsAmazonDownload())
    {
        AudioEngine.Shutdown();
    }

    return false;
}

void SaveCheckpoint(const char *Scriptname, int index)
{
}

eSaveTypes SaveGameStateType = eNormalSave;
int missionReplaySetting;
int IsOddJob;
int CPIndex;
char lastScriptname[16];

bool SaveGameForPause(eSaveTypes state, char *Scriptname)
{
    CTimer::Suspend();

    if (state == eStartmissionSave)
    {
        OS_ServiceAppCommand("Analytic", Scriptname);
    }

    SaveGameStateType = state;

    bool DidSave = false;
    int saveSlot = 9;

    if (!(state == eCheckpointSave || state == eOddjobSave) && state != eStartmissionSave &&
        CTheScripts::bAlreadyRunningAMissionScript && state != eExitSave)
    {
        saveSlot = 8;
    }

    if ((state == eAutoSave && !CTheScripts::bAlreadyRunningAMissionScript) ||
        (state == eTeminateSave && !CTheScripts::bAlreadyRunningAMissionScript))
    {
        saveSlot = 8;
    }

    if (gGameState == 9 &&
        (state == eCheckpointSave || state == eStartmissionSave ||
         (state == eOddjobSave && !CTheScripts::bAlreadyRunningAMissionScript) ||
         (state == eAutoSave && !CTheScripts::bAlreadyRunningAMissionScript) ||
         (state == eTeminateSave && !CTheScripts::bAlreadyRunningAMissionScript) ||
         (state == eExitSave && !CTheScripts::bAlreadyRunningAMissionScript)))
    {
        if (state == eCheckpointSave || state == eOddjobSave)
        {
            GxtChar *pString = TheText.Get("CKP_SAV");
            CHud::SetHelpMessage("CKP_SAV", pString, false, false, false, 0);
        }

        PcSaveHelper.SaveSlot(saveSlot, true);

        if (CGenericGameStorage::GetStorageFailed())
        {
            CGenericGameStorage::SetStorageFailed(false);
            gMobileMenu.SaveFailed();
        }

        PcSaveHelper.PopulateSlotInfo();

        CTimer::Resume();

        DidSave = true;

        return DidSave;
    }

    CTimer::Resume();

    return DidSave;
}

bool IsSaveGameForPause()
{
    return CGenericGameStorage::CheckSlotDataValid(9, false);
}
