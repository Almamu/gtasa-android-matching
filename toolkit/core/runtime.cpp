// The WAMR layer. Nothing here may crash the game on a bad mod: every failure comes back as an error or a fault.
#include "runtime.h"

#include "log.h"

#include <string.h>

namespace gta_toolkit
{

namespace
{

bool g_initialised;

}  // namespace

bool RuntimeInit(NativeSymbol *natives, uint32_t count)
{
    if (g_initialised)
        return true;
    RuntimeInitArgs args;
    memset(&args, 0, sizeof(args));
    args.mem_alloc_type = Alloc_With_System_Allocator;
    if (!wasm_runtime_full_init(&args))
    {
        Log("can't start the WebAssembly runtime");
        return false;
    }
    if (!wasm_runtime_register_natives("gta", natives, count))
    {
        Log("can't register the game's imports");
        wasm_runtime_destroy();
        return false;
    }
    g_initialised = true;
    return true;
}

void RuntimeShutdown()
{
    if (g_initialised)
        wasm_runtime_destroy();
    g_initialised = false;
}

bool ModuleLoad(Module &module, std::vector<uint8_t> &bytes, std::string &error)
{
    module.bytes.swap(bytes);
    char reason[256] = "";
    module.module = wasm_runtime_load(module.bytes.data(), (uint32_t)module.bytes.size(), reason, sizeof(reason));
    if (!module.module)
    {
        error = reason[0] ? reason : "not a valid module";
        return false;
    }
    return true;
}

std::vector<std::string> ModuleUnresolvedImports(const Module &module)
{
    // WAMR accepts a module whose imports aren't all provided and traps only when one is called: the loader refuses
    // such a module before any of its code runs instead (FR-008)
    std::vector<std::string> missing;
    int32_t count = wasm_runtime_get_import_count(module.module);
    for (int32_t i = 0; i < count; i++)
    {
        wasm_import_t import;
        wasm_runtime_get_import_type(module.module, i, &import);
        if (import.kind == WASM_IMPORT_EXPORT_KIND_FUNC && !import.linked)
            missing.push_back(std::string(import.module_name) + "." + import.name);
    }
    return missing;
}

bool ModuleInstantiate(Module &module, void *userData, std::string &error)
{
    char reason[256] = "";
    module.instance = wasm_runtime_instantiate(module.module, kModStackSize, kModHostHeapSize, reason, sizeof(reason));
    if (!module.instance)
    {
        error = reason[0] ? reason : "can't instantiate it";
        return false;
    }
    module.execEnv = wasm_runtime_create_exec_env(module.instance, kModStackSize);
    if (!module.execEnv)
    {
        error = "can't create its execution environment";
        return false;
    }
    wasm_runtime_set_user_data(module.execEnv, userData);
    return true;
}

wasm_function_inst_t ModuleLookup(const Module &module, const char *name)
{
    return module.instance ? wasm_runtime_lookup_function(module.instance, name) : nullptr;
}

CallResult ModuleCall(Module &module, wasm_function_inst_t function, uint32_t argc, uint32_t *argv)
{
    CallResult result;
    result.ok = wasm_runtime_call_wasm(module.execEnv, function, argc, argv);
    if (!result.ok)
    {
        const char *exception = wasm_runtime_get_exception(module.instance);
        result.fault = exception ? exception : "unknown fault";
        // WAMR words every fault "Exception: <what>"; the reason the toolkit logs is the <what>
        if (result.fault.compare(0, 11, "Exception: ") == 0)
            result.fault.erase(0, 11);
    }
    wasm_runtime_clear_exception(module.instance);
    return result;
}

void ModuleFree(Module &module)
{
    if (module.execEnv)
        wasm_runtime_destroy_exec_env(module.execEnv);
    if (module.instance)
        wasm_runtime_deinstantiate(module.instance);
    if (module.module)
        wasm_runtime_unload(module.module);
    module.execEnv = nullptr;
    module.instance = nullptr;
    module.module = nullptr;
    std::vector<uint8_t>().swap(module.bytes);
}

}  // namespace gta_toolkit
