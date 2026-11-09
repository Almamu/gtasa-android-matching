// A mod as the toolkit tracks it (specs/001-embedded-mod-toolkit/data-model.md "Mod instance"): its manifest, where it
// is in the load order, its state, and its module.
#pragma once

#include "files.h"
#include "log.h"
#include "package.h"
#include "runtime.h"

#include <stdint.h>

#include <string>
#include <utility>
#include <vector>

namespace gta_toolkit
{

// The manifest's fields (contracts/manifest.md).
struct Manifest
{
    std::string id;
    std::string name;
    std::string version;
    uint32_t apiVersion = 0;
    uint32_t permissions = 0;  // kPermissionNetwork, ...
    // (hook id, policy): kPolicyOptional or kPolicyRequired
    std::vector<std::pair<std::string, uint8_t>> replaces;
    std::vector<std::string> observes;
};

const uint32_t kPermissionNetwork = 1;
const uint8_t kPolicyOptional = 0;
const uint8_t kPolicyRequired = 1;

//   found --validate--> refused
//     |
//   loaded --on_init ok--> running --trap / hard budget / out of bounds--> disabled
//     |
//     +--on_init fails--> disabled
enum class ModState
{
    Found,
    Refused,
    Loaded,
    Running,
    Disabled,
};

const char *StateName(ModState state);

struct Mod
{
    std::string file;  // the file's name in the mods folder
    Manifest manifest;
    int loadOrder = 0;
    ModState state = ModState::Found;
    std::string reason;  // why it was refused or disabled
    uint32_t grantedPermissions = 0;
    std::vector<std::string> lostHooks;  // replaceable hooks it asked for (optional) and lost to another mod
    LogRate logRate;
    Module module;
    Package package;  // a .gtamod's entries (empty for a bare .wasm): the pkg: area
    // its hook and event exports by HookId (toolkit/core/hooks.h, BindExports): observers' before and after, a
    // replacement, an event's on_<name>; null where it has none
    std::vector<wasm_function_inst_t> hookBefore, hookAfter, hookReplace, hookEvent;
    uint32_t drawCalls = 0;  // gta_draw_text calls in the current on_render
    ModFiles files;  // its open files
    bool dataQuotaReported = false;  // "its data area is full" logged once
    // the most instructions one call used, and when the soft budget was last reported (toolkit/core/budget.h)
    int maxInstructions = 0;
    bool softBudgetReported = false;
    int32_t softBudgetFrame = 0;

    // the id once the manifest is read, the file's name before
    const std::string &Label() const { return manifest.id.empty() ? file : manifest.id; }
    bool Running() const { return state == ModState::Running; }
};

// found or loaded -> refused, before any of the mod's code runs. Logs "<mod>: refused: <reason>" once; false (and
// nothing logged) if the mod was already refused or disabled.
bool Refuse(Mod &mod, const std::string &reason);

// loaded or running -> disabled, for the rest of the session. Logs "<mod>: disabled: <reason>" once; false if the
// mod was already refused or disabled.
bool Disable(Mod &mod, const std::string &reason);

// loaded -> running (on_init succeeded).
void Start(Mod &mod);

}  // namespace gta_toolkit
