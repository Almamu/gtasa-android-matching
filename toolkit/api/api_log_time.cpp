// Logging and time (contracts/mod-abi.md "Imports, version 1").
#include "api.h"

#include "../core/mod.h"
#include "game.h"
#include "registry.h"

namespace gta_toolkit
{

void Import_log(wasm_exec_env_t execEnv, uint32_t text, uint32_t len)
{
    Mod *mod = CallingMod(execEnv);
    const char *bytes = (const char *)ModRange(execEnv, text, len);
    if (!mod || !bytes)
        return;  // a range outside the mod's memory: nothing logged, nothing read
    ModLog(mod->Label().c_str(), mod->logRate, bytes, len);
}

int32_t Import_frame_counter(wasm_exec_env_t)
{
    return game::FrameCounter();
}

int32_t Import_time_ms(wasm_exec_env_t)
{
    return game::TimeMs();
}

}  // namespace gta_toolkit
