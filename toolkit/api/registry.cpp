#include "registry.h"

#include "api.h"

namespace gta_toolkit
{
namespace classes
{
// the game classes' imports (classes.natives.gen.cpp, toolkit/gen/genclasses.py)
NativeSymbol *ClassImports(uint32_t *count);
}  // namespace classes
}  // namespace gta_toolkit

#include <vector>

namespace gta_toolkit
{

namespace
{

// WAMR signatures: i i32, I i64, f f32, F f64; a range argument is written as two i32s (offset, length), checked by
// the native with ModRange (WAMR's own '*' and '~' checks trap the mod instead of returning -2).
NativeSymbol g_imports[] = {
    {"log", (void *)Import_log, "(ii)", nullptr},
    {"frame_counter", (void *)Import_frame_counter, "()i", nullptr},
    {"time_ms", (void *)Import_time_ms, "()i", nullptr},
    {"draw_text", (void *)Import_draw_text, "(fffiii)i", nullptr},
    {"screen_aspect", (void *)Import_screen_aspect, "()f", nullptr},
    {"peds_near", (void *)Import_peds_near, "(ffffii)i", nullptr},
    {"net_connect", (void *)Import_net_connect, "(iiii)i", nullptr},
    {"net_listen", (void *)Import_net_listen, "(ii)i", nullptr},
    {"net_accept", (void *)Import_net_accept, "(i)i", nullptr},
    {"net_send", (void *)Import_net_send, "(iii)i", nullptr},
    {"net_recv", (void *)Import_net_recv, "(iii)i", nullptr},
    {"net_close", (void *)Import_net_close, "(i)i", nullptr},
    {"file_open", (void *)Import_file_open, "(iiii)i", nullptr},
    {"file_read", (void *)Import_file_read, "(iii)i", nullptr},
    {"file_write", (void *)Import_file_write, "(iii)i", nullptr},
    {"file_size", (void *)Import_file_size, "(i)i", nullptr},
    {"file_seek", (void *)Import_file_seek, "(ii)i", nullptr},
    {"file_close", (void *)Import_file_close, "(i)i", nullptr},
};

}  // namespace

NativeSymbol *Imports(uint32_t *count)
{
    // the hand-written imports and the game classes' (toolkit/gen/genclasses.py), in one table WAMR keeps
    static std::vector<NativeSymbol> all;
    if (all.empty())
    {
        all.assign(g_imports, g_imports + sizeof(g_imports) / sizeof(g_imports[0]));
        uint32_t n;
        NativeSymbol *classes = classes::ClassImports(&n);
        all.insert(all.end(), classes, classes + n);
    }
    *count = (uint32_t)all.size();
    return all.data();
}

Mod *CallingMod(wasm_exec_env_t execEnv)
{
    return (Mod *)wasm_runtime_get_user_data(execEnv);
}

void *ModRange(wasm_exec_env_t execEnv, uint32_t offset, uint32_t length)
{
    wasm_module_inst_t instance = wasm_runtime_get_module_inst(execEnv);
    // wasm_runtime_validate_app_addr raises an exception (a trap) for a bad range; the interface returns -2
    // instead, so the range is checked against the memory's size without it
    wasm_memory_inst_t memory = wasm_runtime_get_default_memory(instance);
    if (!memory)
        return nullptr;
    uint64_t size = wasm_memory_get_cur_page_count(memory) * (uint64_t)wasm_memory_get_bytes_per_page(memory);
    if ((uint64_t)offset + length > size)
        return nullptr;
    return wasm_runtime_addr_app_to_native(instance, offset);
}

}  // namespace gta_toolkit
