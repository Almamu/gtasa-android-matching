/* An example of the toolkit's peds_near: how many peds are within 20 m of the player, on screen every frame and in
 * the log every 300 frames, with the nearest other ped's health. */
#include "gta_mod.h"

#define RADIUS 20.0f
#define MAX_PEDS 32

static int32_t frames, count;
static gta_handle_t peds[MAX_PEDS];

static void update(void)
{
    float p[3];
    gta_handle_t player = gta_FindPlayerPed();
    if (gta_CPed_GetPosition(player, p) != GTA_OK)
    {
        count = 0;
        return;
    }
    /* nearest first: the player is peds[0] (distance 0) */
    count = gta_peds_near(p[0], p[1], p[2], RADIUS, peds, MAX_PEDS);
}

void on_frame(void)
{
    char line[96];
    int32_t pos = 0;

    update();
    if (++frames % 300)
        return;
    gta_put_str(line, sizeof(line), &pos, "peds within 20 m: ");
    gta_put_int(line, sizeof(line), &pos, count);
    if (count > 1)
    {
        gta_put_str(line, sizeof(line), &pos, ", the nearest other has health ");
        gta_put_float1(line, sizeof(line), &pos, gta_CPed_m_nHealth_get(peds[1]));
    }
    gta_log(line, pos);
}

void on_render(void)
{
    char text[40];
    int32_t pos = 0;

    if (frames == 0)
        return; /* not in a game yet */
    gta_put_str(text, sizeof(text), &pos, "peds within 20 m: ");
    gta_put_int(text, sizeof(text), &pos, count);
    /* bottom left, a small yellow line */
    gta_draw_text(0.02f, 0.92f, 0.03f, 0xFFD040FFu, text, pos);
}
