// The toolkit's WAMR layer: one runtime per game, one module instance per mod (each with its own stack and linear
// memory), calls that turn a trap into a fault instead of reaching the game. It knows nothing of mods' manifests or the
// game: toolkit/core/mod.h and the loader build on it.
#pragma once

#include "wasm_export.h"

#include <stdint.h>

#include <string>
#include <vector>

namespace gta_toolkit
{

// a mod's WebAssembly operand and call stack, in bytes
const uint32_t kModStackSize = 64 * 1024;
// the heap WAMR would add to a mod's memory for the host's allocations: none, the interface never allocates in a mod
const uint32_t kModHostHeapSize = 0;

struct Module
{
    std::vector<uint8_t> bytes;  // WAMR keeps pointers into them until the module is unloaded
    wasm_module_t module = nullptr;
    wasm_module_inst_t instance = nullptr;
    wasm_exec_env_t execEnv = nullptr;
};

// The result of a call into a mod: ok, or the fault (WAMR's exception text: a trap, an out-of-bounds access, the
// instruction budget).
struct CallResult
{
    bool ok;
    std::string fault;
};

// Starts WAMR with the system allocator and registers the "gta" imports (natives must outlive the runtime). False,
// logged, if WAMR can't start.
bool RuntimeInit(NativeSymbol *natives, uint32_t count);
void RuntimeShutdown();

// Loads a module from its bytes (moved into module.bytes): false with WAMR's reason if it isn't a valid module.
bool ModuleLoad(Module &module, std::vector<uint8_t> &bytes, std::string &error);

// The module's function imports that no registered native provides (by name or signature), as "module.name".
std::vector<std::string> ModuleUnresolvedImports(const Module &module);

// Instantiates a loaded module with kModStackSize and kModHostHeapSize; userData is what the natives get back from
// wasm_runtime_get_user_data. False with the reason.
bool ModuleInstantiate(Module &module, void *userData, std::string &error);

// An export by name, or nullptr.
wasm_function_inst_t ModuleLookup(const Module &module, const char *name);

// Calls a function with argc 32-bit cells in argv (results come back in argv), then clears any exception so the
// instance stays callable.
CallResult ModuleCall(Module &module, wasm_function_inst_t function, uint32_t argc, uint32_t *argv);

// Frees everything the module holds; safe on a module that never loaded.
void ModuleFree(Module &module);

}  // namespace gta_toolkit
