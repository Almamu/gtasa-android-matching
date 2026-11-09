// toolkit/api/game.h from the game's own code, the same in every game build (src/'s names).
#include "../api/game.h"

#include "Code/Core/Timer.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/Renderer/font.h"

#include <stdio.h>
#include <unistd.h>

// defined in src/Code/FrontEnd/MobileMenuImpl.cpp, which no header declares (MobileMenu.cpp declares it itself)
void Menu_NewGame();

namespace gta_toolkit
{
namespace game
{

int32_t FrameCounter()
{
    return (int32_t)CTimer::m_FrameCounter;
}

int32_t TimeMs()
{
    return (int32_t)CTimer::m_snTimeInMilliseconds;
}

bool InTitleMenu()
{
    return gMobileMenu.IsActive();
}

void StartNewGame()
{
    // StartGameScreen::OnNewGame without its load screen, which it only draws when a game is already being played
    Menu_NewGame();
    gMobileMenu.Exit();
    gMobileMenu.CurrentGameNotResumable = false;
}

void FlushText()
{
    CFont::RenderFontBuffer();
}

void Exit(int status)
{
    fflush(stdout);
    fflush(stderr);
    _exit(status);
}

}  // namespace game
}  // namespace gta_toolkit
