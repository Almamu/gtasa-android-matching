// What the generated hook wrappers (toolkit/gen/genhooks.py) call: each hook's arguments as 32-bit cells (handles for
// pool objects, floats by their bits), in the order of hooks.csv's args column.
#pragma once

#include "hooks.gen.h"

#include <stdint.h>

#include <string>

namespace gta_toolkit
{
namespace hooks
{

// Before the game function (or its replacement) runs: the observers' before exports, in load order.
void Before(HookId hook, const uint32_t *cells, uint32_t count);

// After it ran: the observers' after exports in load order, then the hook's own work (the toolkit's start after
// game.init, every mod's on_frame after game.process, an event's on_<name> exports).
void After(HookId hook, const uint32_t *cells, uint32_t count);

// A replaceable hook: runs the winning mod's replacement and returns true with its result in *result, or false when
// no mod holds the hook (or its replacement failed): then the original runs.
bool Replace(HookId hook, uint32_t *cells, uint32_t count, uint32_t *result);

}  // namespace hooks

// Where the game looks for mods: $GTASA_MODS_DIR if set (tests, development), else mods/ in the user area.
std::string ModsDir();

}  // namespace gta_toolkit
