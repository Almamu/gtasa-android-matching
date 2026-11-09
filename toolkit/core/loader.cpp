// Finding and loading mods (FR-006, FR-008): every *.wasm and *.gtamod in the mods folder, in load order, each checked
// before any of its code runs, then each one's on_init.
#include "budget.h"
#include "conflicts.h"
#include "hooks.h"
#include "manifest.h"
#include "net.h"
#include "permissions.h"
#include "toolkit.h"

#include "../api/registry.h"
#include "../backend/backend.h"

#include <algorithm>
#include <string>
#include <vector>

namespace gta_toolkit
{

namespace
{

std::vector<Mod *> g_mods;
bool g_started;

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

bool EndsWith(const std::string &s, const char *suffix)
{
    size_t n = std::char_traits<char>::length(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

// order.cfg: one mod id per line, blank lines and # comments ignored
std::vector<std::string> ReadOrder(const std::string &dir)
{
    std::vector<std::string> ids;
    std::vector<uint8_t> bytes;
    if (!backend::ReadFile((dir + "/order.cfg").c_str(), bytes, 64 * 1024))
        return ids;
    std::string text(bytes.begin(), bytes.end()), line;
    for (size_t i = 0; i <= text.size(); i++)
    {
        if (i < text.size() && text[i] != '\n')
        {
            line += text[i];
            continue;
        }
        size_t a = line.find_first_not_of(" \t\r"), b = line.find_last_not_of(" \t\r");
        if (a != std::string::npos && line[a] != '#')
            ids.push_back(line.substr(a, b - a + 1));
        line.clear();
    }
    return ids;
}

// The export if the mod defines it with the right signature; nullptr if it doesn't define it. A wrong signature
// sets error (the mod is refused).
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

// The file's module and manifest: a bare .wasm, or a .gtamod's mod.wasm (its package kept for the pkg: area).
bool Read(Mod &mod, const std::string &path, std::vector<uint8_t> &wasm)
{
    std::vector<uint8_t> bytes;
    if (!backend::ReadFile(path.c_str(), bytes, kMaxPackageBytes))
    {
        Refuse(mod, "can't read the file, or it's over " + std::to_string(kMaxPackageBytes >> 20) + " MiB");
        return false;
    }
    std::string error;
    if (EndsWith(mod.file, ".gtamod"))
    {
        if (!ParsePackage(bytes, mod.package, error))
        {
            Refuse(mod, "not a valid package: " + error);
            return false;
        }
        const PackageEntry *entry = mod.package.Find("mod.wasm");
        const uint8_t *data = mod.package.bytes.data() + entry->offset;
        wasm.assign(data, data + entry->length);
    }
    else
        wasm.swap(bytes);
    if (!ParseManifest(wasm.data(), wasm.size(), mod.manifest, error))
    {
        mod.manifest = Manifest();
        Refuse(mod, error);
        return false;
    }
    return true;
}

// found -> loaded or refused, without running any of the mod's code.
void Prepare(Mod &mod, std::vector<uint8_t> &wasm)
{
    for (size_t i = 0; i < g_mods.size() && g_mods[i] != &mod; i++)
        if (g_mods[i]->manifest.id == mod.manifest.id && g_mods[i]->state != ModState::Refused)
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
    std::string error;
    if (!ModuleLoad(mod.module, wasm, error))
    {
        // WAMR names a feature it doesn't have by its opcode prefix; say which feature it is (research R11)
        static const char *const kFeatures[][2] = {
            {"opcode fd", "SIMD"}, {"opcode fe", "threads (atomics)"}, {"opcode fb", "garbage collection"}};
        for (size_t i = 0; i < sizeof(kFeatures) / sizeof(kFeatures[0]); i++)
            if (error.find(kFeatures[i][0]) != std::string::npos)
                error += std::string(" (") + kFeatures[i][1] + ", outside the allowed WebAssembly features)";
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
    if (error.empty())
        hooks::BindExports(mod, error);
    if (error.empty())
        net::BindExports(mod, error);
    if (!error.empty())
    {
        Refuse(mod, error);
        return;
    }
    if (onInit)
    {
        uint32_t result = 0;
        if (!CallMod(mod, onInit, 0, &result, "on_init"))
            return;
        if (result)
        {
            Disable(mod, "on_init returned " + std::to_string((int32_t)result));
            return;
        }
    }
    Start(mod);
    Log("%s: loaded (%s %s)", mod.Label().c_str(), mod.manifest.name.c_str(), mod.manifest.version.c_str());
    if (permissions::NetworkWaiting(mod))
        Log("%s: waits for network permission (a line \"%s network\" in the mods folder's permissions.cfg)",
            mod.Label().c_str(), mod.manifest.id.c_str());
}

}  // namespace

int Start(const char *modsDir)
{
    if (g_started)
        return 0;
    g_started = true;
    uint32_t count;
    NativeSymbol *imports = Imports(&count);
    if (!RuntimeInit(imports, count))
        return 0;

    std::vector<std::string> names, files;
    backend::ListDir(modsDir, names);
    for (size_t i = 0; i < names.size(); i++)
        if (EndsWith(names[i], ".wasm") || EndsWith(names[i], ".gtamod"))
            files.push_back(names[i]);
    Log("mods folder: %s", modsDir);
    permissions::Load(modsDir);
    if (files.empty())
    {
        Log("none found in %s", modsDir);
        return 0;
    }
    // by file name, bytewise: the same on every platform
    std::sort(files.begin(), files.end());

    std::vector<Mod *> found;
    std::vector<std::vector<uint8_t>> modules(files.size());
    for (size_t i = 0; i < files.size(); i++)
    {
        Mod *mod = new Mod();
        mod->file = files[i];
        Read(*mod, std::string(modsDir) + "/" + files[i], modules[i]);
        found.push_back(mod);
    }

    // load order: the ids order.cfg lists, in its order, then the rest by file name
    std::vector<std::string> order = ReadOrder(modsDir);
    std::vector<size_t> sequence;
    for (size_t k = 0; k < order.size(); k++)
        for (size_t i = 0; i < found.size(); i++)
            if (found[i]->manifest.id == order[k] && std::find(sequence.begin(), sequence.end(), i) == sequence.end())
            {
                sequence.push_back(i);
                break;
            }
    for (size_t i = 0; i < found.size(); i++)
        if (std::find(sequence.begin(), sequence.end(), i) == sequence.end())
            sequence.push_back(i);
    for (size_t k = 0; k < sequence.size(); k++)
    {
        Mod *mod = found[sequence[k]];
        mod->loadOrder = (int)k;
        g_mods.push_back(mod);
        if (mod->state == ModState::Found)
            Prepare(*mod, modules[sequence[k]]);
    }

    ResolveConflicts(g_mods);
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
    // the network's events first, then on_frame (contracts/mod-abi.md)
    net::Frame();
    for (size_t i = 0; i < g_mods.size(); i++)
    {
        Mod &mod = *g_mods[i];
        ReportSuppressed(mod.Label().c_str(), mod.logRate, false);
        if (!mod.Running())
            continue;
        wasm_function_inst_t onFrame = ModuleLookup(mod.module, "on_frame");
        if (!onFrame)
            continue;
        CallMod(mod, onFrame, 0, nullptr, "on_frame");
    }
}

void Shutdown()
{
    net::Shutdown();
    for (size_t i = 0; i < g_mods.size(); i++)
    {
        ModuleFree(g_mods[i]->module);
        delete g_mods[i];
    }
    g_mods.clear();
    RuntimeShutdown();
    g_started = false;
}

const std::vector<Mod *> &Mods()
{
    return g_mods;
}

}  // namespace gta_toolkit
