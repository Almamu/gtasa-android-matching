// The hooks' dispatch (contracts/hooks.md): the mods' observers, replacements and events, in load order, and the
// toolkit's own work at its hooks.
#include "hooks.h"

#include "../api/game.h"
#include "../backend/backend.h"
#include "budget.h"
#include "mod.h"
#include "permissions.h"
#include "testmode.h"
#include "toolkit.h"

#include <chrono>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

namespace gta_toolkit
{

namespace
{

// the directory the game started in: the game changes directory before game.init, so a relative $GTASA_MODS_DIR is
// resolved against this, taken when the program starts
std::string StartDir()
{
    char dir[4096];
    return getcwd(dir, sizeof(dir)) ? dir : ".";
}
const std::string g_startDir = StartDir();

Mod *g_drawing;

// a hook's export names: hook_<id with '_' for '.'>[_before|_after]
std::string ExportBase(int hook)
{
    std::string id = kHookNames[hook];
    for (size_t i = 0; i < id.size(); i++)
        if (id[i] == '.')
            id[i] = '_';
    return "hook_" + id;
}

// an event hook's export: on_<the id's last part> (event.new_game -> on_new_game)
std::string EventExport(int hook)
{
    std::string id = kHookNames[hook];
    return "on_" + id.substr(id.rfind('.') + 1);
}

int HookIndex(const std::string &id)
{
    for (int i = 0; i < Hook_count; i++)
        if (id == kHookNames[i])
            return i;
    return -1;
}

// The export if the mod defines it with these parameters (WAMR kinds as letters, i or f) and result (v, i or f);
// nullptr if it doesn't define it. A wrong signature sets error.
wasm_function_inst_t Lookup(Mod &mod, const std::string &name, const char *params, char result, std::string &error)
{
    wasm_function_inst_t function = ModuleLookup(mod.module, name.c_str());
    if (!function)
        return nullptr;
    wasm_module_inst_t instance = mod.module.instance;
    uint32_t count = (uint32_t)strlen(params);
    bool ok = wasm_func_get_param_count(function, instance) == count &&
              wasm_func_get_result_count(function, instance) == (result == 'v' ? 0u : 1u);
    wasm_valkind_t kinds[16];
    if (ok && count && count <= 16)
    {
        wasm_func_get_param_types(function, instance, kinds);
        for (uint32_t i = 0; i < count; i++)
            ok = ok && kinds[i] == (params[i] == 'f' ? WASM_F32 : WASM_I32);
    }
    if (ok && result != 'v')
    {
        wasm_func_get_result_types(function, instance, kinds);
        ok = kinds[0] == (result == 'f' ? WASM_F32 : WASM_I32);
    }
    if (!ok)
    {
        error = "exports " + name + " with the wrong signature (contracts/mod-abi.md, contracts/hooks.md)";
        return nullptr;
    }
    return function;
}

// Calls one of a mod's exports with the hook's cells; a fault disables the mod. The result, if any, in *result.
bool Call(Mod &mod, wasm_function_inst_t function, const uint32_t *cells, uint32_t count, const std::string &what,
          uint32_t *result = nullptr)
{
    uint32_t argv[16] = {};
    if (count > 16)
        return false;
    memcpy(argv, cells, count * sizeof(uint32_t));
    if (!CallMod(mod, function, count, argv, what))
        return false;
    if (result)
        *result = argv[0];
    return true;
}

}  // namespace

std::string ModsDir()
{
    const char *dir = getenv("GTASA_MODS_DIR");
    if (dir && *dir)
        return dir[0] == '/' ? std::string(dir) : g_startDir + "/" + dir;
    return std::string(backend::UserDir()) + "mods";
}

namespace hooks
{

bool BindExports(Mod &mod, std::string &error)
{
    mod.hookBefore.assign(Hook_count, nullptr);
    mod.hookAfter.assign(Hook_count, nullptr);
    mod.hookReplace.assign(Hook_count, nullptr);
    mod.hookEvent.assign(Hook_count, nullptr);
    for (size_t i = 0; i < mod.manifest.observes.size(); i++)
    {
        const std::string &id = mod.manifest.observes[i];
        int hook = HookIndex(id);
        if (hook < 0 || kHookKinds[hook] == HookKind_internal)
        {
            error = "observes " + id + ", which this game doesn't have";
            return false;
        }
        std::string base = ExportBase(hook);
        mod.hookBefore[hook] = Lookup(mod, base + "_before", kHookArgs[hook], 'v', error);
        mod.hookAfter[hook] = Lookup(mod, base + "_after", kHookArgs[hook], 'v', error);
        if (!error.empty())
            return false;
        if (!mod.hookBefore[hook] && !mod.hookAfter[hook])
        {
            error = "observes " + id + " but exports neither " + base + "_before nor " + base + "_after";
            return false;
        }
    }
    for (size_t i = 0; i < mod.manifest.replaces.size(); i++)
    {
        const std::string &id = mod.manifest.replaces[i].first;
        int hook = HookIndex(id);
        if (hook < 0 || kHookKinds[hook] == HookKind_internal)
        {
            error = "replaces " + id + ", which this game doesn't have";
            return false;
        }
        if (kHookKinds[hook] != HookKind_replaceable)
        {
            error = "replaces " + id + ", which can't be replaced (contracts/hooks.md)";
            return false;
        }
        wasm_function_inst_t replacement = Lookup(mod, ExportBase(hook), kHookArgs[hook], kHookResults[hook], error);
        if (!error.empty())
            return false;
        if (!replacement)
        {
            error = "replaces " + id + " but doesn't export " + ExportBase(hook);
            return false;
        }
        // a hook it lost to another mod (toolkit/core/conflicts.h): it loads without this replacement
        bool lost = false;
        for (size_t k = 0; k < mod.lostHooks.size(); k++)
            lost = lost || mod.lostHooks[k] == id;
        if (!lost)
            mod.hookReplace[hook] = replacement;
    }
    for (int hook = 0; hook < Hook_count; hook++)
        if (kHookKinds[hook] == HookKind_event)
        {
            mod.hookEvent[hook] = Lookup(mod, EventExport(hook), kHookArgs[hook], 'v', error);
            if (!error.empty())
                return false;
        }
    return true;
}

namespace
{

// times an entry point into the toolkit for the test mode (testmode::AddToolkitTime)
struct Timed
{
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    ~Timed()
    {
        testmode::AddToolkitTime(
            (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start)
                .count());
    }
};

}  // namespace

void Before(HookId hook, const uint32_t *cells, uint32_t count)
{
    Timed timed;
    const std::vector<Mod *> &mods = Mods();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i]->Running() && mods[i]->hookBefore[hook])
            Call(*mods[i], mods[i]->hookBefore[hook], cells, count, ExportBase(hook) + "_before");
}

void After(HookId hook, const uint32_t *cells, uint32_t count)
{
    Timed timed;
    const std::vector<Mod *> &mods = Mods();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i]->Running() && mods[i]->hookAfter[hook])
            Call(*mods[i], mods[i]->hookAfter[hook], cells, count, ExportBase(hook) + "_after");
    switch (hook)
    {
    case Hook_game_init:
        testmode::Started();  // first: the checks need on_init's log lines too
        Start(ModsDir().c_str());
        break;
    case Hook_game_process:
        Frame();
        testmode::GameFrame();
        break;
    default:
        break;
    }
}

void Event(HookId hook, const uint32_t *cells, uint32_t count)
{
    Timed timed;
    // a loading screen's frames aren't the game's: nothing is drawn on them
    if (hook == Hook_event_render && game::InLoadingScreen())
        return;
    const std::vector<Mod *> &mods = Mods();
    for (size_t i = 0; i < mods.size(); i++)
    {
        Mod &mod = *mods[i];
        if (!mod.Running() || !mod.hookEvent[hook])
            continue;
        if (hook == Hook_event_render)
        {
            g_drawing = &mod;
            mod.drawCalls = 0;
        }
        Call(mod, mod.hookEvent[hook], cells, count, EventExport(hook));
        g_drawing = nullptr;
    }
    if (hook == Hook_event_render)
    {
        // the toolkit's own notice, after the mods' text (research R10): a mod asking for the network
        float y = 0.84f;
        for (size_t i = 0; i < mods.size(); i++)
            if (mods[i]->Running() && permissions::NetworkWaiting(*mods[i]))
            {
                std::string line = mods[i]->manifest.name +
                                   " waits for network permission (mods/permissions.cfg): a permitted mod can send and "
                                   "receive anything, anywhere";
                game::DrawText(0.02f, y, 0.025f, 0xFFD040FFu, line.c_str());
                y -= 0.03f;
            }
        game::FlushText();
        testmode::Render();
    }
}

bool Replace(HookId hook, uint32_t *cells, uint32_t count, uint32_t *result)
{
    Timed timed;
    const std::vector<Mod *> &mods = Mods();
    for (size_t i = 0; i < mods.size(); i++)
        if (mods[i]->Running() && mods[i]->hookReplace[hook])
            // the conflict rules (task T048) leave at most one running mod holding a hook
            return Call(*mods[i], mods[i]->hookReplace[hook], cells, count, ExportBase(hook), result);
    return false;
}

Mod *DrawingMod()
{
    return g_drawing;
}

}  // namespace hooks
}  // namespace gta_toolkit
