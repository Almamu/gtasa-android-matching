/* Observes player.set_wanted_level around rep_trap's failed replacement: both calls still come through. */
#include "gta_mod.h"

GTA_HOOK_AFTER(player_set_wanted_level) void after_wanted(gta_handle_t player, int32_t level)
{
    char line[48];
    int32_t pos = 0;
    (void)player;
    gta_put_str(line, sizeof(line), &pos, "after the wanted level ");
    gta_put_int(line, sizeof(line), &pos, level);
    gta_log(line, pos);
}
