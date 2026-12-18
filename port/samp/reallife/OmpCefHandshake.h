#pragma once

#include <stdint.h>

// Cross-platform Aurora / OMP CEF UDP+KCP+X25519 transport client.
// Connects to gamePort + 2 immediately on RPC_ClientJoin so open.mp servers
// using aurora-mp/omp-cef complete the CEF handshake and emit browser events.

namespace OmpCefHandshake {

void Start(const char *host, uint16_t gamePort, int32_t playerId);
void Stop();
bool IsConnected();

} // namespace OmpCefHandshake
