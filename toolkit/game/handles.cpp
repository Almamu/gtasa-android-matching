// Handles (task T033; data-model.md "Handle"): the game's own script references, CPools::GetPedRef and the like
// (src/Code/Core/Pools.h), as the scripts get and use them.
#include "../api/game.h"

// the pools hold their largest classes (Pools.h: CHeli on armv7, CPlane on arm64): the types must be complete
#include "Code/Core/Pools.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/copped.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

namespace gta_toolkit
{
namespace game
{

namespace
{

// CPool::GetAt checks the slot's reference byte but not that the slot exists (the scripts' references always do);
// a mod's handle could be anything, so the slot is range-checked first
template <typename Pool>
bool InRange(Pool *pool, int32_t handle)
{
    return pool && handle >= 0 && (handle >> 8) < pool->GetSize();
}

}  // namespace

void *PedFromHandle(int32_t handle)
{
    return InRange(CPools::ms_pPedPool, handle) ? CPools::GetPed(handle) : nullptr;
}

void *VehicleFromHandle(int32_t handle)
{
    return InRange(CPools::ms_pVehiclePool, handle) ? CPools::GetVehicle(handle) : nullptr;
}

void *ObjectFromHandle(int32_t handle)
{
    return InRange(CPools::ms_pObjectPool, handle) ? CPools::GetObject(handle) : nullptr;
}

void ForEachPed(void (*visit)(int32_t handle, float x, float y, float z, void *context), void *context)
{
    if (!CPools::ms_pPedPool)
        return;
    CPedPool &pool = CPools::GetPedPool();
    for (int32_t i = 0; i < pool.GetSize(); i++)
        if (CPed *ped = pool.GetSlot(i))
        {
            const CVector &p = ped->GetPosition();
            visit(CPools::GetPedRef(ped), p.x, p.y, p.z, context);
        }
}

int32_t PedHandle(void *ped)
{
    return ped ? CPools::GetPedRef((CPed *)ped) : -1;
}

int32_t VehicleHandle(void *vehicle)
{
    return vehicle ? CPools::GetVehicleRef((CVehicle *)vehicle) : -1;
}

int32_t ObjectHandle(void *object)
{
    return object ? CPools::GetObjectRef((CObject *)object) : -1;
}

}  // namespace game
}  // namespace gta_toolkit
