#include "budget.h"

#include "../api/game.h"
#include "wasm_exec_env.h"

// The instruction budgets are off for now (maintainer decision, 2026-11-09): calls run without a limit, so a mod that
// never returns hangs the game. Build with -DGTASA_MODS_BUDGETS=1 to turn them back on; research R6 has the numbers.
#ifndef GTASA_MODS_BUDGETS
#define GTASA_MODS_BUDGETS 0
#endif

namespace gta_toolkit
{

bool CallMod(Mod &mod, wasm_function_inst_t function, uint32_t argc, uint32_t *argv, const std::string &what)
{
#if GTASA_MODS_BUDGETS
    wasm_runtime_set_instruction_count_limit(mod.module.execEnv, kHardBudget);
#endif
    CallResult call = ModuleCall(mod.module, function, argc, argv);
#if GTASA_MODS_BUDGETS
    // what's left (thirdparty/patches/wamr-2.4.5/instruction-count-writeback.patch): the call used the rest
    int left = mod.module.execEnv->instructions_to_execute;
    int used = left >= 0 ? kHardBudget - left : 0;
    if (used > mod.maxInstructions)
        mod.maxInstructions = used;
#endif
    if (!call.ok)
    {
        if (call.fault == "instruction limit exceeded")
            Disable(mod, what + ": over its budget of " + std::to_string(kHardBudget) + " instructions");
        else
            Disable(mod, what + ": " + call.fault);
        return false;
    }
#if GTASA_MODS_BUDGETS
    if (used > kSoftBudget)
    {
        int32_t frame = game::FrameCounter();
        if (!mod.softBudgetReported || frame - mod.softBudgetFrame >= 300)
        {
            Log("%s: %s used %d instructions, over the soft budget of %d", mod.Label().c_str(), what.c_str(), used,
                kSoftBudget);
            mod.softBudgetReported = true;
            mod.softBudgetFrame = frame;
        }
    }
#endif
    return true;
}

}  // namespace gta_toolkit
