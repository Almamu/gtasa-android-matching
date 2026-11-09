// Instruction budgets (research R6): every call into a mod runs with a limit on the instructions it may execute, the
// same on every platform and machine. Over the soft limit is reported (once per 300 frames per mod); reaching the
// hard limit ends the call and disables the mod (FR-009).
#pragma once

#include "mod.h"

#include <string>

namespace gta_toolkit
{

// per call into a mod, in WebAssembly instructions; see research R6 for how they were set
const int kSoftBudget = 2000000;
const int kHardBudget = 10000000;

// Calls one of a mod's exports with argc cells in argv (the result comes back in argv[0]) under the budget. A fault
// (a trap, an out-of-bounds access, the hard limit) disables the mod with "<what>: <fault>" and returns false.
bool CallMod(Mod &mod, wasm_function_inst_t function, uint32_t argc, uint32_t *argv, const std::string &what);

}  // namespace gta_toolkit
