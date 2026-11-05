// The menu screens' table (aScreens, defined in Menus.cpp). The DWARF has sMenuScreen as a type with no members, so
// the members below are named by us, not the original (unconfirmed), and laid out from how Frontend_PC.cpp reads
// aScreens: 0xe2 bytes a screen, twelve entries of 0x12 bytes from 0xa.
#pragma once

#include "../Core/dma.h"

// the menu screens, aScreens's indices
enum
{
    SCR_STATS,
    SCR_GAME,
    SCR_BRIEF,
    SCR_AUDIO,
    SCR_DISPLAY,
    SCR_MAP,
    SCR_NEWGAME,
    SCR_MISSIONPACKLIST,
    SCR_LOADMISSION,
    SCR_LOADGAME,
    SCR_DELETEGAME,
    SCR_SURETOLOAD,
    SCR_SURETODELETE,
    SCR_LOAD_WARNING,
    SCR_DELETE_WARNING,
    SCR_DELETE_SUCCESS,
    SCR_SAVEGAMELIST,
    SCR_SAVEGAMEPROCEED,
    SCR_SAVE_WARNING_SCR,
    SCR_SAVE_SUCCESS,
    SCR_LOAD_INFO,
    SCR_SAVE_INFO,
    SCR_SAVE_AND_CHEAT_SCR,
    SCR_DEFAULT_DISPLAY,
    SCR_DEFAULT_AUDIO,
    SCR_DEFAULT_CONTROLS,
    SCR_AUDIO_MP3,
    SCR_DISPLAY_ADVANCED,
    SCR_LANGUAGE,
    SCR_ERRORDELETING,
    SCR_ERRORSAVE_PC,
    SCR_ERRORLOAD_PC,
    SCR_ERROR_LOAD_CORRUPT,
    SCR_OPTIONS,
    SCR_MAINMENU,
    SCR_QUIT,
    SCR_GAMEOPT,
    SCR_CONTROLLER_CONFIG_PC,
    SCR_REDEFINE_CHOICE,
    SCR_CONTROLLER_REDEFINE,
    SCR_CONTROLLER_MOUSESETTINGS,
    SCR_CONTROLLER_JOYPADSETTINGS,
    SCR_PAUSEMENU,
    SCR_MAIN,
    SCR_QUITTING_TO_OS,
    SCR_MARKETING,
    SCR_SHOP,
    SCR_CREDITS,
    SCR_RATEAPP,
    SCR_RETRYMISSION,
    SCR_LINK,
    NUM_MENU_PAGES,
};

struct sMenuEntry
{
    uint8 m_nAction;  // what selecting it does (names ours)
    char m_szName[8];  // GXT key of its text
    uint8 m_Unknown9;
    int8 m_nTargetMenu;  // the screen it leads to
    uint8 m_Unknown11;
    int16 m_nX;
    int16 m_nY;
    int8 m_Unknown10[2];
};

typedef struct
{
    char m_szTitle[8];
    int8 m_nParentScreen;  // the screen going back leads to (names ours)
    int8 m_nParentOption;  // the option selected there
    sMenuEntry m_aEntries[12];
} sMenuScreen;

// defined in Menus.cpp
extern "C" sMenuScreen aScreens[NUM_MENU_PAGES];
