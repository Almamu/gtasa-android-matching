#include "budget.h"

#include "../api/game.h"
#include "wasm_exec_env.h"

namespace gta_toolkit
{

bool CallMod(Mod &mod, wasm_function_inst_t function, uint32_t argc, uint32_t *argv, const std::string &what)
{
    wasm_runtime_set_instruction_count_limit(mod.module.execEnv, kHardBudget);
    CallResult call = ModuleCall(mod.module, function, argc, argv);
    // what's left (thirdparty/patches/wamr-2.4.5/instruction-count-writeback.patch): the call used the rest
    int left = mod.module.execEnv->instructions_to_execute;
    int used = left >= 0 ? kHardBudget - left : 0;
    if (used > mod.maxInstructions)
        mod.maxInstructions = used;
    if (!call.ok)
    {
        if (call.fault == "instruction limit exceeded")
            Disable(mod, what + ": over its budget of " + std::to_string(kHardBudget) + " instructions");
        else
            Disable(mod, what + ": " + call.fault);
        return false;
    }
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
    return true;
}

}  // namespace gta_toolkit
