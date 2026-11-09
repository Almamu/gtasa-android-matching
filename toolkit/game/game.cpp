// toolkit/api/game.h from the game's own code, the same in every game build (src/'s names).
#include "../api/game.h"

#include "Code/Core/Timer.h"
#include "Code/Core/player.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/loadingscreen.h"
#include "Code/Renderer/font.h"
#include "Code/skeleton/skeleton.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"

#include <stdio.h>
#include <unistd.h>

// defined in src/Code/FrontEnd/MobileMenuImpl.cpp, which no header declares (MobileMenu.cpp declares them itself)
void Menu_NewGame();
void Menu_PopulateSaves(bool ForceUpdate);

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

void *GameFileOpen(const char *path)
{
    OSFile file = nullptr;
    return OS_FileOpen(OSFDA_Storage, &file, path, OSFAT_Read) == OSFE_NoError ? file : nullptr;
}

int32_t GameFileRead(void *file, void *buffer, int32_t len)
{
    // OS_FileRead says how it went, not how much it read: what's left of the file says that
    int32_t left = OS_FileSize(file) - OS_FileGetPosition(file);
    int32_t n = len < left ? len : left;
    if (n <= 0)
        return 0;
    return OS_FileRead(file, buffer, n) == OSFE_NoError ? n : -2;
}

int32_t GameFileSize(void *file)
{
    return OS_FileSize(file);
}

bool GameFileSeek(void *file, int32_t position)
{
    return OS_FileSetPosition(file, position) == OSFE_NoError;
}

void GameFileClose(void *file)
{
    OS_FileClose(file);
}

bool InLoadingScreen()
{
    return CLoadingScreen::IsActive();
}

bool InTitleMenu()
{
    return gMobileMenu.IsActive();
}

void StartNewGame()
{
    // what the title menu's Start Game does when there are no saves (MainMenuScreen::OnStartGame, MobileMenu.cpp):
    // the save slots read first (without them, a new game's loading crashed on Android), then the new game
    Menu_PopulateSaves(false);
    Menu_NewGame();
    gMobileMenu.Exit();
}

// lines queued since the last FlushText: the game's own frame never calls RenderFontBuffer twice, so the toolkit only
// does when a mod drew something (the loading screens' frames have no font set up to draw with)
int g_queuedText;

void DrawText(float x, float y, float size, uint32_t rgba, const char *ascii)
{
    g_queuedText++;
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
    if (!g_queuedText)
        return;
    g_queuedText = 0;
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
