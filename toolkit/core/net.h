// The mods' network (FR-029 to FR-032; research R9): non-blocking TCP and UDP sockets the toolkit owns, polled once a
// frame, name lookups on one worker thread, results delivered as events once a frame before on_frame. Nothing here
// blocks the game's frame.
#pragma once

#include <stdint.h>

#include <string>

namespace gta_toolkit
{

struct Mod;

namespace net
{

// at most this many connections and listeners a mod (FR-032)
const uint32_t kMaxConnections = 8;

// Finds the mod's on_net_* exports and checks their signatures; false with the reason if one is wrong.
bool BindExports(Mod &mod, std::string &error);

// The imports' work (toolkit/api/api_net.cpp checks the arguments and the permission first). Each returns a handle
// or a result as contracts/mod-abi.md says: -1 an unknown handle, -4 no free connection, -5 not ready yet.
int32_t Connect(Mod &mod, const std::string &host, uint16_t port, int kind);
int32_t Listen(Mod &mod, uint16_t port, int kind);
int32_t Accept(Mod &mod, int32_t listener);
int32_t Send(Mod &mod, int32_t handle, const void *data, uint32_t len);
int32_t Recv(Mod &mod, int32_t handle, void *buffer, uint32_t len);
int32_t Close(Mod &mod, int32_t handle);

// Closes everything a mod has open (when it's disabled, and at exit).
void CloseAll(Mod &mod);

// Once a frame: name lookups that finished, connections that opened or failed, listeners with a connection waiting,
// each queued as its mod's event; then every running mod's events, in the order they happened.
void Frame();

// Stops the lookup thread (at exit).
void Shutdown();

}  // namespace net
}  // namespace gta_toolkit
