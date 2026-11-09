// The game, stubbed for the host test program: a frame counter and a clock that advance one frame at a time, at the
// game's 30 frames per second, and a title menu that a new game closes. The fake pools, player and drawing record
// join as the interface needs them.
#include "game_stub.h"

#include "../api/game.h"
#include "../core/hooks.h"

#include <ctype.h>
#include <string.h>

namespace
{

int32_t g_frame;
bool g_inTitleMenu = true;
bool g_exited;
int g_exitStatus;
std::vector<std::string> g_drawn, g_drawnLastFrame;

}  // namespace

namespace gta_toolkit
{
namespace host
{

int32_t g_wantedLevel;

void AdvanceFrame()
{
    g_frame++;
    g_drawnLastFrame.swap(g_drawn);
    g_drawn.clear();
}

void RecordDrawn(const char *text)
{
    g_drawn.push_back(text);
}

const std::vector<std::string> &DrawnLastFrame()
{
    return g_drawnLastFrame;
}

bool Exited(int *status)
{
    *status = g_exitStatus;
    return g_exited;
}

}  // namespace host

namespace game
{

int32_t FrameCounter()
{
    return g_frame;
}

int32_t TimeMs()
{
    return g_frame * 1000 / 30;
}

// the stub's game data: one file
const char kDefaultDat[] = "# the host stub's data/default.dat\nIDE DATA\\MAPS\\GENERIC\\VEGEPART.IDE\n";

struct StubFile
{
    int32_t position;
};

void *GameFileOpen(const char *path)
{
    std::string p(path);
    for (size_t i = 0; i < p.size(); i++)
        p[i] = p[i] == '\\' ? '/' : (char)tolower((unsigned char)p[i]);
    return p == "data/default.dat" ? new StubFile() : nullptr;
}

int32_t GameFileRead(void *file, void *buffer, int32_t len)
{
    StubFile *f = (StubFile *)file;
    int32_t left = (int32_t)sizeof(kDefaultDat) - 1 - f->position;
    int32_t n = len < left ? len : left;
    memcpy(buffer, kDefaultDat + f->position, n);
    f->position += n;
    return n;
}

int32_t GameFileSize(void *)
{
    return (int32_t)sizeof(kDefaultDat) - 1;
}

bool GameFileSeek(void *file, int32_t position)
{
    if (position < 0 || position > GameFileSize(file))
        return false;
    ((StubFile *)file)->position = position;
    return true;
}

void GameFileClose(void *file)
{
    delete (StubFile *)file;
}

bool InLoadingScreen()
{
    return false;
}

bool InTitleMenu()
{
    return g_inTitleMenu;
}

void StartNewGame()
{
    // what the event.new_game wrapper does around Menu_NewGame in the game
    uint32_t cells[1] = {};
    hooks::Before(Hook_event_new_game, cells, 0);
    g_inTitleMenu = false;
    hooks::After(Hook_event_new_game, cells, 0);
    hooks::Event(Hook_event_new_game, cells, 0);
}

void DrawText(float, float, float, uint32_t, const char *ascii)
{
    host::RecordDrawn(ascii);
}

float ScreenAspect()
{
    return 16.0f / 9.0f;
}

void TestSetWantedLevel(int32_t level)
{
    // what the player.set_wanted_level wrapper does around CPlayerPed::SetWantedLevel in the game
    uint32_t cells[2] = {(uint32_t)PedHandle(PedFromHandle(1)), (uint32_t)level};
    hooks::Before(Hook_player_set_wanted_level, cells, 2);
    uint32_t replaced = 0;
    if (!hooks::Replace(Hook_player_set_wanted_level, cells, 2, &replaced))
        host::g_wantedLevel = level;
    hooks::After(Hook_player_set_wanted_level, cells, 2);
}

void FlushText()
{
}

void Exit(int status)
{
    g_exited = true;
    g_exitStatus = status;
}

}  // namespace game
}  // namespace gta_toolkit
