#include "OmpCefHandshake.h"
#include "OmpCefCrypto.h"
#include "OmpCefKcp.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
static constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
static void CloseSock(SocketHandle s) { if (s != INVALID_SOCKET) closesocket(s); }
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
static constexpr SocketHandle kInvalidSocket = -1;
static void CloseSock(SocketHandle s) { if (s >= 0) close(s); }
#endif

#if defined(__ANDROID__)
#include <android/log.h>
#define CEF_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GTASAOmpCef", __VA_ARGS__)
#define CEF_LOGW(...) __android_log_print(ANDROID_LOG_WARN, "GTASAOmpCef", __VA_ARGS__)
#else
#define CEF_LOGI(...) do { printf("[GTASAOmpCef] " __VA_ARGS__); printf("\n"); } while (0)
#define CEF_LOGW(...) do { printf("[GTASAOmpCef][W] " __VA_ARGS__); printf("\n"); } while (0)
#endif

namespace OmpCefHandshake {
namespace {

using namespace zonaapple::ompcef;

constexpr uint8_t kTypeRequestJoin = 0;
constexpr uint8_t kTypeHandshakeChallenge = 1;
constexpr uint8_t kTypeHandshakeFinalize = 2;
constexpr uint8_t kTypeJoinResponse = 3;
constexpr uint8_t kTypeServerConfig = 4;
constexpr uint8_t kTypeDownloadComplete = 7;
constexpr uint8_t kTypeEmitEvent = 9;
constexpr uint8_t kTypeEmitBrowserEvent = 10;

constexpr uint32_t kDefaultClientVersion = (1u << 24) | (4u << 16) | (2u << 8) | 0u; // 1.4.2.0
constexpr int kCefPortOffset = 2;
constexpr int kMaxJoinAttempts = 12;

static uint64_t NowMs() {
    using namespace std::chrono;
    return (uint64_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static void WriteU8(std::vector<uint8_t> &out, uint8_t v) { out.push_back(v); }
static void WriteU32(std::vector<uint8_t> &out, uint32_t v) {
    out.push_back((uint8_t)(v & 0xFF));
    out.push_back((uint8_t)((v >> 8) & 0xFF));
    out.push_back((uint8_t)((v >> 16) & 0xFF));
    out.push_back((uint8_t)((v >> 24) & 0xFF));
}
static void WriteI32(std::vector<uint8_t> &out, int32_t v) { WriteU32(out, (uint32_t)v); }
static void WriteBytes(std::vector<uint8_t> &out, const uint8_t *p, uint32_t n) {
    WriteU32(out, n);
    if (n > 0) out.insert(out.end(), p, p + n);
}

struct Reader {
    const uint8_t *ptr = nullptr;
    size_t len = 0;
    size_t pos = 0;
    bool Has(size_t n) const { return pos <= len && (len - pos) >= n; }
    bool U8(uint8_t &v) { if (!Has(1)) return false; v = ptr[pos++]; return true; }
    bool U16(uint16_t &v) {
        if (!Has(2)) return false;
        v = (uint16_t)ptr[pos] | ((uint16_t)ptr[pos + 1] << 8);
        pos += 2;
        return true;
    }
    bool U32(uint32_t &v) {
        if (!Has(4)) return false;
        v = (uint32_t)ptr[pos] | ((uint32_t)ptr[pos + 1] << 8) |
            ((uint32_t)ptr[pos + 2] << 16) | ((uint32_t)ptr[pos + 3] << 24);
        pos += 4;
        return true;
    }
    bool I32(int32_t &v) { uint32_t u = 0; if (!U32(u)) return false; v = (int32_t)u; return true; }
    bool Str(std::string &s) {
        uint16_t n = 0;
        if (!U16(n) || !Has(n)) return false;
        s.assign((const char *)(ptr + pos), n);
        pos += n;
        return true;
    }
    bool Bytes(std::vector<uint8_t> &out, uint32_t maxLen) {
        uint32_t n = 0;
        if (!U32(n) || n > maxLen || !Has(n)) return false;
        out.assign(ptr + pos, ptr + pos + n);
        pos += n;
        return true;
    }
};

struct Session {
    std::mutex mutex;
    SocketHandle sock = kInvalidSocket;
    sockaddr_in remote{};
    std::atomic<bool> running{false};
    std::atomic<bool> connected{false};
    std::thread worker;

    int32_t playerId = 0;
    uint32_t clientVersion = kDefaultClientVersion;
    bool versionAdapted = false;
    int state = 0; // 1=joining, 2=finalizing, 3=kcp-connected
    int joinAttempts = 0;
    int finalizeAttempts = 0;
    uint64_t nextActionMs = 0;

    std::vector<uint8_t> cookie;
    uint8_t clientPk[32] = {};
    uint8_t clientSk[32] = {};
    uint8_t rxKey[32] = {};
    uint8_t txKey[32] = {};
    bool hasKeys = false;
    std::unique_ptr<Kcp> kcp;
};

Session g_sess;

static SocketHandle CreateNonBlockingUdp() {
    SocketHandle s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == kInvalidSocket) return kInvalidSocket;
#if defined(_WIN32)
    u_long mode = 1;
    ioctlsocket(s, FIONBIO, &mode);
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags >= 0) fcntl(s, F_SETFL, flags | O_NONBLOCK);
#endif
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(0);
    bind(s, (const sockaddr *)&local, sizeof(local));
    return s;
}

static void SendRawLocked(const uint8_t *data, size_t len) {
    if (g_sess.sock == kInvalidSocket || !data || len == 0) return;
    sendto(g_sess.sock, (const char *)data, (int)len, 0,
           (const sockaddr *)&g_sess.remote, sizeof(g_sess.remote));
}

static void SendKcpLocked(const std::vector<uint8_t> &plain) {
    if (!g_sess.kcp || !g_sess.hasKeys) return;
    uint8_t nonce[24];
    randomBytes(nonce, sizeof(nonce));
    std::vector<uint8_t> boxed = secretboxEncrypt(plain.data(), plain.size(), nonce, g_sess.txKey);
    std::vector<uint8_t> msg;
    msg.reserve(sizeof(nonce) + boxed.size());
    msg.insert(msg.end(), nonce, nonce + sizeof(nonce));
    msg.insert(msg.end(), boxed.begin(), boxed.end());
    g_sess.kcp->send(msg.data(), msg.size());
    g_sess.kcp->flush();
}

static void DrainKcpLocked() {
    if (!g_sess.kcp) return;
    std::vector<uint8_t> msg;
    while (g_sess.kcp->recv(msg)) {
        if (msg.size() < 24 + 16) continue;
        std::vector<uint8_t> plain;
        if (!secretboxDecrypt(plain, msg.data() + 24, msg.size() - 24, msg.data(), g_sess.rxKey)) {
            continue;
        }
        Reader r{plain.data(), plain.size(), 0};
        uint8_t type = 0;
        if (!r.U8(type)) continue;

        if (type == kTypeServerConfig) {
            CEF_LOGI("Received ServerConfig -> sending DownloadComplete");
            std::vector<uint8_t> dc = {kTypeDownloadComplete};
            SendKcpLocked(dc);
        } else if (type == kTypeEmitEvent || type == kTypeEmitBrowserEvent) {
            int32_t browserId = 0;
            std::string evName;
            uint8_t argc = 0;
            if (r.I32(browserId) && r.Str(evName) && r.U8(argc)) {
                CEF_LOGI("Server CEF event: browser=%d event='%s' args=%u",
                         browserId, evName.c_str(), argc);
            }
        }
    }
}

static void HandleUdpLocked(const uint8_t *data, size_t len) {
    if (g_sess.state == 3 && g_sess.kcp) {
        g_sess.kcp->input(data, len);
        DrainKcpLocked();
        return;
    }

    Reader r{data, len, 0};
    uint8_t type = 0;
    if (!r.U8(type)) return;

    if (type == kTypeHandshakeChallenge && (g_sess.state == 1 || g_sess.state == 2)) {
        std::vector<uint8_t> cookie, serverPk;
        if (!r.Bytes(cookie, 64) || !r.Bytes(serverPk, 32) || serverPk.size() != 32) return;

        g_sess.cookie = std::move(cookie);
        generateKeypair(g_sess.clientPk, g_sess.clientSk);
        if (!kxClientSessionKeys(g_sess.rxKey, g_sess.txKey,
                                 g_sess.clientPk, g_sess.clientSk, serverPk.data())) {
            std::memset(g_sess.clientSk, 0, sizeof(g_sess.clientSk));
            CEF_LOGW("X25519 key exchange failed");
            return;
        }
        std::memset(g_sess.clientSk, 0, sizeof(g_sess.clientSk));
        g_sess.hasKeys = true;
        g_sess.state = 2;
        g_sess.finalizeAttempts = 0;
        g_sess.nextActionMs = NowMs() + 500;

        std::vector<uint8_t> fin;
        WriteU8(fin, kTypeHandshakeFinalize);
        WriteBytes(fin, g_sess.cookie.data(), (uint32_t)g_sess.cookie.size());
        WriteBytes(fin, g_sess.clientPk, 32);
        SendRawLocked(fin.data(), fin.size());
        CEF_LOGI("HandshakeChallenge received -> sent HandshakeFinalize");
    } else if (type == kTypeJoinResponse && (g_sess.state == 2 || g_sess.state == 1)) {
        uint8_t acc = 0;
        uint32_t convId = 0;
        std::string manifestJson;
        if (!r.U8(acc) || !r.U32(convId) || !r.Str(manifestJson)) return;

        if (!acc) {
            uint8_t reason = 0;
            uint32_t srvVer = 0, cliVer = 0;
            std::string msg;
            if (r.Has(1)) r.U8(reason);
            if (r.Has(4)) r.U32(srvVer);
            if (r.Has(4)) r.U32(cliVer);
            if (r.Has(2)) r.Str(msg);
            if (srvVer != 0 && srvVer != g_sess.clientVersion && !g_sess.versionAdapted) {
                g_sess.clientVersion = srvVer;
                g_sess.versionAdapted = true;
                g_sess.state = 1;
                g_sess.hasKeys = false;
                g_sess.nextActionMs = NowMs();
                CEF_LOGI("Adapting CEF clientVersion to server 0x%08X", srvVer);
                return;
            }
            CEF_LOGW("Aurora CEF rejected: reason=%u msg='%s'", reason, msg.c_str());
            g_sess.running = false;
            return;
        }

        if (!g_sess.hasKeys) return;
        g_sess.kcp.reset(new Kcp(convId, [](const uint8_t *d, size_t l) {
            SendRawLocked(d, l);
        }));
        g_sess.kcp->setNodelay(true, 10, 2, false);
        g_sess.kcp->setWindowSize(128, 128);
        g_sess.state = 3;
        g_sess.connected = true;
        CEF_LOGI("Aurora CEF CONNECTED! kcpConv=%u manifestLen=%zu", convId, manifestJson.size());
    }
}

static void WorkerLoop() {
    uint8_t buf[8192];
    while (g_sess.running) {
        {
            std::lock_guard<std::mutex> lock(g_sess.mutex);
            if (!g_sess.running || g_sess.sock == kInvalidSocket) break;

            // Drain incoming UDP packets
            for (;;) {
                sockaddr_in from{};
                socklen_t fromLen = sizeof(from);
                int n = (int)recvfrom(g_sess.sock, (char *)buf, sizeof(buf), 0,
                                      (sockaddr *)&from, &fromLen);
                if (n <= 0) break;
                HandleUdpLocked(buf, (size_t)n);
            }

            uint64_t now = NowMs();
            if (g_sess.state == 1 && now >= g_sess.nextActionMs) {
                g_sess.joinAttempts++;
                if (g_sess.joinAttempts > kMaxJoinAttempts) {
                    // Normal SA-MP servers don't run Aurora CEF on gamePort+2; stop quietly.
                    g_sess.running = false;
                    break;
                }
                if (g_sess.joinAttempts >= 2) {
                    SocketHandle ns = CreateNonBlockingUdp();
                    if (ns != kInvalidSocket) {
                        CloseSock(g_sess.sock);
                        g_sess.sock = ns;
                    }
                }
                std::vector<uint8_t> req;
                WriteU8(req, kTypeRequestJoin);
                WriteI32(req, g_sess.playerId);
                WriteU32(req, g_sess.clientVersion);
                SendRawLocked(req.data(), req.size());
                g_sess.nextActionMs = now + 500;
            } else if (g_sess.state == 2 && now >= g_sess.nextActionMs) {
                g_sess.finalizeAttempts++;
                if (g_sess.finalizeAttempts <= 3 && g_sess.hasKeys && !g_sess.cookie.empty()) {
                    std::vector<uint8_t> fin;
                    WriteU8(fin, kTypeHandshakeFinalize);
                    WriteBytes(fin, g_sess.cookie.data(), (uint32_t)g_sess.cookie.size());
                    WriteBytes(fin, g_sess.clientPk, 32);
                    SendRawLocked(fin.data(), fin.size());
                    g_sess.nextActionMs = now + 500;
                } else {
                    g_sess.state = 1;
                    g_sess.hasKeys = false;
                    g_sess.nextActionMs = now;
                }
            } else if (g_sess.state == 3 && g_sess.kcp) {
                g_sess.kcp->update((uint32_t)now);
                DrainKcpLocked();
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

} // namespace

void Start(const char *host, uint16_t gamePort, int32_t playerId) {
    Stop();
    if (!host || !host[0] || gamePort == 0) return;

    uint16_t cefPort = (uint16_t)(gamePort + kCefPortOffset);
    sockaddr_in remote{};
    remote.sin_family = AF_INET;
    remote.sin_port = htons(cefPort);

    struct addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    struct addrinfo *res = nullptr;
    if (getaddrinfo(host, nullptr, &hints, &res) != 0 || !res) {
        CEF_LOGW("Failed to resolve CEF host %s", host);
        return;
    }
    remote.sin_addr = ((sockaddr_in *)res->ai_addr)->sin_addr;
    freeaddrinfo(res);

    SocketHandle s = CreateNonBlockingUdp();
    if (s == kInvalidSocket) {
        CEF_LOGW("Failed to create UDP socket for CEF");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(g_sess.mutex);
        g_sess.sock = s;
        g_sess.remote = remote;
        g_sess.playerId = playerId;
        g_sess.clientVersion = kDefaultClientVersion;
        g_sess.versionAdapted = false;
        g_sess.state = 1;
        g_sess.joinAttempts = 0;
        g_sess.finalizeAttempts = 0;
        g_sess.nextActionMs = NowMs() + 100;
        g_sess.hasKeys = false;
        g_sess.kcp.reset();
        g_sess.connected = false;
        g_sess.running = true;
    }

    CEF_LOGI("Starting Aurora CEF handshake to %s:%u (playerId=%d)", host, cefPort, playerId);
    g_sess.worker = std::thread(WorkerLoop);
}

void Stop() {
    SocketHandle toClose = kInvalidSocket;
    {
        std::lock_guard<std::mutex> lock(g_sess.mutex);
        g_sess.running = false;
        g_sess.connected = false;
        g_sess.state = 0;
        g_sess.kcp.reset();
        toClose = g_sess.sock;
        g_sess.sock = kInvalidSocket;
    }
    if (toClose != kInvalidSocket) CloseSock(toClose);
    if (g_sess.worker.joinable()) g_sess.worker.join();
}

bool IsConnected() {
    return g_sess.connected.load();
}

} // namespace OmpCefHandshake
