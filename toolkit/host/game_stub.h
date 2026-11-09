// The host test program's game stub (game_stub.cpp) and backend (backend_host.cpp).
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace gta_toolkit
{
namespace host
{

// the stub's wanted level, which the original CPlayerPed::SetWantedLevel sets
extern int32_t g_wantedLevel;

// One frame of the stubbed game.
void AdvanceFrame();

// game::DrawText's text, kept per frame: what the last frame drew.
void RecordDrawn(const char *text);
const std::vector<std::string> &DrawnLastFrame();

// Whether the test mode ended the run (game::Exit), and its status.
bool Exited(int *status);

// The user area the backend reports.
void SetUserDir(const std::string &dir);

}  // namespace host
}  // namespace gta_toolkit
