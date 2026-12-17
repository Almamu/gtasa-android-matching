#include "SampClient.h"
#include "samp_engine_hooks.h"

#include <ctype.h>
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
extern const char *findKey(const char *sendValue);

// Decompiled GTA:SA engine headers (direct C++ access, zero binary hooking!)
#include "Code/Core/fileMgr.h"

namespace samp {

namespace {

constexpr uint32_t kNetGameVersion = 4057;  // SA-MP 0.3.7
constexpr const char *kClientVersion = "0.3.7";

struct ClientConfig {
    char host[128] = "127.0.0.1";
    int port = 7777;
    char name[32] = "RealLife_Player";
    char password[64] = "";
    bool online = true;
};

ClientConfig g_cfg;
RakClientInterface *g_rakClient = nullptr;
bool g_connected = false;
uint16_t g_localPlayerId = 0xFFFF;
uint32_t g_frameCount = 0;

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
    SAMP_LOGI("RPC_InitGame: connected to '%s' as playerId=%u (weather=%u time=%u spawns=%d)",
              hostName, playerId, byteWeather, byteWorldTime, iSpawnsAvailable);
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
    uint8_t len = pkt->data[1];
    if (len > 255) len = 255;
    if (pkt->length >= (unsigned int)(2 + len)) {
        memcpy(authIn, pkt->data + 2, len);
        authIn[len] = '\0';
    }

    const char *authOut = findKey(authIn);
    if (!authOut || authOut[0] == '\0') {
        SAMP_LOGW("ID_AUTH_KEY: unknown auth challenge '%s'", authIn);
        return;
    }

    RakNet::BitStream bs;
    uint8_t pktId = ID_AUTH_KEY;
    uint8_t outLen = (uint8_t)strlen(authOut);
    bs.Write(pktId);
    bs.Write(outLen);
    bs.Write(authOut, outLen);
    g_rakClient->Send(&bs, SYSTEM_PRIORITY, RELIABLE, 0);
    SAMP_LOGI("ID_AUTH_KEY: sent response (len=%u)", outLen);
}

static void RegisterCoreRpcs() {
    if (!g_rakClient) return;
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_InitGame, RPC_OnInitGame);
    g_rakClient->RegisterAsRemoteProcedureCall(&RPC_ClientMessage, RPC_OnClientMessage);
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
        SAMP_LOGI("SampClient::OnGameProcess frame=%u connected=%d", g_frameCount, g_connected ? 1 : 0);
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
                SAMP_LOGW("RakNet: Disconnected by server");
                break;
            case ID_CONNECTION_LOST:
                g_connected = false;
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
