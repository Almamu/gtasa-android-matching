/* Replaces player.set_wanted_level (US2, T043): logs each call it gets, and keeps the player's level as it was. */
#include "gta_mod.h"

GTA_HOOK_REPLACE(player_set_wanted_level) void replace_wanted(gta_handle_t player, int32_t level)
{
    char line[64];
    int32_t pos = 0;
    (void)player;
    gta_put_str(line, sizeof(line), &pos, "conf_d replaced the wanted level ");
    gta_put_int(line, sizeof(line), &pos, level);
    gta_log(line, pos);
}
