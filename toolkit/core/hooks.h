// What the generated hook wrappers (toolkit/gen/genhooks.py) call: each hook's arguments as 32-bit cells (handles for
// pool objects, floats by their bits), in the order of hooks.csv's args column. The host test program calls the same
// functions in the game's order, in place of the wrappers.
#pragma once

#include "hooks.gen.h"

#include <stdint.h>

#include <string>

namespace gta_toolkit
{

struct Mod;

namespace hooks
{

// Before the game function (or its replacement) runs: the observers' before exports, in load order.
void Before(HookId hook, const uint32_t *cells, uint32_t count);

// After it ran: the observers' after exports in load order, then the hook's own work (the toolkit's start after
// game.init; every mod's on_frame after game.process).
void After(HookId hook, const uint32_t *cells, uint32_t count);

// An event hook: each running mod's on_<name> export in load order (event.new_game -> on_new_game). event.render also
// lets the mods draw (DrawingMod), then draws the toolkit's own notices and the text.
void Event(HookId hook, const uint32_t *cells, uint32_t count);

// A replaceable hook: runs the winning mod's replacement and returns true with its result in *result, or false when
// no mod holds the hook (or its replacement failed): then the original runs.
bool Replace(HookId hook, uint32_t *cells, uint32_t count, uint32_t *result);

// Finds a loaded mod's hook and event exports, checking their signatures; false with the reason (the mod is then
// refused) if one has the wrong signature, or the manifest observes or replaces a hook the game doesn't have.
bool BindExports(Mod &mod, std::string &error);

// The mod whose on_render is running, or nullptr outside event.render's calls: the only time it may draw.
Mod *DrawingMod();

}  // namespace hooks

// Where the game looks for mods: $GTASA_MODS_DIR if set (tests, development; a relative one from the directory the
// game started in), else mods/ in the user area.
std::string ModsDir();

}  // namespace gta_toolkit
