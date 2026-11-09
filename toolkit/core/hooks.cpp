// The hooks' dispatch. For now the toolkit's own work only (start after game.init, the frame after game.process);
// mods' observers, replacements and events come with task T030.
#include "hooks.h"

#include "../backend/backend.h"
#include "toolkit.h"

#include <stdlib.h>

namespace gta_toolkit
{

std::string ModsDir()
{
    const char *dir = getenv("GTASA_MODS_DIR");
    if (dir && *dir)
        return dir;
    return std::string(backend::UserDir()) + "mods";
}

namespace hooks
{

void Before(HookId, const uint32_t *, uint32_t)
{
}

void After(HookId hook, const uint32_t *, uint32_t)
{
    switch (hook)
    {
    case Hook_game_init:
        Start(ModsDir().c_str());
        break;
    case Hook_game_process:
        Frame();
        break;
    default:
        break;
    }
}

bool Replace(HookId, uint32_t *, uint32_t, uint32_t *)
{
    return false;
}

}  // namespace hooks
}  // namespace gta_toolkit
