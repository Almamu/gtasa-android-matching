// The network (contracts/mod-abi.md "Network"; research R9): -3 until the player has allowed it for the mod
// (toolkit/core/permissions.h), then non-blocking sockets the toolkit owns (toolkit/core/net.h).
#include "api.h"

#include "../core/mod.h"
#include "../core/net.h"
#include "../core/permissions.h"
#include "registry.h"

#include <string>

namespace gta_toolkit
{

namespace
{

// the mod, if it may use the network
Mod *Permitted(wasm_exec_env_t execEnv)
{
    Mod *mod = CallingMod(execEnv);
    return mod && permissions::Network(*mod) ? mod : nullptr;
}

bool ValidKind(int32_t kind)
{
    return kind == 0 || kind == 1;
}

}  // namespace

int32_t Import_net_connect(wasm_exec_env_t execEnv, uint32_t host, uint32_t len, int32_t port, int32_t kind)
{
    Mod *mod = Permitted(execEnv);
    if (!mod)
        return -3;
    const char *bytes = (const char *)ModRange(execEnv, host, len);
    if (!bytes || len == 0 || len > 253 || port < 1 || port > 65535 || !ValidKind(kind))
        return -2;
    std::string name(bytes, len);
    // a host name or an address: no spaces, no control characters
    for (size_t i = 0; i < name.size(); i++)
        if ((unsigned char)name[i] <= ' ' || (unsigned char)name[i] >= 0x7f)
            return -2;
    return net::Connect(*mod, name, (uint16_t)port, kind);
}

int32_t Import_net_listen(wasm_exec_env_t execEnv, int32_t port, int32_t kind)
{
    Mod *mod = Permitted(execEnv);
    if (!mod)
        return -3;
    if (port < 1 || port > 65535 || !ValidKind(kind))
        return -2;
    return net::Listen(*mod, (uint16_t)port, kind);
}

int32_t Import_net_accept(wasm_exec_env_t execEnv, int32_t listener)
{
    Mod *mod = Permitted(execEnv);
    return mod ? net::Accept(*mod, listener) : -3;
}

int32_t Import_net_send(wasm_exec_env_t execEnv, int32_t connection, uint32_t data, uint32_t len)
{
    Mod *mod = Permitted(execEnv);
    if (!mod)
        return -3;
    const void *bytes = ModRange(execEnv, data, len);
    if (!bytes || (int32_t)len < 0)
        return -2;
    return net::Send(*mod, connection, bytes, len);
}

int32_t Import_net_recv(wasm_exec_env_t execEnv, int32_t connection, uint32_t buffer, uint32_t len)
{
    Mod *mod = Permitted(execEnv);
    if (!mod)
        return -3;
    void *bytes = ModRange(execEnv, buffer, len);
    if (!bytes || (int32_t)len < 0)
        return -2;
    return net::Recv(*mod, connection, bytes, len);
}

int32_t Import_net_close(wasm_exec_env_t execEnv, int32_t connection)
{
    Mod *mod = Permitted(execEnv);
    return mod ? net::Close(*mod, connection) : -3;
}

}  // namespace gta_toolkit
