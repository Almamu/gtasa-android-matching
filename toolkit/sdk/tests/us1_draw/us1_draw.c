/* Drawing (US1, T027): gta_draw_text works from on_render, every frame, on the title menu and in a game; at most 64
 * calls per on_render (-4 past them); -3 from every other callback. */
#include "gta_mod.h"

static int32_t renders, frames, menu_result = 99, game_result = 99, past_limit = 99;
static int32_t from_init = 99, from_frame = 99, from_new_game = 99, in_game;

static int32_t draw(void)
{
    return gta_draw_text(0.1f, 0.1f, 0.05f, 0xFFFFFFFFu, "us1_draw", 8);
}

static void log_result(const char *what, int32_t result)
{
    char line[64];
    int32_t pos = 0;
    gta_put_str(line, sizeof(line), &pos, what);
    gta_put_str(line, sizeof(line), &pos, " ");
    gta_put_int(line, sizeof(line), &pos, result);
    gta_log(line, pos);
}

int32_t on_init(void)
{
    from_init = draw();
    log_result("from on_init", from_init);
    return 0;
}

void on_new_game(void)
{
    in_game = 1;
    from_new_game = draw();
    log_result("from on_new_game", from_new_game);
}

void on_frame(void)
{
    if (++frames == 1)
    {
        from_frame = draw();
        log_result("from on_frame", from_frame);
    }
}

void on_render(void)
{
    int32_t result = draw();
    renders++;
    if (!in_game && renders == 10)
        log_result("on_render, title menu", menu_result = result);
    if (in_game && frames == 10)
    {
        /* this frame: 64 calls in all (the one above and 63 more), then the 65th */
        int32_t i, last = 0;
        log_result("on_render, in a game", game_result = result);
        for (i = 0; i < 63; i++)
            last |= draw();
        past_limit = draw();
        log_result("63 more", last);
        log_result("the 65th", past_limit);
    }
}
