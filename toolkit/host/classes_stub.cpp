// The game classes for the host test program: the accessors of classes.gen.h (toolkit/gen/genclasses.py) on fake
// pools of 4 peds and 4 vehicles, and the handle functions of toolkit/api/game.h. A row added to classes.csv needs
// its accessor here too (the link says which).
#include "../api/game.h"
#include "classes.gen.h"

#include <string.h>

namespace
{

const int kSlots = 4;
// the peds' and the vehicles' reference bytes differ, so a ped's handle never names a vehicle here
const uint8_t kPedReference = 0x01;
const uint8_t kVehicleReferenceStart = 0x21;

struct FakePed
{
    bool used;
    uint8_t reference;
    float health, maxHealth;
    float position[3];
    int vehicle;  // a slot in g_vehicles, or -1
};

struct FakeVehicle
{
    bool used;
    uint8_t reference;
    float health;
    float position[3];
};

FakePed g_peds[kSlots] = {
    {true, kPedReference, 100.0f, 100.0f, {2488.6f, -1666.8f, 13.3f}, -1},  // the player
    {true, kPedReference, 100.0f, 100.0f, {2490.0f, -1660.0f, 13.3f}, -1},
};
FakeVehicle g_vehicles[kSlots];
int32_t g_score;

int32_t Handle(int slot, uint8_t reference)
{
    return slot << 8 | reference;
}

}  // namespace

namespace gta_toolkit
{
namespace game
{

void *PedFromHandle(int32_t handle)
{
    int slot = handle >> 8;
    return handle >= 0 && slot < kSlots && g_peds[slot].used && g_peds[slot].reference == (handle & 0xff)
               ? &g_peds[slot]
               : nullptr;
}

void *VehicleFromHandle(int32_t handle)
{
    int slot = handle >> 8;
    return handle >= 0 && slot < kSlots && g_vehicles[slot].used && g_vehicles[slot].reference == (handle & 0xff)
               ? &g_vehicles[slot]
               : nullptr;
}

void *ObjectFromHandle(int32_t)
{
    return nullptr;
}

void ForEachPed(void (*visit)(int32_t handle, float x, float y, float z, void *context), void *context)
{
    for (int slot = 0; slot < kSlots; slot++)
        if (g_peds[slot].used)
            visit(Handle(slot, g_peds[slot].reference), g_peds[slot].position[0], g_peds[slot].position[1],
                  g_peds[slot].position[2], context);
}

int32_t PedHandle(void *ped)
{
    return ped ? Handle((int)((FakePed *)ped - g_peds), ((FakePed *)ped)->reference) : -1;
}

int32_t VehicleHandle(void *vehicle)
{
    return vehicle ? Handle((int)((FakeVehicle *)vehicle - g_vehicles), ((FakeVehicle *)vehicle)->reference) : -1;
}

int32_t ObjectHandle(void *)
{
    return -1;
}

}  // namespace game

namespace classes
{

int32_t Access_CPed_m_nHealth_get(void *self, float *out)
{
    *out = ((FakePed *)self)->health;
    return 0;
}

int32_t Access_CPed_m_nHealth_set(void *self, float value)
{
    FakePed *ped = (FakePed *)self;
    if (!(value >= 0.0f && value <= ped->maxHealth))
        return -2;
    ped->health = value;
    return 0;
}

int32_t Access_CPed_m_nMaxHealth_get(void *self, float *out)
{
    *out = ((FakePed *)self)->maxHealth;
    return 0;
}

int32_t Access_CPed_GetPosition(void *self, float *out)
{
    memcpy(out, ((FakePed *)self)->position, sizeof(float) * 3);
    return 0;
}

int32_t Access_CPed_m_pMyVehicle_get(void *self, void **out)
{
    int vehicle = ((FakePed *)self)->vehicle;
    *out = vehicle >= 0 ? &g_vehicles[vehicle] : nullptr;
    return 0;
}

int32_t Access_CVehicle_m_nHealth_get(void *self, float *out)
{
    *out = ((FakeVehicle *)self)->health;
    return 0;
}

int32_t Access_CVehicle_GetPosition(void *self, float *out)
{
    memcpy(out, ((FakeVehicle *)self)->position, sizeof(float) * 3);
    return 0;
}

int32_t Access_CPlayerInfo_Score_get(int32_t *out)
{
    *out = g_score;
    return 0;
}

int32_t Access_CPlayerInfo_Score_set(int32_t value)
{
    if (!(value >= 0))
        return -2;
    g_score = value;
    return 0;
}

int32_t Access_FindPlayerPed(void **out)
{
    *out = &g_peds[0];
    return 0;
}

int32_t Access_COMMAND_CREATE_CAR(int32_t model, float x, float y, float z, void **out)
{
    // the stub's loaded vehicle models: the ids vehicles use, 400 to 611
    if (model < 400 || model > 611)
        return -2;
    for (int slot = 0; slot < kSlots; slot++)
        if (!g_vehicles[slot].used)
        {
            FakeVehicle &vehicle = g_vehicles[slot];
            // a reused slot gets the next reference, 7 bits as CPool::SetReference keeps
            uint8_t reference = vehicle.reference ? (uint8_t)((vehicle.reference + 1) & 0x7f) : kVehicleReferenceStart;
            vehicle = FakeVehicle();
            vehicle.used = true;
            vehicle.reference = reference;
            vehicle.health = 1000.0f;
            vehicle.position[0] = x;
            vehicle.position[1] = y;
            vehicle.position[2] = z;
            *out = &vehicle;
            return 0;
        }
    *out = nullptr;
    return 0;
}

int32_t Access_COMMAND_DELETE_CAR(void *vehicle)
{
    if (g_peds[0].vehicle >= 0 && vehicle == &g_vehicles[g_peds[0].vehicle])
        return -3;
    ((FakeVehicle *)vehicle)->used = false;
    return 0;
}

}  // namespace classes
}  // namespace gta_toolkit
