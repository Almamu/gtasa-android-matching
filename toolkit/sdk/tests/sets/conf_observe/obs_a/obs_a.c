/* Observes player.set_wanted_level while conf_a replaces it: observing never conflicts (US2, T043; FR-036). */
#include "gta_mod.h"

GTA_HOOK_BEFORE(player_set_wanted_level) void before_wanted(gta_handle_t player, int32_t level)
{
    char line[48];
    int32_t pos = 0;
    (void)player;
    gta_put_str(line, sizeof(line), &pos, "obs_a saw the wanted level ");
    gta_put_int(line, sizeof(line), &pos, level);
    gta_log(line, pos);
}
