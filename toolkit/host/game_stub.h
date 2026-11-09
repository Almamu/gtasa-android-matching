// The host test program's game stub and backend (game_stub.cpp, backend_host.cpp).
#pragma once

#include <string>
#include <vector>

namespace gta_toolkit
{
namespace host
{

// One frame of the stubbed game.
void AdvanceFrame();

// Every line the toolkit and the mods logged so far.
const std::vector<std::string> &LoggedLines();

// The user area the backend reports: $GTASA_MODS_HOST_USER, or a fresh directory under the system's temporary one.
void SetUserDir(const std::string &dir);

}  // namespace host
}  // namespace gta_toolkit
