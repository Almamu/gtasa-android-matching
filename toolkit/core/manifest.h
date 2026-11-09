// Reading a mod's manifest: the gta.manifest custom section of its module (specs/001-embedded-mod-toolkit/contracts/
// manifest.md), before the module is loaded by WAMR.
#pragma once

#include "mod.h"

#include <stddef.h>
#include <stdint.h>

#include <string>

namespace gta_toolkit
{

// The manifest format this toolkit reads.
const uint16_t kManifestFormat = 1;

// Parses the manifest of the module in wasm[0..len). False with the field and the reason if the module has no
// gta.manifest section or more than one, or the section breaks a rule: the magic, the format, a field over its limit
// or not UTF-8, an id outside [a-z0-9_-], unknown permission bits, a policy other than optional or required, a
// malformed hook id or one listed twice, trailing bytes (format 1). Whether the hooks exist is the loader's check.
bool ParseManifest(const uint8_t *wasm, size_t len, Manifest &out, std::string &error);

// Hook ids: lowercase letters, digits, '_' and '.', not ending in "before" or "after" (contracts/mod-abi.md).
bool ValidHookId(const std::string &id);

}  // namespace gta_toolkit
