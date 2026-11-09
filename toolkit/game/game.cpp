// toolkit/api/game.h from the game's own code, the same in every game build (src/'s names).
#include "../api/game.h"

#include "Code/Core/Timer.h"
#include "Code/Core/player.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/Renderer/font.h"
#include "Code/skeleton/skeleton.h"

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

void DrawText(float x, float y, float size, uint32_t rgba, const char *ascii)
{
    // as DisplayFPS (src/Code/Core/Main.cpp) sets the font up, proportional; a character cell is ScaleY * 16 pixels
    // high (CFont::GetHeight's ScaleY * 32 / 2, without its line spacing)
    float height = (float)RsGlobal.screenHeight;
    GxtChar text[256];
    AsciiToGxtChar(ascii, text);
    CFont::SetBackground(false, false);
    CFont::SetScale(size * height / 16.0f);
    CFont::SetOrientation(FO_LEFT);
    CFont::SetJustify(false);
    CFont::SetWrapx((float)RsGlobal.screenWidth * 4.0f);
    CFont::SetProportional(true);
    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetEdge(0);
    CFont::SetDropShadowPosition(0);
    CFont::SetColor(CRGBA(rgba >> 24, (rgba >> 16) & 0xff, (rgba >> 8) & 0xff, rgba & 0xff));
    CFont::PrintString(x * height, y * height, text);
}

float ScreenAspect()
{
    return RsGlobal.screenHeight ? (float)RsGlobal.screenWidth / (float)RsGlobal.screenHeight : 1.0f;
}

void TestSetWantedLevel(int32_t level)
{
    // from this object, so the call goes through the link's --wrap like the game's own
    if (CPlayerPed *player = FindPlayerPed(-1))
        player->SetWantedLevel(level);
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
