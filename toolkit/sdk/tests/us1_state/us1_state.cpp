// Game state through handles (US1, T023), in C++ with the SDK's classes: the player's ped, its position and vehicle,
// its health written and read back, a vehicle created 5 m away and removed, the player's money. Logs facts that hold
// on every platform (comparisons, not raw game floats).
#include "gta_mod.hpp"

namespace
{

int32_t frames;

void Say(const char *what, int32_t value)
{
    char line[80];
    int32_t pos = 0;
    gta_put_str(line, sizeof(line), &pos, what);
    gta_put_str(line, sizeof(line), &pos, " ");
    gta_put_int(line, sizeof(line), &pos, value);
    gta_log(line, pos);
}

float Abs(float x)
{
    return x < 0 ? -x : x;
}

}  // namespace

void on_frame(void)
{
    if (++frames != 30)
        return;
    gta::CPed player(gta_FindPlayerPed());
    Say("player valid", player.valid());

    float p[3];
    Say("position", player.GetPosition(p));
    Say("on foot", player.m_pMyVehicle_get() == GTA_NO_HANDLE);

    // the toolkit's peds_near: the player is the nearest ped to its own position
    gta_handle_t near[8];
    int32_t n = gta_peds_near(p[0], p[1], p[2], 30.0f, near, 8);
    Say("peds near the player include it first", n >= 1 && near[0] == player.handle());

    Say("set health 50", player.m_nHealth_set(50.0f));
    Say("health is 50", Abs(player.m_nHealth_get() - 50.0f) < 0.01f);

    // the first vehicle model the game has loaded that it creates, 5 m along x from the player
    gta::CVehicle car;
    for (int32_t model = 400; model <= 611 && !car.valid(); model++)
        car = gta::CVehicle(gta_COMMAND_CREATE_CAR(model, p[0] + 5.0f, p[1], p[2]));
    Say("created a vehicle", car.valid());
    float v[3];
    // CVehicle::GetPosition is CPlaceable's, through a vehicle handle
    Say("vehicle position", car.GetPosition(v));
    Say("vehicle about 5 m away", Abs(v[0] - p[0] - 5.0f) < 1.0f && Abs(v[1] - p[1]) < 1.0f);
    Say("vehicle health above 0", car.m_nHealth_get() > 0.0f);
    Say("removed", gta_COMMAND_DELETE_CAR(car.handle()));
    Say("gone", car.m_nHealth_get() == -1.0f);

    int32_t money = gta_CPlayerInfo_Score_get();
    Say("add 100", gta_CPlayerInfo_Score_set(money + 100));
    Say("money grew by 100", gta_CPlayerInfo_Score_get() - money);
}
