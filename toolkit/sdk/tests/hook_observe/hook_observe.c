/* Observes game.process: before and after each game frame, in that order, around on_frame. */
#include "gta_mod.h"

static int32_t before, after, frames;

GTA_HOOK_BEFORE(game_process) void before_process(void)
{
    before++;
}

GTA_HOOK_AFTER(game_process) void after_process(void)
{
    after++;
    if (after == 100)
    {
        char line[64];
        int32_t pos = 0;
        gta_put_str(line, sizeof(line), &pos, "before ");
        gta_put_int(line, sizeof(line), &pos, before);
        gta_put_str(line, sizeof(line), &pos, ", after ");
        gta_put_int(line, sizeof(line), &pos, after);
        gta_put_str(line, sizeof(line), &pos, ", frames ");
        gta_put_int(line, sizeof(line), &pos, frames);
        gta_log(line, pos);
    }
}

/* on_frame runs after the hook's after observers (the toolkit's own work at game.process comes last) */
void on_frame(void)
{
    frames++;
}
