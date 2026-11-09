/* The example mod: says hello once, then every 300 frames logs the game's frame counter and the player's health. */
#include "gta_mod.h"

static int32_t frames_seen;

int32_t on_init(void)
{
    gta_log_str("hello: loaded");
    return 0;
}

void on_frame(void)
{
    char line[96];
    int32_t pos = 0;

    if (++frames_seen % 300)
        return;
    gta_put_str(line, sizeof(line), &pos, "hello: frame ");
    gta_put_int(line, sizeof(line), &pos, gta_frame_counter());
    gta_put_str(line, sizeof(line), &pos, ", health ");
    gta_put_float1(line, sizeof(line), &pos, gta_CPed_m_nHealth_get(gta_FindPlayerPed()));
    gta_log(line, pos);
}
