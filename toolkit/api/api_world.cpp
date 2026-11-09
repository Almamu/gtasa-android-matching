// The toolkit's own functions over the game's world: helpers mods would otherwise write over many calls, built from
// the game's pools, not game functions (contracts/mod-abi.md "Toolkit helpers").
#include "api.h"

#include "game.h"
#include "registry.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <vector>

namespace gta_toolkit
{

namespace
{

const float kMaxRadius = 1000.0f;
const int32_t kMaxPeds = 256;

struct Found
{
    float distance2;
    int32_t handle;
    bool operator<(const Found &other) const
    {
        return distance2 != other.distance2 ? distance2 < other.distance2 : handle < other.handle;
    }
};

struct Search
{
    float x, y, z, radius2;
    std::vector<Found> found;
};

void Visit(int32_t handle, float x, float y, float z, void *context)
{
    Search &search = *(Search *)context;
    float dx = x - search.x, dy = y - search.y, dz = z - search.z;
    float d2 = dx * dx + dy * dy + dz * dz;
    if (d2 <= search.radius2)
    {
        Found f = {d2, handle};
        search.found.push_back(f);
    }
}

}  // namespace

int32_t Import_peds_near(wasm_exec_env_t execEnv, float x, float y, float z, float radius, uint32_t out, int32_t max)
{
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) || !(radius > 0.0f && radius <= kMaxRadius) || max < 0 ||
        max > kMaxPeds)
        return -2;
    int32_t *dest = (int32_t *)ModRange(execEnv, out, (uint32_t)max * 4);
    if (!dest)
        return -2;
    Search search = {x, y, z, radius * radius, std::vector<Found>()};
    game::ForEachPed(Visit, &search);
    std::sort(search.found.begin(), search.found.end());
    int32_t n = (int32_t)search.found.size() < max ? (int32_t)search.found.size() : max;
    for (int32_t i = 0; i < n; i++)
        memcpy(dest + i, &search.found[i].handle, 4);  // the mod's memory needn't be aligned
    return n;
}

}  // namespace gta_toolkit
