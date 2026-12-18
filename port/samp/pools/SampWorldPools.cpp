#include "SampWorldPools.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#if defined(__ANDROID__)
#include <android/log.h>
#define POOL_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GTASASampPools", __VA_ARGS__)
#define POOL_LOGW(...) __android_log_print(ANDROID_LOG_WARN, "GTASASampPools", __VA_ARGS__)
#else
#define POOL_LOGI(...) do { printf("[GTASASampPools] " __VA_ARGS__); printf("\n"); } while (0)
#define POOL_LOGW(...) do { fprintf(stderr, "[GTASASampPools] " __VA_ARGS__); fprintf(stderr, "\n"); } while (0)
#endif

#include "Code/Animation/AnimManager.h"
#include "Code/Control/CarCtrl.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/Maths/Quaternion.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Sprite.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskAnims.h"
#include "Code/Task/TaskCarAccessories.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/WeaponInfo.h"
#include "RWMBR/SDK/src/pipe/p2/baim3d.h"

#include "ui/SampOverlay.h"

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;

struct RemotePlayerSlot {
    bool connected = false;
    bool isNpc = false;
    bool streamedIn = false;
    char name[32] = {};
    uint32_t color = 0xFFFFFFFF;
    uint32_t skin = 0;
    int32_t score = 0;
    uint32_t ping = 0;
    CPed *ped = nullptr;
    int32 pedHandle = -1;

    // Sync state for smooth interpolation
    bool hasSync = false;
    float targetPos[3] = {};
    float moveSpeed[3] = {};
    float targetHeading = 0.0f;
    float smoothSpeed = 0.0f;
    uint16_t inVehicleId = 0xFFFF;
    uint8_t seatId = 0;
    uint8_t currentWeapon = 0;
    int lastMoveState = PEDMOVE_STILL;
};

struct VehicleSlot {
    bool active = false;
    int modelId = 0;
    CVehicle *veh = nullptr;
    int32 vehHandle = -1;
    bool hasSync = false;
    float targetPos[3] = {};
    float targetQuat[4] = {1.0f, 0.0f, 0.0f, 0.0f}; // w, x, y, z (SA-MP wire order)
    float moveSpeed[3] = {};
};

struct ObjectSlot {
    bool active = false;
    int modelId = 0;
    CObject *obj = nullptr;
    int32 objHandle = -1;
};

static CPed *GetValidPed(RemotePlayerSlot &s) {
    if (!s.ped || s.pedHandle < 0) return nullptr;
    CPed *p = CPools::GetPed(s.pedHandle);
    if (p != s.ped) {
        s.ped = nullptr;
        s.pedHandle = -1;
        return nullptr;
    }
    return p;
}

static CVehicle *GetValidVehicle(VehicleSlot &s) {
    if (!s.veh || s.vehHandle < 0) return nullptr;
    CVehicle *v = CPools::GetVehicle(s.vehHandle);
    if (v != s.veh) {
        s.veh = nullptr;
        s.vehHandle = -1;
        return nullptr;
    }
    return v;
}

static CObject *GetValidObject(ObjectSlot &s) {
    if (!s.obj || s.objHandle < 0) return nullptr;
    CObject *o = CPools::GetObject(s.objHandle);
    if (o != s.obj) {
        s.obj = nullptr;
        s.objHandle = -1;
        return nullptr;
    }
    return o;
}

struct TextLabel3DSlot {
    bool active = false;
    uint32_t color = 0xFFFFFFFF;
    float pos[3] = {};
    float drawDist = 50.0f;
    bool testLOS = false;
    uint16_t attachPlayerId = 0xFFFF;
    uint16_t attachVehicleId = 0xFFFF;
    char text[160] = {};
};

constexpr int kMaxTextLabels3D = 2048;
constexpr int kMaxPickups = 4096;

struct CheckpointState {
    bool active = false;
    float pos[3] = {};
    float radius = 3.0f;
};

struct RaceCheckpointState {
    bool active = false;
    uint8_t type = 0;
    float pos[3] = {};
    float nextPos[3] = {};
    float radius = 5.0f;
};

struct PickupSlot {
    bool active = false;
    int32_t modelId = 0;
    int32_t type = 0;
    float pos[3] = {};
    CObject *obj = nullptr;
    int32 objHandle = -1;
    float cooldown = 0.0f;
};

static CObject *GetValidPickupObj(PickupSlot &s) {
    if (!s.obj || s.objHandle < 0) return nullptr;
    CObject *o = CPools::GetObject(s.objHandle);
    if (o != s.obj) {
        s.obj = nullptr;
        s.objHandle = -1;
        return nullptr;
    }
    return o;
}

RemotePlayerSlot g_players[SampWorldPools::kMaxPlayers];
VehicleSlot g_vehicles[SampWorldPools::kMaxVehicles];
ObjectSlot g_objects[SampWorldPools::kMaxObjects];
TextLabel3DSlot g_labels3D[kMaxTextLabels3D];
PickupSlot g_pickups[kMaxPickups];
CheckpointState g_checkpoint;
RaceCheckpointState g_raceCheckpoint;
SampWorldPools::SampPickupTriggerFn g_onPickupTrigger = nullptr;
float g_worldAnimTime = 0.0f;

int g_streamedPlayerCount = 0;
int g_vehicleCount = 0;
int g_objectCount = 0;

static bool IsFinitePos(float x, float y, float z) {
    return isfinite(x) && isfinite(y) && isfinite(z) &&
           fabsf(x) < 20000.0f && fabsf(y) < 20000.0f && fabsf(z) < 20000.0f;
}

static bool EnsureModelLoaded(int modelId, bool requireColModel = false) {
    if (modelId < 0 || modelId >= 20000) return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(modelId);
    if (!mi) return false;

    if (!CStreaming::HasModelLoaded(modelId)) {
        if (!CStreaming::HasValidStreamEntry(modelId)) {
            return false;
        }
        CStreaming::RequestModel(modelId, 2);
        CStreaming::LoadAllRequestedModels(false);
    }
    if (!CStreaming::HasModelLoaded(modelId)) {
        return false;
    }
    if (requireColModel && !mi->HasColModel()) {
        return false;
    }
    return true;
}

static float QuatToHeadingRad(const float q[4]) {
    // SA-MP sends quaternion as (w, x, y, z)
    float w = q[0], x = q[1], y = q[2], z = q[3];
    float sinyCosp = 2.0f * (w * z + x * y);
    float cosyCosp = 1.0f - 2.0f * (y * y + z * z);
    return atan2f(sinyCosp, cosyCosp);
}

static void ApplySampQuatToMatrix(CMatrix &mat, const float sampQ[4]) {
    // SA-MP quaternion is (w, x, y, z); GTA's CQuaternion is (x, y, z, w) with inverted conjugate for RwMatrix.
    CQuaternion q(sampQ[1], sampQ[2], sampQ[3], sampQ[0]);
    if (q.GetLengthSquared() < 0.0001f) return;
    q.Normalise();
    q.Invert();
    RwMatrix rwMat;
    q.Get(&rwMat);
    mat.xx = rwMat.right.x; mat.yx = rwMat.right.y; mat.zx = rwMat.right.z;
    mat.xy = rwMat.up.x;    mat.yy = rwMat.up.y;    mat.zy = rwMat.up.z;
    mat.xz = rwMat.at.x;    mat.yz = rwMat.at.y;    mat.zz = rwMat.at.z;
}

} // namespace

namespace SampWorldPools {

void ResetAll() {
    for (int i = 0; i < kMaxPlayers; ++i) {
        RemoveRemotePlayer((uint16_t)i);
        g_players[i] = RemotePlayerSlot{};
    }
    for (int i = 0; i < kMaxVehicles; ++i) {
        RemoveVehicle((uint16_t)i);
        g_vehicles[i] = VehicleSlot{};
    }
    for (int i = 0; i < kMaxObjects; ++i) {
        DestroyObject((uint16_t)i);
        g_objects[i] = ObjectSlot{};
    }
    for (int i = 0; i < kMaxTextLabels3D; ++i) {
        g_labels3D[i] = TextLabel3DSlot{};
    }
    for (int i = 0; i < kMaxPickups; ++i) {
        DestroyPickup(i);
        g_pickups[i] = PickupSlot{};
    }
    g_checkpoint = CheckpointState{};
    g_raceCheckpoint = RaceCheckpointState{};
    g_streamedPlayerCount = 0;
    g_vehicleCount = 0;
    g_objectCount = 0;
}

void OnServerJoin(uint16_t playerId, uint32_t color, bool isNpc, const char *name) {
    if (playerId >= kMaxPlayers) return;
    RemotePlayerSlot &slot = g_players[playerId];
    slot.connected = true;
    slot.isNpc = isNpc;
    slot.color = color;
    if (name) {
        strncpy(slot.name, name, sizeof(slot.name) - 1);
        slot.name[sizeof(slot.name) - 1] = '\0';
    }
}

void OnServerQuit(uint16_t playerId) {
    if (playerId >= kMaxPlayers) return;
    RemoveRemotePlayer(playerId);
    g_players[playerId].connected = false;
    g_players[playerId].name[0] = '\0';
}

void AddRemotePlayer(uint16_t playerId, uint8_t /*team*/, uint32_t skin,
                     float x, float y, float z, float rotZ, uint32_t color) {
    if (playerId >= kMaxPlayers) return;
    if (!IsFinitePos(x, y, z)) return;

    // Clean up existing ped if re-streaming
    RemoveRemotePlayer(playerId);

    if (skin == 74 || skin > 311) skin = 0;
    auto isSafePedModel = [](int id) -> bool {
        if (!EnsureModelLoaded(id)) return false;
        CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
        return mi && mi->GetModelType() == 7 && mi->GetRwObject() != nullptr;
    };
    if (!isSafePedModel((int)skin)) {
        skin = 0;
        if (!isSafePedModel(0)) return;
    }

    CPed *ped = new CCivilianPed(PEDTYPE_CIVMALE, skin);
    if (!ped) return;

    ped->SetCharCreatedBy(2); // MISSION_CHAR (prevent GTA traffic AI from despawning)
    ped->Teleport(CVector(x, y, z), false);
    float rad = rotZ * kDegToRad;
    ped->SetHeading(rad);
    ped->m_fCurrentHeading = rad;
    ped->m_fDesiredHeading = rad;
    CWorld::Add(ped);

    RemotePlayerSlot &slot = g_players[playerId];
    slot.connected = true;
    slot.streamedIn = true;
    slot.skin = skin;
    slot.color = color;
    slot.ped = ped;
    slot.pedHandle = CPools::GetPedRef(ped);
    slot.hasSync = true;
    slot.targetPos[0] = x;
    slot.targetPos[1] = y;
    slot.targetPos[2] = z;
    slot.moveSpeed[0] = 0.0f;
    slot.moveSpeed[1] = 0.0f;
    slot.moveSpeed[2] = 0.0f;
    slot.targetHeading = rad;
    slot.smoothSpeed = 0.0f;
    slot.inVehicleId = 0xFFFF;
    slot.currentWeapon = 0;
    slot.lastMoveState = PEDMOVE_STILL;
    g_streamedPlayerCount++;

    POOL_LOGI("Streamed IN player %u ('%s') skin=%u at (%.1f, %.1f, %.1f) [total=%d]",
              playerId, slot.name, skin, x, y, z, g_streamedPlayerCount);
}

void RemoveRemotePlayer(uint16_t playerId) {
    if (playerId >= kMaxPlayers) return;
    RemotePlayerSlot &slot = g_players[playerId];
    if (slot.ped) {
        CPed *validPed = GetValidPed(slot);
        if (validPed) {
            if (slot.inVehicleId < kMaxVehicles) {
                CVehicle *v = GetValidVehicle(g_vehicles[slot.inVehicleId]);
                if (v) {
                    if (v->pDriver == validPed) v->RemoveDriver(false);
                    else v->RemovePassenger(validPed);
                }
            }
            CWorld::Remove(validPed);
            delete validPed;
        }
        slot.ped = nullptr;
        slot.pedHandle = -1;
        if (g_streamedPlayerCount > 0) g_streamedPlayerCount--;
    }
    slot.streamedIn = false;
    slot.hasSync = false;
    slot.inVehicleId = 0xFFFF;
}

static void EquipPedWeapon(CPed *ped, uint8_t weaponId) {
    if (!ped) return;
    if (weaponId == 0 || weaponId > 46) {
        ped->SetCurrentWeapon(WEAPONTYPE_UNARMED);
        return;
    }
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo((eWeaponType)weaponId, 1);
    if (wi) {
        int m1 = wi->GetModelId();
        int m2 = wi->GetModelId2();
        if (m1 > 0) EnsureModelLoaded(m1);
        if (m2 > 0) EnsureModelLoaded(m2);
    }
    ped->GiveWeapon((eWeaponType)weaponId, 9999, true);
    ped->SetCurrentWeapon((eWeaponType)weaponId);
}

void PutPedInVehicle(CPed *ped, uint16_t vehicleId, uint8_t seatId) {
    if (!ped || vehicleId >= kMaxVehicles) return;
    CVehicle *veh = g_vehicles[vehicleId].veh;
    if (!veh) return;

    if (ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle == veh) {
        return;
    }
    if (ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle) {
        RemovePedFromVehicle(ped);
    }

    if (seatId == 0) {
        CTaskSimpleCarSetPedInAsDriver task(veh, nullptr);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(ped);
    } else {
        // Door IDs for passenger seats: 8=front-right, 11=rear-left, 9=rear-right
        static const int kSeatDoors[3] = {8, 11, 9};
        int door = (seatId >= 1 && seatId <= 3) ? kSeatDoors[seatId - 1] : 8;
        CTaskSimpleCarSetPedInAsPassenger task(veh, door, nullptr);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(ped);
    }
}

void RemovePedFromVehicle(CPed *ped) {
    if (!ped || !ped->m_nPedFlags.bInVehicle || !ped->m_pMyVehicle) return;
    CVehicle *veh = ped->m_pMyVehicle;
    CTaskSimpleCarSetPedOut task(veh, 0, false);
    task.ProcessPed(ped);
}

void SetRemotePlayerSkin(uint16_t playerId, uint32_t skin) {
    if (playerId >= kMaxPlayers) return;
    RemotePlayerSlot &slot = g_players[playerId];
    slot.skin = skin;
    if (slot.ped && skin <= 311 && skin != 74 && EnsureModelLoaded((int)skin)) {
        CBaseModelInfo *mi = CModelInfo::GetModelInfo((int)skin);
        if (mi && mi->GetModelType() == 7 && mi->GetRwObject() != nullptr) {
            slot.ped->SetModelIndex(skin);
        }
    }
}

void SetRemotePlayerColor(uint16_t playerId, uint32_t color) {
    if (playerId >= kMaxPlayers) return;
    g_players[playerId].color = color;
}

void OnRemotePlayerDeath(uint16_t playerId) {
    if (playerId >= kMaxPlayers) return;
    RemotePlayerSlot &slot = g_players[playerId];
    if (slot.ped) {
        slot.ped->m_nHealth = 0.0f;
    }
}

void ApplyRemoteOnFootSync(uint16_t playerId, const SampOnFootSyncData &sync) {
    if (playerId >= kMaxPlayers) return;
    RemotePlayerSlot &slot = g_players[playerId];
    if (!slot.ped || !IsFinitePos(sync.pos[0], sync.pos[1], sync.pos[2])) return;

    if (slot.inVehicleId != 0xFFFF || slot.ped->m_nPedFlags.bInVehicle) {
        RemovePedFromVehicle(slot.ped);
        slot.inVehicleId = 0xFFFF;
    }

    slot.hasSync = true;
    slot.targetPos[0] = sync.pos[0];
    slot.targetPos[1] = sync.pos[1];
    slot.targetPos[2] = sync.pos[2];
    slot.moveSpeed[0] = sync.moveSpeed[0];
    slot.moveSpeed[1] = sync.moveSpeed[1];
    slot.moveSpeed[2] = sync.moveSpeed[2];
    slot.targetHeading = QuatToHeadingRad(sync.quat);

    slot.ped->m_nHealth = (float)sync.health;
    slot.ped->m_nArmour = (float)sync.armour;

    if (sync.currentWeapon != slot.currentWeapon) {
        slot.currentWeapon = sync.currentWeapon;
        EquipPedWeapon(slot.ped, sync.currentWeapon);
    }
}

void ApplyRemoteInCarSync(uint16_t playerId, const SampInCarSyncData &sync) {
    if (playerId >= kMaxPlayers || sync.vehicleId >= kMaxVehicles) return;
    RemotePlayerSlot &pSlot = g_players[playerId];
    VehicleSlot &vSlot = g_vehicles[sync.vehicleId];
    if (!IsFinitePos(sync.pos[0], sync.pos[1], sync.pos[2])) return;

    if (vSlot.active && vSlot.veh) {
        vSlot.hasSync = true;
        vSlot.targetPos[0] = sync.pos[0];
        vSlot.targetPos[1] = sync.pos[1];
        vSlot.targetPos[2] = sync.pos[2];
        vSlot.targetQuat[0] = sync.quat[0];
        vSlot.targetQuat[1] = sync.quat[1];
        vSlot.targetQuat[2] = sync.quat[2];
        vSlot.targetQuat[3] = sync.quat[3];
        vSlot.moveSpeed[0] = sync.moveSpeed[0];
        vSlot.moveSpeed[1] = sync.moveSpeed[1];
        vSlot.moveSpeed[2] = sync.moveSpeed[2];
        if (sync.carHealth > 0.0f && sync.carHealth <= 10000.0f) {
            vSlot.veh->m_nHealth = sync.carHealth;
        }
    }

    if (pSlot.ped) {
        if (vSlot.active && vSlot.veh &&
            (pSlot.inVehicleId != sync.vehicleId || !pSlot.ped->m_nPedFlags.bInVehicle)) {
            PutPedInVehicle(pSlot.ped, sync.vehicleId, 0);
        }
        pSlot.inVehicleId = sync.vehicleId;
        pSlot.seatId = 0;
        pSlot.hasSync = true;
        pSlot.targetPos[0] = sync.pos[0];
        pSlot.targetPos[1] = sync.pos[1];
        pSlot.targetPos[2] = sync.pos[2];
        pSlot.ped->m_nHealth = (float)sync.playerHealth;
        pSlot.ped->m_nArmour = (float)sync.playerArmour;
        if (sync.currentWeapon != pSlot.currentWeapon) {
            pSlot.currentWeapon = sync.currentWeapon;
            EquipPedWeapon(pSlot.ped, sync.currentWeapon);
        }
    }
}

void ApplyRemotePassengerSync(uint16_t playerId, const SampPassengerSyncData &sync) {
    if (playerId >= kMaxPlayers) return;
    RemotePlayerSlot &pSlot = g_players[playerId];
    if (!pSlot.ped || !IsFinitePos(sync.pos[0], sync.pos[1], sync.pos[2])) return;

    uint8_t seat = sync.seatFlags & 0x7F;
    if (seat == 0) seat = 1;
    if (sync.vehicleId < kMaxVehicles && g_vehicles[sync.vehicleId].veh &&
        (pSlot.inVehicleId != sync.vehicleId || !pSlot.ped->m_nPedFlags.bInVehicle)) {
        PutPedInVehicle(pSlot.ped, sync.vehicleId, seat);
    }

    pSlot.inVehicleId = sync.vehicleId;
    pSlot.seatId = seat;
    pSlot.hasSync = true;
    pSlot.targetPos[0] = sync.pos[0];
    pSlot.targetPos[1] = sync.pos[1];
    pSlot.targetPos[2] = sync.pos[2];
    pSlot.ped->m_nHealth = (float)sync.playerHealth;
    pSlot.ped->m_nArmour = (float)sync.playerArmour;
    if (sync.currentWeapon != pSlot.currentWeapon) {
        pSlot.currentWeapon = sync.currentWeapon;
        EquipPedWeapon(pSlot.ped, sync.currentWeapon);
    }
}

const char *GetPlayerName(uint16_t playerId) {
    if (playerId >= kMaxPlayers) return "";
    return g_players[playerId].name;
}

int GetStreamedPlayerCount() {
    return g_streamedPlayerCount;
}

uint16_t FindPlayerId(CPed *ped) {
    if (!ped) return 0xFFFF;
    for (int i = 0; i < kMaxPlayers; ++i) {
        if (g_players[i].streamedIn && g_players[i].ped == ped) {
            return (uint16_t)i;
        }
    }
    return 0xFFFF;
}

// ---------------------------------------------------------------------------
// Vehicle Pool
// ---------------------------------------------------------------------------

void AddVehicle(uint16_t vehicleId, int modelId, float x, float y, float z, float rotZ,
                int color1, int color2, float health, uint8_t /*interior*/) {
    if (vehicleId >= kMaxVehicles) return;
    if (modelId < 400 || modelId > 611) return;
    if (!IsFinitePos(x, y, z)) return;

    RemoveVehicle(vehicleId);

    if (!EnsureModelLoaded(modelId)) {
        POOL_LOGW("AddVehicle(%u): failed to load vehicle model %d", vehicleId, modelId);
        return;
    }

    CVehicle *veh = CCarCtrl::CreateCarForScript(modelId, CVector(x, y, z), false);
    if (!veh) {
        POOL_LOGW("AddVehicle(%u): CreateCarForScript(%d) returned null", vehicleId, modelId);
        return;
    }

    veh->SetHeading(rotZ * kDegToRad);
    if (color1 >= 0 && color1 <= 255) veh->m_colour1 = (uint8_t)color1;
    if (color2 >= 0 && color2 <= 255) veh->m_colour2 = (uint8_t)color2;
    if (health > 0.0f && health <= 10000.0f) veh->m_nHealth = health;

    VehicleSlot &slot = g_vehicles[vehicleId];
    slot.active = true;
    slot.modelId = modelId;
    slot.veh = veh;
    slot.vehHandle = CPools::GetVehicleRef(veh);
    slot.hasSync = false;
    slot.targetPos[0] = x;
    slot.targetPos[1] = y;
    slot.targetPos[2] = z;
    g_vehicleCount++;

    POOL_LOGI("Streamed IN vehicle %u model=%d at (%.1f, %.1f, %.1f) [total=%d]",
              vehicleId, modelId, x, y, z, g_vehicleCount);
}

void RemoveVehicle(uint16_t vehicleId) {
    if (vehicleId >= kMaxVehicles) return;
    VehicleSlot &slot = g_vehicles[vehicleId];
    if (slot.veh) {
        // Clear any remote player references to this vehicle
        for (int i = 0; i < kMaxPlayers; ++i) {
            if (g_players[i].inVehicleId == vehicleId) {
                g_players[i].inVehicleId = 0xFFFF;
            }
        }
        CVehicle *validVeh = GetValidVehicle(slot);
        if (validVeh) {
            CWorld::Remove(validVeh);
            delete validVeh;
        }
        slot.veh = nullptr;
        slot.vehHandle = -1;
        if (g_vehicleCount > 0) g_vehicleCount--;
    }
    slot.active = false;
    slot.hasSync = false;
}

void SetVehiclePos(uint16_t vehicleId, float x, float y, float z) {
    if (vehicleId >= kMaxVehicles || !g_vehicles[vehicleId].veh) return;
    if (!IsFinitePos(x, y, z)) return;
    g_vehicles[vehicleId].veh->Teleport(CVector(x, y, z), false);
    g_vehicles[vehicleId].targetPos[0] = x;
    g_vehicles[vehicleId].targetPos[1] = y;
    g_vehicles[vehicleId].targetPos[2] = z;
}

void SetVehicleZAngle(uint16_t vehicleId, float rotZ) {
    if (vehicleId >= kMaxVehicles || !g_vehicles[vehicleId].veh) return;
    g_vehicles[vehicleId].veh->SetHeading(rotZ * kDegToRad);
}

void SetVehicleHealth(uint16_t vehicleId, float health) {
    if (vehicleId >= kMaxVehicles || !g_vehicles[vehicleId].veh) return;
    g_vehicles[vehicleId].veh->m_nHealth = health;
}

void ApplyUnoccupiedSync(const SampUnoccupiedSyncData &sync) {
    if (sync.vehicleId >= kMaxVehicles || !g_vehicles[sync.vehicleId].veh) return;
    if (!IsFinitePos(sync.pos[0], sync.pos[1], sync.pos[2])) return;
    VehicleSlot &slot = g_vehicles[sync.vehicleId];
    slot.veh->Teleport(CVector(sync.pos[0], sync.pos[1], sync.pos[2]), false);
    slot.veh->m_vecMoveSpeed = CVector(sync.moveSpeed[0], sync.moveSpeed[1], sync.moveSpeed[2]);
    if (sync.health > 0.0f && sync.health <= 10000.0f) {
        slot.veh->m_nHealth = sync.health;
    }
}

CVehicle *GetVehicle(uint16_t vehicleId) {
    if (vehicleId >= kMaxVehicles) return nullptr;
    return g_vehicles[vehicleId].veh;
}

uint16_t FindVehicleId(CVehicle *veh) {
    if (!veh) return 0xFFFF;
    for (int i = 0; i < kMaxVehicles; ++i) {
        if (g_vehicles[i].active && g_vehicles[i].veh == veh) {
            return (uint16_t)i;
        }
    }
    return 0xFFFF;
}

int GetVehicleCount() {
    return g_vehicleCount;
}

// ---------------------------------------------------------------------------
// Object Pool
// ---------------------------------------------------------------------------

void CreateObject(uint16_t objectId, int modelId, float x, float y, float z,
                  float rxDeg, float ryDeg, float rzDeg) {
    if (objectId >= kMaxObjects) return;
    if (modelId <= 0 || modelId >= 20000) return;
    if (!IsFinitePos(x, y, z)) return;

    DestroyObject(objectId);

    // Require valid ColModel before CWorld::Add to prevent GetBoundCentre null deref
    if (!EnsureModelLoaded(modelId, true)) {
        return;
    }

    CObject *obj = CObject::Create(modelId, true);
    if (!obj) return;

    obj->ObjectCreatedBy = MISSION_OBJECT;
    obj->Teleport(CVector(x, y, z), false);
    obj->SetOrientation(rxDeg * kDegToRad, ryDeg * kDegToRad, rzDeg * kDegToRad);
    CWorld::Add(obj);

    ObjectSlot &slot = g_objects[objectId];
    slot.active = true;
    slot.modelId = modelId;
    slot.obj = obj;
    slot.objHandle = CPools::GetObjectRef(obj);
    g_objectCount++;
}

void DestroyObject(uint16_t objectId) {
    if (objectId >= kMaxObjects) return;
    ObjectSlot &slot = g_objects[objectId];
    if (slot.obj) {
        CObject *validObj = GetValidObject(slot);
        if (validObj) {
            CWorld::Remove(validObj);
            delete validObj;
        }
        slot.obj = nullptr;
        slot.objHandle = -1;
        if (g_objectCount > 0) g_objectCount--;
    }
    slot.active = false;
}

void SetObjectPos(uint16_t objectId, float x, float y, float z) {
    if (objectId >= kMaxObjects || !g_objects[objectId].obj) return;
    if (!IsFinitePos(x, y, z)) return;
    g_objects[objectId].obj->Teleport(CVector(x, y, z), false);
}

void SetObjectRot(uint16_t objectId, float rxDeg, float ryDeg, float rzDeg) {
    if (objectId >= kMaxObjects || !g_objects[objectId].obj) return;
    g_objects[objectId].obj->SetOrientation(rxDeg * kDegToRad, ryDeg * kDegToRad, rzDeg * kDegToRad);
}

int GetObjectCount() {
    return g_objectCount;
}

// ---------------------------------------------------------------------------
// Per-frame smooth interpolation for all remote entities
// ---------------------------------------------------------------------------

void UpdateAll(float dt) {
    float alpha = dt * 12.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    if (alpha < 0.05f) alpha = 0.05f;

    // 1. Update synced vehicles first
    for (int i = 0; i < kMaxVehicles; ++i) {
        VehicleSlot &slot = g_vehicles[i];
        if (!slot.active || !slot.hasSync) continue;
        if (!GetValidVehicle(slot)) { slot.active = false; continue; }

        CVector cur = slot.veh->GetPosition();
        float dx = slot.targetPos[0] - cur.x;
        float dy = slot.targetPos[1] - cur.y;
        float dz = slot.targetPos[2] - cur.z;
        float distSq = dx * dx + dy * dy + dz * dz;

        if (distSq > 25.0f) {
            slot.veh->Teleport(CVector(slot.targetPos[0], slot.targetPos[1], slot.targetPos[2]), false);
        } else if (distSq > 0.0004f) {
            slot.veh->Teleport(CVector(cur.x + dx * alpha, cur.y + dy * alpha, cur.z + dz * alpha), false);
        }

        ApplySampQuatToMatrix(slot.veh->GetMatrix(), slot.targetQuat);
        slot.veh->m_vecMoveSpeed = CVector(slot.moveSpeed[0], slot.moveSpeed[1], slot.moveSpeed[2]);
    }

    // 2. Update synced remote players
    for (int i = 0; i < kMaxPlayers; ++i) {
        RemotePlayerSlot &slot = g_players[i];
        if (!slot.streamedIn || !slot.hasSync) continue;
        if (!GetValidPed(slot)) { slot.streamedIn = false; continue; }

        // If seated in a streamed vehicle, let GTA:SA keep the ped attached to the seat
        if (slot.inVehicleId != 0xFFFF && slot.ped->m_nPedFlags.bInVehicle && slot.ped->m_pMyVehicle) {
            continue;
        }

        // Advance target slightly by synced velocity (dead-reckoning between 30Hz ticks)
        slot.targetPos[0] += slot.moveSpeed[0] * dt * 0.5f;
        slot.targetPos[1] += slot.moveSpeed[1] * dt * 0.5f;
        slot.targetPos[2] += slot.moveSpeed[2] * dt * 0.5f;

        CVector cur = slot.ped->GetPosition();
        float dx = slot.targetPos[0] - cur.x;
        float dy = slot.targetPos[1] - cur.y;
        float dz = slot.targetPos[2] - cur.z;
        float distSq = dx * dx + dy * dy + dz * dz;

        if (distSq > 25.0f) {
            slot.ped->Teleport(CVector(slot.targetPos[0], slot.targetPos[1], slot.targetPos[2]), false);
        } else if (distSq > 0.0001f) {
            // Smooth position update without Teleport() resetting tasks/ground state
            CVector nextPos(cur.x + dx * alpha, cur.y + dy * alpha, cur.z + dz * alpha);
            slot.ped->SetPosition(nextPos);
            slot.ped->UpdateRwMatrix();
            slot.ped->UpdateRwFrame();
        }

        // Smooth shortest-angle heading interpolation
        float curH = slot.ped->m_fCurrentHeading;
        float diffH = slot.targetHeading - curH;
        while (diffH > kPi) diffH -= 2.0f * kPi;
        while (diffH < -kPi) diffH += 2.0f * kPi;
        float nextH = curH + diffH * alpha;
        slot.ped->m_fCurrentHeading = nextH;
        slot.ped->m_fDesiredHeading = slot.targetHeading;
        slot.ped->SetHeading(nextH);

        // Zero GTA physics velocity so gravity/collisions don't fight synced interpolation
        slot.ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);

        // Smooth horizontal speed with hysteresis -> native GTA:SA CPed::SetMoveState + SetMoveAnim
        if (slot.ped->m_pRwObject && slot.ped->m_nHealth > 0.0f) {
            float rawSpd = hypotf(slot.moveSpeed[0], slot.moveSpeed[1]);
            slot.smoothSpeed = slot.smoothSpeed * 0.78f + rawSpd * 0.22f;
            float s = slot.smoothSpeed;

            int desired = slot.lastMoveState;
            switch (slot.lastMoveState) {
                case PEDMOVE_STILL:
                    if (s > 0.16f) desired = PEDMOVE_SPRINT;
                    else if (s > 0.08f) desired = PEDMOVE_RUN;
                    else if (s > 0.022f) desired = PEDMOVE_WALK;
                    break;
                case PEDMOVE_WALK:
                    if (s < 0.012f) desired = PEDMOVE_STILL;
                    else if (s > 0.16f) desired = PEDMOVE_SPRINT;
                    else if (s > 0.085f) desired = PEDMOVE_RUN;
                    break;
                case PEDMOVE_RUN:
                    if (s < 0.012f) desired = PEDMOVE_STILL;
                    else if (s < 0.055f) desired = PEDMOVE_WALK;
                    else if (s > 0.165f) desired = PEDMOVE_SPRINT;
                    break;
                case PEDMOVE_SPRINT:
                    if (s < 0.012f) desired = PEDMOVE_STILL;
                    else if (s < 0.055f) desired = PEDMOVE_WALK;
                    else if (s < 0.125f) desired = PEDMOVE_RUN;
                    break;
                default:
                    desired = PEDMOVE_STILL;
                    break;
            }

            slot.lastMoveState = desired;
            slot.ped->SetMoveState((eMoveState)desired);
            slot.ped->SetMoveAnim();
        }
    }

    // Update pickups (gentle spin + proximity trigger for local player)
    g_worldAnimTime += dt;
    CPlayerPed *localPed = CWorld::Players[0].pPed;
    CVector localPos = localPed ? localPed->GetPosition() : CVector(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < kMaxPickups; ++i) {
        PickupSlot &p = g_pickups[i];
        if (!p.active) continue;
        if (p.cooldown > 0.0f) p.cooldown -= dt;
        if (CObject *obj = GetValidPickupObj(p)) {
            obj->SetHeading(g_worldAnimTime * 1.8f);
            obj->UpdateRwMatrix();
            obj->UpdateRwFrame();
        }
        if (localPed && p.cooldown <= 0.0f && g_onPickupTrigger) {
            float dx = localPos.x - p.pos[0];
            float dy = localPos.y - p.pos[1];
            float dz = localPos.z - p.pos[2];
            if (dx * dx + dy * dy + dz * dz < (1.75f * 1.75f)) {
                p.cooldown = 3.0f;
                g_onPickupTrigger(i);
            }
        }
    }
}

int GatherNametags(SampNametagEntry *out, int maxCount, float maxDist) {
    if (!out || maxCount <= 0) return 0;

    CVector camPos = TheCamera.GetPosition();
    float maxDistSq = maxDist * maxDist;
    int count = 0;

    for (int i = 0; i < kMaxPlayers && count < maxCount; ++i) {
        const RemotePlayerSlot &slot = g_players[i];
        if (!slot.streamedIn || !slot.ped) continue;

        CVector pos = slot.ped->GetPosition();
        float dx = pos.x - camPos.x;
        float dy = pos.y - camPos.y;
        float dz = pos.z - camPos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > maxDistSq || distSq < 0.01f) continue;

        RwV3d worldPos = {pos.x, pos.y, pos.z + 1.15f};
        RwV3d screenPos = {0.0f, 0.0f, 0.0f};
        float sx = 0.0f, sy = 0.0f;
        if (!CSprite::CalcScreenCoors(worldPos, &screenPos, &sx, &sy, true, true)) continue;
        if (screenPos.z <= 0.1f) continue;

        SampNametagEntry &e = out[count++];
        e.playerId = (uint16_t)i;
        strncpy(e.name, slot.name[0] ? slot.name : "Player", sizeof(e.name) - 1);
        e.name[sizeof(e.name) - 1] = '\0';
        e.rgbaColor = (slot.color != 0) ? slot.color : 0xFFFFFFFF;
        e.screenX = screenPos.x;
        e.screenY = screenPos.y;
        e.distance = sqrtf(distSq);
        e.health = slot.ped->m_nHealth;
        e.armour = slot.ped->m_nArmour;
    }
    return count;
}

uint32_t GetPlayerColor(uint16_t playerId) {
    if (playerId >= kMaxPlayers) return 0xFFFFFFFF;
    uint32_t c = g_players[playerId].color;
    return (c != 0) ? c : 0xFFFFFFFF;
}

void UpdatePlayerScorePing(uint16_t playerId, int32_t score, uint32_t ping) {
    if (playerId >= kMaxPlayers) return;
    g_players[playerId].score = score;
    g_players[playerId].ping = ping;
}

int GatherScoreboard(SampScoreboardEntry *out, int maxCount,
                     uint16_t localId, const char *localName,
                     int32_t localScore, uint32_t localPing) {
    if (!out || maxCount <= 0) return 0;
    int count = 0;

    // Local player first
    if (localId < kMaxPlayers && count < maxCount) {
        SampScoreboardEntry &e = out[count++];
        e.playerId = localId;
        strncpy(e.name, (localName && localName[0]) ? localName : "Player", sizeof(e.name) - 1);
        e.name[sizeof(e.name) - 1] = '\0';
        e.rgbaColor = 0x66EEAAFF;
        e.score = localScore;
        e.ping = localPing;
    }

    for (int i = 0; i < kMaxPlayers && count < maxCount; ++i) {
        if ((uint16_t)i == localId) continue;
        const RemotePlayerSlot &slot = g_players[i];
        if (!slot.connected) continue;
        SampScoreboardEntry &e = out[count++];
        e.playerId = (uint16_t)i;
        strncpy(e.name, slot.name[0] ? slot.name : "Player", sizeof(e.name) - 1);
        e.name[sizeof(e.name) - 1] = '\0';
        e.rgbaColor = (slot.color != 0) ? slot.color : 0xFFFFFFFF;
        e.score = slot.score;
        e.ping = slot.ping;
    }
    return count;
}

void CreateTextLabel3D(uint16_t labelId, uint32_t color, float x, float y, float z,
                       float drawDist, uint16_t attachPlayerId,
                       uint16_t attachVehicleId, const char *text) {
    if (labelId >= kMaxTextLabels3D) return;
    TextLabel3DSlot &slot = g_labels3D[labelId];
    slot.active = true;
    slot.color = (color != 0) ? color : 0xFFFFFFFF;
    slot.pos[0] = x;
    slot.pos[1] = y;
    slot.pos[2] = z;
    slot.drawDist = (drawDist > 1.0f && drawDist < 500.0f) ? drawDist : 50.0f;
    slot.testLOS = false;
    slot.attachPlayerId = attachPlayerId;
    slot.attachVehicleId = attachVehicleId;
    if (text) {
        strncpy(slot.text, text, sizeof(slot.text) - 1);
        slot.text[sizeof(slot.text) - 1] = '\0';
    } else {
        slot.text[0] = '\0';
    }
}

void DeleteTextLabel3D(uint16_t labelId) {
    if (labelId >= kMaxTextLabels3D) return;
    g_labels3D[labelId].active = false;
}

int GatherTextLabels3D(SampTextLabel3DEntry *out, int maxCount) {
    if (!out || maxCount <= 0) return 0;

    CVector camPos = TheCamera.GetPosition();
    int count = 0;

    for (int i = 0; i < kMaxTextLabels3D && count < maxCount; ++i) {
        const TextLabel3DSlot &slot = g_labels3D[i];
        if (!slot.active || slot.text[0] == '\0') continue;

        float wx = slot.pos[0];
        float wy = slot.pos[1];
        float wz = slot.pos[2];

        if (slot.attachPlayerId != 0xFFFF) {
            if (slot.attachPlayerId >= kMaxPlayers) continue;
            CPed *p = GetValidPed(g_players[slot.attachPlayerId]);
            if (!p) continue;
            CVector base = p->GetPosition();
            wx += base.x;
            wy += base.y;
            wz += base.z;
        } else if (slot.attachVehicleId != 0xFFFF) {
            if (slot.attachVehicleId >= kMaxVehicles) continue;
            CVehicle *v = GetValidVehicle(g_vehicles[slot.attachVehicleId]);
            if (!v) continue;
            CVector base = v->GetPosition();
            wx += base.x;
            wy += base.y;
            wz += base.z;
        }

        if (!IsFinitePos(wx, wy, wz)) continue;

        float dx = wx - camPos.x;
        float dy = wy - camPos.y;
        float dz = wz - camPos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        float maxDistSq = slot.drawDist * slot.drawDist;
        if (distSq > maxDistSq || distSq < 0.01f) continue;

        RwV3d worldPos = {wx, wy, wz};
        RwV3d screenPos = {0.0f, 0.0f, 0.0f};
        float sx = 0.0f, sy = 0.0f;
        if (!CSprite::CalcScreenCoors(worldPos, &screenPos, &sx, &sy, true, true)) continue;
        if (screenPos.z <= 0.1f) continue;

        SampTextLabel3DEntry &e = out[count++];
        e.screenX = screenPos.x;
        e.screenY = screenPos.y;
        e.rgbaColor = slot.color;
        strncpy(e.text, slot.text, sizeof(e.text) - 1);
        e.text[sizeof(e.text) - 1] = '\0';
    }
    return count;
}

void SetCheckpoint(float x, float y, float z, float radius) {
    if (!IsFinitePos(x, y, z)) return;
    g_checkpoint.active = true;
    g_checkpoint.pos[0] = x;
    g_checkpoint.pos[1] = y;
    g_checkpoint.pos[2] = z;
    g_checkpoint.radius = (radius > 0.5f && radius < 100.0f) ? radius : 3.0f;
}

void DisableCheckpoint() {
    g_checkpoint.active = false;
}

void SetRaceCheckpoint(uint8_t type, float x, float y, float z,
                       float nextX, float nextY, float nextZ, float radius) {
    if (!IsFinitePos(x, y, z)) return;
    g_raceCheckpoint.active = true;
    g_raceCheckpoint.type = type;
    g_raceCheckpoint.pos[0] = x;
    g_raceCheckpoint.pos[1] = y;
    g_raceCheckpoint.pos[2] = z;
    g_raceCheckpoint.nextPos[0] = nextX;
    g_raceCheckpoint.nextPos[1] = nextY;
    g_raceCheckpoint.nextPos[2] = nextZ;
    g_raceCheckpoint.radius = (radius > 0.5f && radius < 100.0f) ? radius : 5.0f;
}

void DisableRaceCheckpoint() {
    g_raceCheckpoint.active = false;
}

void SetPickupCallback(SampPickupTriggerFn fn) {
    g_onPickupTrigger = fn;
}

void CreatePickup(int32_t pickupId, int32_t modelId, int32_t type, float x, float y, float z) {
    if (pickupId < 0 || pickupId >= kMaxPickups) return;
    if (!IsFinitePos(x, y, z)) return;
    DestroyPickup(pickupId);

    PickupSlot &slot = g_pickups[pickupId];
    slot.active = true;
    slot.modelId = modelId;
    slot.type = type;
    slot.pos[0] = x;
    slot.pos[1] = y;
    slot.pos[2] = z;
    slot.cooldown = 0.5f;

    if (EnsureModelLoaded(modelId, false)) {
        CObject *obj = CObject::Create(modelId, false);
        if (obj) {
            obj->SetPosition(CVector(x, y, z));
            obj->SetUsesCollision(false);
            obj->UpdateRwMatrix();
            obj->UpdateRwFrame();
            CWorld::Add(obj);
            slot.obj = obj;
            slot.objHandle = CPools::GetObjectRef(obj);
        }
    }
}

void DestroyPickup(int32_t pickupId) {
    if (pickupId < 0 || pickupId >= kMaxPickups) return;
    PickupSlot &slot = g_pickups[pickupId];
    if (CObject *obj = GetValidPickupObj(slot)) {
        CWorld::Remove(obj);
        delete obj;
    }
    slot.obj = nullptr;
    slot.objHandle = -1;
    slot.active = false;
}

CPed *GetRemotePlayerPed(uint16_t playerId) {
    if (playerId >= kMaxPlayers) return nullptr;
    return GetValidPed(g_players[playerId]);
}

void ApplyPlayerAnimation(CPed *ped, const char *animLib, const char *animName,
                          float fDelta, bool loop, bool lockX, bool lockY, bool freeze, uint32_t timeMs) {
    if (!ped || !ped->m_pRwObject || !animLib || !animLib[0] || !animName || !animName[0]) return;

    int32 blockIdx = CAnimManager::GetAnimationBlockIndex(animLib);
    if (blockIdx >= 0) {
        CAnimBlock *blk = CAnimManager::GetAnimationBlock(blockIdx);
        if (blk && !blk->m_loaded) {
            CStreaming::RequestAnimations(blockIdx, STRFLAG_PRIORITY_LOAD);
            CStreaming::LoadAllRequestedModels(false);
        }
        if (!blk || !blk->m_loaded) return;
    }

    int32 flags = ABA_FLAG_ISPLAYING;
    if (loop) flags |= ABA_FLAG_ISLOOPED;
    if (!lockX || !lockY) flags |= ABA_FLAG_CANEXTRACTVELOCITY | ABA_FLAG_CANEXTRACTXVELOCITY;
    if (!freeze) flags |= ABA_FLAG_ISFINISHAUTOREMOVE;

    int duration = (timeMs > 0) ? (int)timeMs : -1;
    float blend = (fDelta > 0.1f && fDelta < 20.0f) ? fDelta : 4.0f;

    CTaskSimpleRunNamedAnim *task = new CTaskSimpleRunNamedAnim(
        animName, animLib, flags, blend, duration, false, false, false, freeze);
    if (task && ped->GetPedIntelligence()) {
        ped->GetPedIntelligence()->GetTaskManager()->SetTask(task, CTaskManager::TASK_PRIORITY_PRIMARY, false);
    }
}

void ClearPlayerAnimations(CPed *ped) {
    if (!ped || !ped->GetPedIntelligence()) return;
    ped->GetPedIntelligence()->GetTaskManager()->SetTask(nullptr, CTaskManager::TASK_PRIORITY_PRIMARY, false);
}

static void DrawCylinder3D(float cx, float cy, float cz, float radius, float height,
                           uint8_t r, uint8_t g, uint8_t b, uint8_t alpha) {
    constexpr int kSegs = 28;
    RwIm3DVertex verts[kSegs * 2 + 2];
    for (int i = 0; i <= kSegs; ++i) {
        float ang = (float)i * (2.0f * kPi / (float)kSegs);
        float vx = cx + cosf(ang) * radius;
        float vy = cy + sinf(ang) * radius;

        RwIm3DVertex &vb = verts[i * 2];
        RwIm3DVertexSetPos(&vb, vx, vy, cz - 0.5f);
        RwIm3DVertexSetRGBA(&vb, r, g, b, alpha);
        RwIm3DVertexSetU(&vb, 0.0f);
        RwIm3DVertexSetV(&vb, 0.0f);

        RwIm3DVertex &vt = verts[i * 2 + 1];
        RwIm3DVertexSetPos(&vt, vx, vy, cz + height);
        RwIm3DVertexSetRGBA(&vt, r, g, b, (uint8_t)(alpha / 5));
        RwIm3DVertexSetU(&vt, 0.0f);
        RwIm3DVertexSetV(&vt, 1.0f);
    }
    if (RwIm3DTransform(verts, kSegs * 2 + 2, nullptr, rwIM3D_VERTEXRGBA)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
        RwIm3DEnd();
    }
}

void Render3D() {
    if (!g_checkpoint.active && !g_raceCheckpoint.active) return;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nullptr);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

    float pulse = 0.85f + 0.15f * sinf(g_worldAnimTime * 4.0f);
    if (g_checkpoint.active) {
        DrawCylinder3D(g_checkpoint.pos[0], g_checkpoint.pos[1], g_checkpoint.pos[2],
                       g_checkpoint.radius, 6.0f, 230, 35, 35, (uint8_t)(135.0f * pulse));
    }
    if (g_raceCheckpoint.active) {
        uint8_t r = (g_raceCheckpoint.type == 1 || g_raceCheckpoint.type == 4) ? 255 : 230;
        uint8_t g = (g_raceCheckpoint.type == 1 || g_raceCheckpoint.type == 4) ? 210 : 40;
        uint8_t b = 40;
        DrawCylinder3D(g_raceCheckpoint.pos[0], g_raceCheckpoint.pos[1], g_raceCheckpoint.pos[2],
                       g_raceCheckpoint.radius, 8.0f, r, g, b, (uint8_t)(150.0f * pulse));
    }

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
}

} // namespace SampWorldPools
