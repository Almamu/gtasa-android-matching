#include "SampClient.h"
#include "samp_engine_hooks.h"

#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__ANDROID__)
#include <android/log.h>
#define SAMP_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GTASASamp", __VA_ARGS__)
#define SAMP_LOGW(...) __android_log_print(ANDROID_LOG_WARN, "GTASASamp", __VA_ARGS__)
#define SAMP_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "GTASASamp", __VA_ARGS__)
#else
#define SAMP_LOGI(...) do { printf("[GTASASamp] " __VA_ARGS__); printf("\n"); } while (0)
#define SAMP_LOGW(...) do { printf("[GTASASamp][W] " __VA_ARGS__); printf("\n"); } while (0)
#define SAMP_LOGE(...) do { printf("[GTASASamp][E] " __VA_ARGS__); printf("\n"); } while (0)
#endif

// RakNet (SA-MP 0.3.7)
#include "BitStream.h"
#include "PacketEnumerations.h"
#include "RakClientInterface.h"
#include "RakNetworkFactory.h"
#include "StringCompressor.h"
#include "SAMP/SAMPRPC.h"
extern void gen_auth_key(char *buf, char *auth_in);

// Decompiled GTA:SA engine headers (direct C++ access, zero binary hooking!)
#include "Code/Core/Camera.h"
#include "Code/Core/Clock.h"
#include "Code/Core/Pad.h"
#include "Code/Core/World.h"
#include "Code/Core/fileMgr.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Renderer/Weather.h"

namespace samp {

namespace {

constexpr uint32_t kNetGameVersion = 4057;  // SA-MP 0.3.7
constexpr const char *kClientVersion = "0.3.7";
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;

struct ClientConfig {
    char host[128] = "127.0.0.1";
    int port = 7777;
    char name[32] = "RealLife_Player";
    char password[64] = "";
    bool online = true;
};

#pragma pack(push, 1)
struct PlayerSpawnInfo {
    uint8_t byteTeam = 255;
    int32_t iSkin = 0;
    uint8_t unk = 0;
    float vecPos[3] = {0.0f, 0.0f, 5.0f};
    float fRotation = 0.0f;
    int32_t iSpawnWeapons[3] = {0, 0, 0};
    int32_t iSpawnWeaponsAmmo[3] = {0, 0, 0};
};

struct OnFootSyncData {
    uint16_t lrAnalog;
    uint16_t udAnalog;
    uint16_t wKeys;
    float vecPos[3];
    float quat[4];  // w, x, y, z
    uint8_t byteHealth;
    uint8_t byteArmour;
    uint8_t byteCurrentWeapon;
    uint8_t byteSpecialAction;
    float vecMoveSpeed[3];
    float vecSurfOffsets[3];
    uint16_t wSurfInfo;
    uint32_t dwAnimation;
};
#pragma pack(pop)
static_assert(sizeof(OnFootSyncData) == 68, "ONFOOT_SYNC_DATA must be 68 bytes");

ClientConfig g_cfg;
RakClientInterface *g_rakClient = nullptr;
bool g_connected = false;
bool g_inited = false;
bool g_hasSpawnInfo = false;
bool g_spawned = false;
uint16_t g_localPlayerId = 0xFFFF;
uint32_t g_frameCount = 0;
uint32_t g_syncCounter = 0;
PlayerSpawnInfo g_spawnInfo;
CVector g_camPos(0.0f, 0.0f, 0.0f);

static void trimInPlace(char *s) {
    if (!s) return;
    char *start = s;
    while (*start && isspace((unsigned char)*start)) start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
}

static void LoadSettingsIni() {
    CFileMgr::SetDir("SAMP");
    u_native fd = CFileMgr::OpenFile("settings.ini", "r");
    CFileMgr::SetDir("");
    if (fd == 0) {
        SAMP_LOGW("SAMP/settings.ini not found; using defaults (%s:%d as %s)",
                  g_cfg.host, g_cfg.port, g_cfg.name);
        return;
    }

    char buf[4096];
    int32 sz = CFileMgr::GetTotalSize(fd);
    if (sz <= 0) {
        CFileMgr::CloseFile(fd);
        return;
    }
    if (sz > (int32)(sizeof(buf) - 1)) sz = (int32)(sizeof(buf) - 1);
    CFileMgr::ReadBytes(fd, buf, sz);
    CFileMgr::CloseFile(fd);
    buf[sz] = '\0';

    char *saveptr = nullptr;
    for (char *line = strtok_r(buf, "\r\n", &saveptr); line != nullptr;
         line = strtok_r(nullptr, "\r\n", &saveptr)) {
        trimInPlace(line);
        if (line[0] == '\0' || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trimInPlace(key);
        trimInPlace(val);

        if (strcasecmp(key, "host") == 0) {
            snprintf(g_cfg.host, sizeof(g_cfg.host), "%s", val);
        } else if (strcasecmp(key, "port") == 0) {
            g_cfg.port = atoi(val);
        } else if (strcasecmp(key, "name") == 0) {
            snprintf(g_cfg.name, sizeof(g_cfg.name), "%s", val);
        } else if (strcasecmp(key, "password") == 0) {
            snprintf(g_cfg.password, sizeof(g_cfg.password), "%s", val);
        } else if (strcasecmp(key, "online") == 0) {
            g_cfg.online = (strcasecmp(val, "true") == 0 || strcmp(val, "1") == 0);
        }
    }

    SAMP_LOGI("Loaded SAMP/settings.ini: host=%s port=%d name=%s online=%d",
              g_cfg.host, g_cfg.port, g_cfg.name, g_cfg.online ? 1 : 0);
}

// --- Direct Engine Helpers (zero hooks!) ---

static CPlayerPed *GetLocalPed() {
    return CWorld::Players[0].pPed;
}

static void ApplyPlayerSkin(int32_t skinId) {
    CPlayerPed *ped = GetLocalPed();
    if (!ped || skinId < 0 || skinId > 311) return;
    if (skinId == 74) skinId = 0;  // invalid GTA:SA ped slot
    CStreaming::RequestModel(skinId, STRFLAG_PRIORITY_LOAD);
    CStreaming::LoadAllRequestedModels(true);
    if (CStreaming::HasModelLoaded(skinId)) {
        ped->SetModelIndex((uint32)skinId);
        SAMP_LOGI("Applied local player skin=%d", skinId);
    } else {
        SAMP_LOGW("Skin model %d failed to stream", skinId);
    }
}

static void ApplyPlayerPos(float x, float y, float z) {
    CPlayerPed *ped = GetLocalPed();
    if (!ped) return;
    CVector pos(x, y, z);
    CStreaming::LoadScene(pos);
    ped->Teleport(pos, false);
}

static void ApplyPlayerHeadingDeg(float deg) {
    CPlayerPed *ped = GetLocalPed();
    if (!ped) return;
    float rad = deg * kDegToRad;
    ped->m_fCurrentHeading = rad;
    ped->m_fDesiredHeading = rad;
    ped->SetHeading(rad);
}

static void PerformLocalSpawn() {
    CPlayerPed *ped = GetLocalPed();
    if (!ped) {
        SAMP_LOGW("PerformLocalSpawn: CWorld::Players[0].pPed is null");
        return;
    }

    ApplyPlayerSkin(g_spawnInfo.iSkin);
    ApplyPlayerPos(g_spawnInfo.vecPos[0], g_spawnInfo.vecPos[1], g_spawnInfo.vecPos[2] + 0.5f);
    ApplyPlayerHeadingDeg(g_spawnInfo.fRotation);
    ped->m_nHealth = 100.0f;
    ped->m_nArmour = 0.0f;
    TheCamera.RestoreWithJumpCut();

    CPad *pad = CPad::GetPad(0);
    if (pad) {
        pad->DisablePlayerControls = 0;
    }

    g_spawned = true;
    if (g_rakClient) {
        RakNet::BitStream bsSpawn;
        g_rakClient->RPC(&RPC_Spawn, &bsSpawn, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false,
                         UNASSIGNED_NETWORK_ID, nullptr);
    }
    SAMP_LOGI("LOCAL PLAYER SPAWNED! skin=%d pos=(%.2f, %.2f, %.2f) rot=%.1f",
              g_spawnInfo.iSkin, g_spawnInfo.vecPos[0], g_spawnInfo.vecPos[1],
              g_spawnInfo.vecPos[2], g_spawnInfo.fRotation);
}

static void SendOnFootSync() {
    if (!g_rakClient || !g_connected || !g_spawned) return;
    CPlayerPed *ped = GetLocalPed();
    if (!ped) return;

    OnFootSyncData sync{};
    const CVector &pos = ped->GetPosition();
    sync.vecPos[0] = pos.x;
    sync.vecPos[1] = pos.y;
    sync.vecPos[2] = pos.z;

    // Heading -> Z-axis quaternion (w, x, y, z)
    float halfAngle = ped->m_fCurrentHeading * 0.5f;
    sync.quat[0] = cosf(halfAngle);
    sync.quat[1] = 0.0f;
    sync.quat[2] = 0.0f;
    sync.quat[3] = sinf(halfAngle);

    float hp = ped->m_nHealth;
    float ar = ped->m_nArmour;
    if (hp < 0.0f) hp = 0.0f;
    if (hp > 255.0f) hp = 255.0f;
    if (ar < 0.0f) ar = 0.0f;
    if (ar > 255.0f) ar = 255.0f;
    sync.byteHealth = (uint8_t)hp;
    sync.byteArmour = (uint8_t)ar;

    CWeapon *wpn = ped->GetWeapon();
    sync.byteCurrentWeapon = wpn ? (uint8_t)wpn->m_eWeaponType : 0;

    sync.vecMoveSpeed[0] = ped->m_vecMoveSpeed.x;
    sync.vecMoveSpeed[1] = ped->m_vecMoveSpeed.y;
    sync.vecMoveSpeed[2] = ped->m_vecMoveSpeed.z;

    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_PLAYER_SYNC);
    bs.Write((const char *)&sync, sizeof(OnFootSyncData));
    g_rakClient->Send(&bs, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 0);

    g_syncCounter++;
    if (g_syncCounter == 1 || (g_syncCounter % 150) == 0) {
        SAMP_LOGI("Sent OnFootSync #%u pos=(%.1f, %.1f, %.1f) hp=%u",
                  g_syncCounter, pos.x, pos.y, pos.z, sync.byteHealth);
    }
}

// --- Core SA-MP 0.3.7 RPC Handlers ---

static void RPC_OnClientMessage(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint32_t color = 0;
    uint32_t len = 0;
    bs.Read(color);
    bs.Read(len);
    if (len > 511) len = 511;
    char msg[512];
    if (len > 0) bs.Read(msg, len);
    msg[len] = '\0';
    SAMP_LOGI("[CHAT #%08X] %s", color, msg);
}

static void RPC_OnInitGame(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);

    bool bZoneNames = false, bUseCJWalk = false, bAllowWeapons = false;
    bool bLimitGlobalChatRadius = false;
    float fGlobalChatRadius = 0.0f;
    bool bStuntBonus = false;
    float fNameTagDrawDistance = 0.0f;
    bool bDisableEnterExits = false, bNameTagLOS = false;
    bool bManualVehicleEngineAndLight = false;
    int32_t iSpawnsAvailable = 0;
    uint16_t playerId = 0;
    bool bShowPlayerTags = false;
    int32_t iShowPlayerMarkers = 0;
    uint8_t byteWorldTime = 12, byteWeather = 0;
    float fGravity = 0.008f;
    bool bLanMode = false;
    int32_t iDeathDropMoney = 0;
    bool bInstagib = false;
    int32_t iNetModeNormalOnfootSendRate = 40;
    int32_t iNetModeNormalIncarSendRate = 40;
    int32_t iNetModeFiringSendRate = 40;
    int32_t iNetModeSendMultiplier = 1;
    int32_t iLagCompMode = 0;
    uint8_t hostLen = 0;
    char hostName[256] = {};

    bs.ReadCompressed(bZoneNames);
    bs.ReadCompressed(bUseCJWalk);
    bs.ReadCompressed(bAllowWeapons);
    bs.ReadCompressed(bLimitGlobalChatRadius);
    bs.Read(fGlobalChatRadius);
    bs.ReadCompressed(bStuntBonus);
    bs.Read(fNameTagDrawDistance);
    bs.ReadCompressed(bDisableEnterExits);
    bs.ReadCompressed(bNameTagLOS);
    bs.ReadCompressed(bManualVehicleEngineAndLight);
    bs.Read(iSpawnsAvailable);
    bs.Read(playerId);
    bs.ReadCompressed(bShowPlayerTags);
    bs.Read(iShowPlayerMarkers);
    bs.Read(byteWorldTime);
    bs.Read(byteWeather);
    bs.Read(fGravity);
    bs.ReadCompressed(bLanMode);
    bs.Read(iDeathDropMoney);
    bs.ReadCompressed(bInstagib);
    bs.Read(iNetModeNormalOnfootSendRate);
    bs.Read(iNetModeNormalIncarSendRate);
    bs.Read(iNetModeFiringSendRate);
    bs.Read(iNetModeSendMultiplier);
    bs.Read(iLagCompMode);
    bs.Read(hostLen);
    if (hostLen > 0) {
        bs.Read(hostName, hostLen);
        hostName[hostLen] = '\0';
    }

    g_localPlayerId = playerId;
    g_inited = true;

    CClock::SetGameClock(byteWorldTime, 0, 0);
    CWeather::ForceWeatherNow((Int16)byteWeather);

    SAMP_LOGI("RPC_InitGame: '%s' playerId=%u weather=%u time=%u spawns=%d",
              hostName, playerId, byteWeather, byteWorldTime, iSpawnsAvailable);

    if (g_rakClient) {
        RakNet::BitStream bsReq;
        int32_t classId = 0;
        bsReq.Write(classId);
        g_rakClient->RPC(&RPC_RequestClass, &bsReq, HIGH_PRIORITY, RELIABLE, 0, false,
                         UNASSIGNED_NETWORK_ID, nullptr);
        SAMP_LOGI("Sent RPC_RequestClass(0)");
    }
}

static void RPC_OnRequestClass(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint8_t requestOutcome = 0;
    bs.Read(requestOutcome);
    bs.Read((char *)&g_spawnInfo, sizeof(PlayerSpawnInfo));
    g_hasSpawnInfo = (requestOutcome != 0);
    SAMP_LOGI("RPC_RequestClass reply: outcome=%u skin=%d pos=(%.1f, %.1f, %.1f)",
              requestOutcome, g_spawnInfo.iSkin, g_spawnInfo.vecPos[0],
              g_spawnInfo.vecPos[1], g_spawnInfo.vecPos[2]);

    if (g_hasSpawnInfo && g_rakClient && !g_spawned) {
        RakNet::BitStream bsReqSpawn;
        g_rakClient->RPC(&RPC_RequestSpawn, &bsReqSpawn, HIGH_PRIORITY, RELIABLE, 0, false,
                         UNASSIGNED_NETWORK_ID, nullptr);
        SAMP_LOGI("Sent RPC_RequestSpawn()");
    }
}

static void RPC_OnRequestSpawn(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint8_t response = 0;
    bs.Read(response);
    SAMP_LOGI("RPC_RequestSpawn reply: response=%u", response);
    if (response == 1 || response == 2) {
        PerformLocalSpawn();
    }
}

static void RPC_OnSetSpawnInfo(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    bs.Read((char *)&g_spawnInfo, sizeof(PlayerSpawnInfo));
    g_hasSpawnInfo = true;
    SAMP_LOGI("RPC_ScrSetSpawnInfo: skin=%d pos=(%.1f, %.1f, %.1f)",
              g_spawnInfo.iSkin, g_spawnInfo.vecPos[0], g_spawnInfo.vecPos[1], g_spawnInfo.vecPos[2]);
}

static void RPC_OnSpawnPlayer(RPCParameters *) {
    SAMP_LOGI("RPC_ScrSpawnPlayer");
    PerformLocalSpawn();
}

static void RPC_OnSetPlayerPos(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    float x = 0, y = 0, z = 0;
    bs.Read(x);
    bs.Read(y);
    bs.Read(z);
    ApplyPlayerPos(x, y, z);
    SAMP_LOGI("RPC_ScrSetPlayerPos: (%.2f, %.2f, %.2f)", x, y, z);
}

static void RPC_OnSetPlayerFacingAngle(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    float angle = 0.0f;
    bs.Read(angle);
    ApplyPlayerHeadingDeg(angle);
}

static void RPC_OnSetPlayerSkin(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    int32_t playerId = -1;
    uint32_t skinId = 0;
    bs.Read(playerId);
    bs.Read(skinId);
    if (playerId == (int32_t)g_localPlayerId) {
        ApplyPlayerSkin((int32_t)skinId);
    }
}

static void RPC_OnSetPlayerHealth(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    float hp = 100.0f;
    bs.Read(hp);
    if (CPlayerPed *ped = GetLocalPed()) ped->m_nHealth = hp;
}

static void RPC_OnSetPlayerArmour(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    float ar = 0.0f;
    bs.Read(ar);
    if (CPlayerPed *ped = GetLocalPed()) ped->m_nArmour = ar;
}

static void RPC_OnSetCameraPos(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    float x = 0, y = 0, z = 0;
    bs.Read(x);
    bs.Read(y);
    bs.Read(z);
    g_camPos = CVector(x, y, z);
    TheCamera.SetCamPositionForFixedMode(g_camPos, CVector(0.0f, 0.0f, 0.0f));
}

static void RPC_OnSetCameraLookAt(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    float x = 0, y = 0, z = 0;
    uint8_t cutType = 2;
    bs.Read(x);
    bs.Read(y);
    bs.Read(z);
    bs.Read(cutType);
    TheCamera.TakeControlNoEntity(CVector(x, y, z), (Int16)cutType, 1);
}

static void RPC_OnSetCameraBehindPlayer(RPCParameters *) {
    TheCamera.RestoreWithJumpCut();
}

static void RPC_OnTogglePlayerControllable(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint8_t controllable = 1;
    bs.Read(controllable);
    if (CPad *pad = CPad::GetPad(0)) {
        pad->DisablePlayerControls = controllable ? 0 : 1;
    }
}

static void RPC_OnSetWeather(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint8_t weather = 0;
    bs.Read(weather);
    CWeather::ForceWeatherNow((Int16)weather);
}

static void RPC_OnSetWorldTime(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint8_t hour = 12;
    bs.Read(hour);
    CClock::SetGameClock(hour, 0, 0);
}

static void RPC_OnSetPlayerTime(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint8_t hour = 12, minute = 0;
    bs.Read(hour);
    bs.Read(minute);
    CClock::SetGameClock(hour, minute, 0);
}

static void RPC_OnShowDialog(RPCParameters *params) {
    if (!params || !params->input) return;
    RakNet::BitStream bs(params->input, (params->numberOfBitsOfData / 8) + 1, false);
    uint16_t dialogId = 0;
    uint8_t style = 0, titleLen = 0;
    char title[128] = {};
    bs.Read(dialogId);
    bs.Read(style);
    bs.Read(titleLen);
    if (titleLen > 127) titleLen = 127;
    if (titleLen > 0) bs.Read(title, titleLen);
    title[titleLen] = '\0';
    SAMP_LOGI("RPC_ScrShowDialog: id=%u style=%u title='%s'", dialogId, style, title);
}

static void SendClientJoin(uint16_t playerId, uint32_t challenge) {
    if (!g_rakClient) return;
    uint32_t version = kNetGameVersion;
    uint8_t mod = 1;
    uint8_t nameLen = (uint8_t)strlen(g_cfg.name);
    uint32_t challengeResp = challenge ^ version;

    const char *authBs = "15121F6F18550C00AC4B4F8A167D0379BB0ACA99043";
    uint8_t authLen = (uint8_t)strlen(authBs);
    uint8_t verLen = (uint8_t)strlen(kClientVersion);

    RakNet::BitStream bs;
    bs.Write(version);
    bs.Write(mod);
    bs.Write(nameLen);
    bs.Write(g_cfg.name, nameLen);
    bs.Write(challengeResp);
    bs.Write(authLen);
    bs.Write(authBs, authLen);
    bs.Write(verLen);
    bs.Write(kClientVersion, verLen);

    g_rakClient->RPC(&RPC_ClientJoin, &bs, HIGH_PRIORITY, RELIABLE, 0, false, UNASSIGNED_NETWORK_ID, nullptr);
    SAMP_LOGI("Sent RPC_ClientJoin: name=%s playerId=%u challenge=0x%08X", g_cfg.name, playerId, challenge);
}

static void HandleAuthKey(Packet *pkt) {
    if (!pkt || !pkt->data || pkt->length < 2) return;
    char authIn[260] = {};
    char authOut[269] = {};
    uint8_t len = pkt->data[1];
    if (len > 255) len = 255;
    if (pkt->length >= (unsigned int)(2 + len)) {
        memcpy(authIn, pkt->data + 2, len);
        authIn[len] = '\0';
    }

    gen_auth_key(authOut, authIn);
    uint8_t outLen = (uint8_t)strlen(authOut);

    RakNet::BitStream bs;
    uint8_t pktId = ID_AUTH_KEY;
    bs.Write(pktId);
    bs.Write(outLen);
    bs.Write(authOut, outLen);
    g_rakClient->Send(&bs, SYSTEM_PRIORITY, RELIABLE, 0);
    SAMP_LOGI("ID_AUTH_KEY: challenge='%s' -> sent dynamic key (len=%u)", authIn, outLen);
}

static void RegisterCoreRpcs() {
    if (!g_rakClient) return;
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_InitGame, RPC_OnInitGame);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ClientMessage, RPC_OnClientMessage);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_RequestClass, RPC_OnRequestClass);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_RequestSpawn, RPC_OnRequestSpawn);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetSpawnInfo, RPC_OnSetSpawnInfo);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_Spawn, RPC_OnSpawnPlayer);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerPos, RPC_OnSetPlayerPos);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerPosFindZ, RPC_OnSetPlayerPos);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerFacingAngle, RPC_OnSetPlayerFacingAngle);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerSkin, RPC_OnSetPlayerSkin);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerHealth, RPC_OnSetPlayerHealth);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerArmour, RPC_OnSetPlayerArmour);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraPos, RPC_OnSetCameraPos);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraLookAt, RPC_OnSetCameraLookAt);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraBehindPlayer, RPC_OnSetCameraBehindPlayer);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ScrTogglePlayerControllable, RPC_OnTogglePlayerControllable);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_Weather, RPC_OnSetWeather);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_WorldTime, RPC_OnSetWorldTime);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_SetTimeEx, RPC_OnSetPlayerTime);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_DialogBox, RPC_OnShowDialog);
}

static void OnGameInitOnce() {
    SAMP_LOGI("SampClient::OnGameInitOnce");
    LoadSettingsIni();
}

static void OnGameInitialised() {
    SAMP_LOGI("SampClient::OnGameInitialised: world ready");
    if (!g_cfg.online) {
        SAMP_LOGI("SampClient: online=false in settings.ini, skipping RakNet connect");
        return;
    }

    g_rakClient = RakNetworkFactory::GetRakClientInterface();
    if (!g_rakClient) {
        SAMP_LOGE("RakNetworkFactory::GetRakClientInterface() returned null!");
        return;
    }

    RegisterCoreRpcs();
    if (g_cfg.password[0] != '\0') {
        g_rakClient->SetPassword(g_cfg.password);
    }

    bool ok = g_rakClient->Connect(g_cfg.host, (unsigned short)g_cfg.port, 0, 0, 5);
    SAMP_LOGI("RakClient::Connect(%s:%d) -> %s", g_cfg.host, g_cfg.port, ok ? "OK" : "FAILED");
}

static void OnGameProcess() {
    g_frameCount++;
    if (g_frameCount == 1 || g_frameCount == 60 || (g_frameCount % 600) == 0) {
        SAMP_LOGI("SampClient::OnGameProcess frame=%u connected=%d spawned=%d",
                  g_frameCount, g_connected ? 1 : 0, g_spawned ? 1 : 0);
    }

    if (!g_rakClient) return;

    Packet *pkt = nullptr;
    while ((pkt = g_rakClient->Receive()) != nullptr) {
        uint8_t id = pkt->data[0];
        switch (id) {
            case ID_AUTH_KEY:
                HandleAuthKey(pkt);
                break;

            case ID_CONNECTION_REQUEST_ACCEPTED: {
                g_connected = true;
                RakNet::BitStream bs(pkt->data, pkt->length, false);
                uint8_t pidByte = 0;
                uint32_t ip = 0;
                uint16_t port = 0;
                uint16_t playerId = 0;
                uint32_t challenge = 0;
                bs.Read(pidByte);
                bs.Read(ip);
                bs.Read(port);
                bs.Read(playerId);
                bs.Read(challenge);
                g_localPlayerId = playerId;
                SAMP_LOGI("ID_CONNECTION_REQUEST_ACCEPTED: playerId=%u challenge=0x%08X", playerId, challenge);
                SendClientJoin(playerId, challenge);
                break;
            }

            case ID_CONNECTION_ATTEMPT_FAILED:
                SAMP_LOGW("RakNet: ID_CONNECTION_ATTEMPT_FAILED (%s:%d)", g_cfg.host, g_cfg.port);
                break;
            case ID_NO_FREE_INCOMING_CONNECTIONS:
                SAMP_LOGW("RakNet: Server is full (ID_NO_FREE_INCOMING_CONNECTIONS)");
                break;
            case ID_DISCONNECTION_NOTIFICATION:
                g_connected = false;
                g_spawned = false;
                SAMP_LOGW("RakNet: Disconnected by server");
                break;
            case ID_CONNECTION_LOST:
                g_connected = false;
                g_spawned = false;
                SAMP_LOGW("RakNet: Connection lost");
                break;
            case ID_INVALID_PASSWORD:
                SAMP_LOGW("RakNet: Wrong server password");
                break;
            case ID_CONNECTION_BANNED:
                SAMP_LOGW("RakNet: Banned from server");
                break;

            // Real Life Roleplay custom protocols (ready to wire subsystems)
            case 220:
                SAMP_LOGI("Custom Packet 220 (Aurora CEF): %u bytes", pkt->length);
                break;
            case 222:
                SAMP_LOGI("Custom Packet 222 (SampVoice): %u bytes", pkt->length);
                break;
            case 252:
                SAMP_LOGI("Custom Packet 252 (KillFx): %u bytes", pkt->length);
                break;
            case 253:
                SAMP_LOGI("Custom Packet 253 (ZoneDome): %u bytes", pkt->length);
                break;
            case 254:
                SAMP_LOGI("Custom Packet 254 (PedClothes/Outfit): %u bytes", pkt->length);
                break;

            default:
                break;
        }
        g_rakClient->DeallocatePacket(pkt);
    }

    // Send On-Foot sync every 2 frames (~30 Hz at 60 FPS) once spawned
    if (g_spawned && (g_frameCount % 2) == 0) {
        SendOnFootSync();
    }
}

}  // namespace

void RegisterClientHooks() {
    SampEngineHooks &h = SampGetEngineHooks();
    h.on_game_init_once = OnGameInitOnce;
    h.on_game_initialised = OnGameInitialised;
    h.on_game_process = OnGameProcess;
}

}  // namespace samp

// Automatically register hookless SA-MP client callbacks when libGTASA.so loads.
__attribute__((constructor)) static void SampClientAutoRegister() {
    samp::RegisterClientHooks();
}
