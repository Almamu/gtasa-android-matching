// Finding and loading mods. For now bare modules (*.wasm) in one folder, by file name; packages (.gtamod), the user
// area's mods folder and order.cfg come with task T028.
#include "manifest.h"
#include "toolkit.h"

#include "../api/registry.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

namespace gta_toolkit
{

namespace
{

std::vector<Mod *> g_mods;

// An export's expected signature: its parameters and results as WAMR value kinds.
struct ExportSig
{
    const char *name;
    int params;
    const wasm_valkind_t *paramKinds;
    int results;  // 0 or 1, an i32
};

const ExportSig kOnInit = {"on_init", 0, nullptr, 1};
const ExportSig kOnFrame = {"on_frame", 0, nullptr, 0};

bool ReadFile(const std::string &path, std::vector<uint8_t> &out)
{
    FILE *file = fopen(path.c_str(), "rb");
    if (!file)
        return false;
    uint8_t buffer[16384];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), file)) > 0)
        out.insert(out.end(), buffer, buffer + n);
    bool ok = !ferror(file);
    fclose(file);
    return ok;
}

// The export if the mod defines it with the right signature; nullptr if it doesn't define it. A wrong signature
// refuses the mod (sets error).
wasm_function_inst_t FindExport(Mod &mod, const ExportSig &sig, std::string &error)
{
    wasm_function_inst_t function = ModuleLookup(mod.module, sig.name);
    if (!function)
        return nullptr;
    wasm_module_inst_t instance = mod.module.instance;
    bool ok = (int)wasm_func_get_param_count(function, instance) == sig.params &&
              (int)wasm_func_get_result_count(function, instance) == sig.results;
    if (ok && sig.params)
    {
        wasm_valkind_t kinds[8];
        wasm_func_get_param_types(function, instance, kinds);
        for (int i = 0; i < sig.params; i++)
            ok = ok && kinds[i] == sig.paramKinds[i];
    }
    if (ok && sig.results)
    {
        wasm_valkind_t kind;
        wasm_func_get_result_types(function, instance, &kind);
        ok = kind == WASM_I32;
    }
    if (!ok)
        error = std::string("exports ") + sig.name + " with the wrong signature (contracts/mod-abi.md)";
    return ok ? function : nullptr;
}

// found -> loaded or refused, without running any of the mod's code.
void Load(Mod &mod, const std::string &path)
{
    std::vector<uint8_t> bytes;
    if (!ReadFile(path, bytes))
    {
        Refuse(mod, "can't read the file");
        return;
    }
    std::string error;
    if (!ParseManifest(bytes.data(), bytes.size(), mod.manifest, error))
    {
        mod.manifest = Manifest();
        Refuse(mod, error);
        return;
    }
    for (size_t i = 0; i < g_mods.size(); i++)
        if (g_mods[i] != &mod && g_mods[i]->manifest.id == mod.manifest.id && g_mods[i]->state != ModState::Refused)
        {
            Refuse(mod, "id \"" + mod.manifest.id + "\" is already used by " + g_mods[i]->file);
            return;
        }
    if (mod.manifest.apiVersion > kApiVersion)
    {
        Refuse(mod, "needs interface " + std::to_string(mod.manifest.apiVersion) + ", this game has " +
                        std::to_string(kApiVersion));
        return;
    }
    if (!ModuleLoad(mod.module, bytes, error))
    {
        Refuse(mod, "not a valid module: " + error);
        return;
    }
    std::vector<std::string> missing = ModuleUnresolvedImports(mod.module);
    if (!missing.empty())
    {
        Refuse(mod, "imports " + missing[0] + ", which this game doesn't have (or with another signature)");
        return;
    }
    if (!ModuleInstantiate(mod.module, &mod, error))
    {
        Refuse(mod, error);
        return;
    }
    mod.state = ModState::Loaded;
}

void Init(Mod &mod)
{
    std::string error;
    wasm_function_inst_t onInit = FindExport(mod, kOnInit, error);
    if (error.empty())
        FindExport(mod, kOnFrame, error);
    if (!error.empty())
    {
        Refuse(mod, error);
        return;
    }
    if (onInit)
    {
        uint32_t result = 0;
        CallResult call = ModuleCall(mod.module, onInit, 0, &result);
        if (!call.ok)
        {
            Disable(mod, "on_init: " + call.fault);
            return;
        }
        if (result)
        {
            Disable(mod, "on_init returned " + std::to_string((int32_t)result));
            return;
        }
    }
    Start(mod);
    Log("%s: loaded (%s %s)", mod.Label().c_str(), mod.manifest.name.c_str(), mod.manifest.version.c_str());
}

}  // namespace

int Start(const char *modsDir)
{
    uint32_t count;
    NativeSymbol *imports = Imports(&count);
    if (!RuntimeInit(imports, count))
        return 0;

    std::vector<std::string> files;
    if (DIR *folder = opendir(modsDir))
    {
        while (struct dirent *entry = readdir(folder))
        {
            size_t n = strlen(entry->d_name);
            if (n > 5 && strcmp(entry->d_name + n - 5, ".wasm") == 0)
                files.push_back(entry->d_name);
        }
        closedir(folder);
    }
    if (files.empty())
    {
        Log("none found in %s", modsDir);
        return 0;
    }
    // bytewise, the same on every platform
    std::sort(files.begin(), files.end());
    for (size_t i = 0; i < files.size(); i++)
    {
        Mod *mod = new Mod();
        mod->file = files[i];
        mod->loadOrder = (int)i;
        g_mods.push_back(mod);
        Load(*mod, std::string(modsDir) + "/" + files[i]);
    }
    int running = 0;
    for (size_t i = 0; i < g_mods.size(); i++)
        if (g_mods[i]->state == ModState::Loaded)
        {
            Init(*g_mods[i]);
            running += g_mods[i]->Running();
        }
    return running;
}

void Frame()
{
    for (size_t i = 0; i < g_mods.size(); i++)
    {
        Mod &mod = *g_mods[i];
        if (!mod.Running())
            continue;
        wasm_function_inst_t onFrame = ModuleLookup(mod.module, "on_frame");
        if (!onFrame)
            continue;
        CallResult call = ModuleCall(mod.module, onFrame, 0, nullptr);
        if (!call.ok)
            Disable(mod, "on_frame: " + call.fault);
    }
}

void Shutdown()
{
    for (size_t i = 0; i < g_mods.size(); i++)
    {
        ModuleFree(g_mods[i]->module);
        delete g_mods[i];
    }
    g_mods.clear();
    RuntimeShutdown();
}

const std::vector<Mod *> &Mods()
{
    return g_mods;
}

}  // namespace gta_toolkit
