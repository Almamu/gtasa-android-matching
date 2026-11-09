// The unattended test mode (research R12), the same in every game build and in the host test program. Its settings
// come from the environment, or from mods/test.cfg in the mods folder (NAME=value lines) where there is none
// (Android, task T068):
// with GTASA_MODS_TEST=newgame, the title menu renders GTASA_MODS_TEST_MENU_FRAMES frames (default 60) so on_render
// runs there too, then the test mode starts a new game the way the title menu's item does, runs
// GTASA_MODS_TEST_FRAMES game frames (default 900), checks every mod's <name>.expect in the mods folder
// (toolkit/sdk/tests/README.md), logs one verdict line per expectation and exits: 0 if all are met, else 1.
#pragma once

#include <string>

namespace gta_toolkit
{
namespace testmode
{

// Whether the test mode is on.
bool Active();

// The toolkit is about to start (game.init): begins recording the log for the checks.
void Started();

// One frame drawn (event.render): counts the title menu's frames and starts the new game.
void Render();

// One game frame (game.process): counts them and finishes the test.
void GameFrame();

// Checks every <name>.expect in dir against the mods' states and the recorded log; logs "verdict: <name>: ok" or
// "verdict: <name>: FAILED: <why>" for each. Returns the number that failed.
int CheckExpectations(const std::string &dir);

}  // namespace testmode
}  // namespace gta_toolkit
