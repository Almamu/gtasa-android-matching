// Every import of the interface, registered with WAMR under module "gta" (contracts/mod-abi.md). One table, shared by
// the game builds and the host test program.
#pragma once

#include "wasm_export.h"

#include <stdint.h>

namespace gta_toolkit
{

struct Mod;

// The table, and its length. WAMR keeps it, so it lives for the program.
NativeSymbol *Imports(uint32_t *count);

// The mod a native was called by (the exec env's user data).
Mod *CallingMod(wasm_exec_env_t execEnv);

// A (pointer, length) range in the calling mod's memory as a host pointer, or nullptr if any byte of it is outside
// the mod's memory. Every import checks its ranges with it before touching them (research R17, task T038).
void *ModRange(wasm_exec_env_t execEnv, uint32_t offset, uint32_t length);

}  // namespace gta_toolkit
