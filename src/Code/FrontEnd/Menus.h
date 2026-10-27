// The menu screens' table (aScreens, defined in Menus.cpp). The DWARF has sMenuScreen as a type with no members, so
// the members below are named by us, not the original (unconfirmed), and laid out from how Frontend_PC.cpp reads
// aScreens: 0xe2 bytes a screen, twelve entries of 0x12 bytes from 0xa.
#pragma once

#include "../Core/dma.h"

struct sMenuEntry
{
    uint8 m_nAction;  // what selecting it does (names ours)
    char m_szName[8];  // GXT key of its text
    uint8 m_Unknown9;
    int8 m_nTargetMenu;  // the screen it leads to
    uint8 m_Unknown11;
    int16 m_nX;
    int16 m_nY;
    uint8 m_Unknown10[2];
};

typedef struct
{
    char m_szTitle[8];
    int8 m_nParentScreen;  // the screen going back leads to (names ours)
    int8 m_nParentOption;  // the option selected there
    sMenuEntry m_aEntries[12];
} sMenuScreen;

// defined in Menus.cpp
extern "C" sMenuScreen aScreens[51];
