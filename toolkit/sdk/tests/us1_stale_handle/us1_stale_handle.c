/* Stale and wrong handles (US1, T025; spec edge case "stale handles"): a removed vehicle's handle, a handle that names
 * no slot, a negative one, a setter given out-of-range values, an out-pointer outside the mod's memory. (A ped's
 * handle given to a vehicle member isn't tested: handles are the game's per-pool references, so one can name a live
 * object in the other pool by chance.) */
#include "gta_mod.h"

static int32_t frames;

static void say(const char *what, int32_t value)
{
    char line[80];
    int32_t pos = 0;
    gta_put_str(line, sizeof(line), &pos, what);
    gta_put_str(line, sizeof(line), &pos, " ");
    gta_put_int(line, sizeof(line), &pos, value);
    gta_log(line, pos);
}

void on_frame(void)
{
    gta_handle_t player, car = GTA_NO_HANDLE;
    int32_t model;
    float p[3];

    if (++frames != 40)
        return;
    player = gta_FindPlayerPed();
    gta_CPed_GetPosition(player, p);
    for (model = 400; model <= 611 && car < 0; model++)
        car = gta_COMMAND_CREATE_CAR(model, p[0] - 5.0f, p[1], p[2]);
    say("created", car >= 0);
    say("removed", gta_COMMAND_DELETE_CAR(car));
    say("stale health", (int32_t)gta_CVehicle_m_nHealth_get(car));
    say("stale position", gta_CVehicle_GetPosition(car, p));
    say("stale removal", gta_COMMAND_DELETE_CAR(car));
    say("no such slot", (int32_t)gta_CPed_m_nHealth_get(0x7fff01));
    say("negative", (int32_t)gta_CPed_m_nHealth_get(-5));
    say("health 5000", gta_CPed_m_nHealth_set(player, 5000.0f));
    say("health -1", gta_CPed_m_nHealth_set(player, -1.0f));
    say("position to a bad pointer", gta_CPed_GetPosition(player, (float *)0x7ffffff0));
    say("peds_near radius 0", gta_peds_near(p[0], p[1], p[2], 0.0f, &car, 1));
    say("peds_near to a bad pointer", gta_peds_near(p[0], p[1], p[2], 10.0f, (gta_handle_t *)0x7ffffff0, 8));
}
