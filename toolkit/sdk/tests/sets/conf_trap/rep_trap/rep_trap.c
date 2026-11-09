/* A replacement that traps (US2, T049): the mod is disabled and the game's own function runs, for that call and every
 * later one. */
#include "gta_mod.h"

GTA_HOOK_REPLACE(player_set_wanted_level) void replace_wanted(gta_handle_t player, int32_t level)
{
    (void)player;
    (void)level;
    __builtin_trap();
}
