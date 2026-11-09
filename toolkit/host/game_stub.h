// The host test program's game stub (game_stub.cpp) and backend (backend_host.cpp).
#pragma once

#include <string>

namespace gta_toolkit
{
namespace host
{

// One frame of the stubbed game.
void AdvanceFrame();

// Whether the test mode ended the run (game::Exit), and its status.
bool Exited(int *status);

// The user area the backend reports.
void SetUserDir(const std::string &dir);

}  // namespace host
}  // namespace gta_toolkit
