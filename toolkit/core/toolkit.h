// The toolkit's entry points, called by the hooks (and by the host test program in place of the game).
#pragma once

#include "mod.h"

#include <vector>

namespace gta_toolkit
{

// The interface version this toolkit offers (contracts/mod-abi.md).
const uint32_t kApiVersion = 1;

// Starts the runtime and loads every mod in modsDir, in load order, then runs each one's on_init. Logs one line per
// mod (loaded, refused or disabled, with the reason) or "none found". Returns how many mods are running.
int Start(const char *modsDir);

// Once per game frame: every running mod's on_frame. A mod that faults is disabled.
void Frame();

// Frees every mod and the runtime.
void Shutdown();

// Every mod found, in load order, whatever its state.
const std::vector<Mod *> &Mods();

}  // namespace gta_toolkit
