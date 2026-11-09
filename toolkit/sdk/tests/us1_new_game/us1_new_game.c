/* The new-game event (US1, T026): on_new_game runs once, when the test mode starts a new game. */
#include "gta_mod.h"

static int32_t calls;

void on_new_game(void)
{
    char line[48];
    int32_t pos = 0;

    gta_put_str(line, sizeof(line), &pos, "new game, call ");
    gta_put_int(line, sizeof(line), &pos, ++calls);
    gta_log(line, pos);
}
