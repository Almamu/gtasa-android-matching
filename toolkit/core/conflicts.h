// Conflicts between replacements (FR-034 to FR-036): resolved at load, before any mod's on_init, the same way on
// every platform.
#pragma once

#include "mod.h"

#include <vector>

namespace gta_toolkit
{

// For each replaceable hook several loaded mods replace, the first in load order holds it (order.cfg, which sets the
// load order, is how the player picks another); every other mod either loads without that replacement (its manifest
// says optional) or is refused as a whole (required). Logs one line per conflict naming every mod involved, the hook
// and who holds it. Observing a hook never conflicts.
void ResolveConflicts(const std::vector<Mod *> &mods);

}  // namespace gta_toolkit
