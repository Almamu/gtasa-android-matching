// What the interface's functions need from the game. The game builds implement it with the game's own code (names
// from src/ and the DWARF); the host test program with its stub (toolkit/host/game_stub.cpp). Kept small and
// game-neutral, so toolkit/api's checks are the same in both.
#pragma once

#include <stdint.h>

namespace gta_toolkit
{
namespace game
{

// The game's frame counter (CTimer::m_FrameCounter).
int32_t FrameCounter();

// Game time in milliseconds (CTimer::m_snTimeInMilliseconds).
int32_t TimeMs();

// Handles (task T033): a pool object from its script reference, nullptr if the handle doesn't name a live one (a
// stale reference, a slot out of range); and an object's reference, -1 for nullptr.
void *PedFromHandle(int32_t handle);
void *VehicleFromHandle(int32_t handle);
void *ObjectFromHandle(int32_t handle);
int32_t PedHandle(void *ped);
int32_t VehicleHandle(void *vehicle);
int32_t ObjectHandle(void *object);

// Every live ped's handle and position, in pool order (for the toolkit's own functions, api_world.cpp): calls
// visit(handle, x, y, z, context) for each.
void ForEachPed(void (*visit)(int32_t handle, float x, float y, float z, void *context), void *context);

// The game's own data files, through its file layer (OS_FileOpen with OSFDA_Storage, src/OSWrapper/OS_BASE/OS/
// OSFile.h), so Android's OBB and APK reads work as for the game: read only. nullptr if path isn't there.
void *GameFileOpen(const char *path);
int32_t GameFileRead(void *file, void *buffer, int32_t len);
int32_t GameFileSize(void *file);
bool GameFileSeek(void *file, int32_t position);
void GameFileClose(void *file);

// Whether a loading screen is up (CLoadingScreen::IsActive): no mod draws then.
bool InLoadingScreen();

// Whether the title menu (the mobile menu) is showing.
bool InTitleMenu();

// Starts a new game the way the title menu's Start Game does with no saves (MainMenuScreen::OnStartGame in
// src/Code/FrontEnd/MobileMenu.cpp: Menu_PopulateSaves, Menu_NewGame, then the menu closes). The test mode's way
// into a game.
void StartNewGame();

// Queues one line of ASCII text in the game's font buffer: x, y and size are fractions of the screen's height (size
// is a character's height), rgba is 0xRRGGBBAA.
void DrawText(float x, float y, float size, uint32_t rgba, const char *ascii);

// The screen's width over its height.
float ScreenAspect();

// The test mode's call of the replaceable test hook (player.set_wanted_level): the player's
// CPlayerPed::SetWantedLevel(level), through the hook as the game's own calls go.
void TestSetWantedLevel(int32_t level);

// Draws the text the mods and the toolkit queued in the game's font buffer this frame (CFont::RenderFontBuffer), if
// they queued any.
void FlushText();

// Ends the program with status (the test mode's verdict), without the game's own shutdown.
void Exit(int status);

}  // namespace game
}  // namespace gta_toolkit
