// The toolkit's platform backend: the little the toolkit needs from each platform, so toolkit/core and toolkit/api
// stay the same everywhere (constitution, Principle III). One implementation per platform under toolkit/backend/, and
// the host test program's in toolkit/host/.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace gta_toolkit
{
namespace backend
{

// Writes one line of the game's log (no newline in text).
void LogLine(const char *text, uint32_t len);

// The game's user area, where the mods folder and the mods' data areas live, ending in '/'.
const char *UserDir();

// Milliseconds from a monotonic clock (wraps after 49 days; only differences are used).
uint32_t MonotonicMs();

// A directory's entries (files only, names without the directory), in no particular order. False if it can't be read.
bool ListDir(const char *dir, std::vector<std::string> &names);

// A whole file's bytes, up to maxBytes; false if it can't be read or is larger.
bool ReadFile(const char *path, std::vector<uint8_t> &out, uint32_t maxBytes);

// Plain files, for the mods' data areas (toolkit/api/api_files.cpp). mode: 0 read, 1 write (create or truncate),
// 2 append. nullptr if it can't be opened.
void *FileOpen(const char *path, int mode);
int32_t FileRead(void *file, void *buffer, int32_t len);
int32_t FileWrite(void *file, const void *buffer, int32_t len);
int32_t FileSize(void *file);
bool FileSeek(void *file, int32_t position);
void FileClose(void *file);
// Sockets, non-blocking, for the mods' network (toolkit/core/net.cpp; research R9). A socket is an int (-1: none);
// kind 0 TCP, 1 UDP. An address is opaque here, NetAddr's bytes.
struct NetAddr
{
    uint8_t bytes[128];
    uint32_t len;
};
// Blocking (the toolkit calls it on its worker thread): host's first address for port; 0, or an error code < 0.
int32_t NetResolve(const char *host, uint16_t port, int kind, NetAddr *out);
// A socket connecting to addr (TCP: the connection starts; UDP: its peer is set): the socket, or -1.
int NetConnect(const NetAddr &addr, int kind);
// 1 once a TCP connection is open, 0 while it isn't yet, < 0 if it failed (an error code).
int NetConnected(int sock);
// A socket listening on port on every address (TCP) or bound to it (UDP); -1 if it can't.
int NetListen(uint16_t port, int kind);
// A waiting connection's socket, or -1 when there's none.
int NetAccept(int listener);
// Sends or receives at most len bytes: how many, -5 when it would block, 0 (receive) when the peer closed, another
// negative value on an error. For UDP, a send goes to the socket's peer, or to *to; a receive fills *from.
int32_t NetSend(int sock, const void *data, uint32_t len, const NetAddr *to);
int32_t NetRecv(int sock, void *buffer, uint32_t len, NetAddr *from);
void NetClose(int sock);
// Whether a read on sock (a listener: an accept) wouldn't block now.
bool NetReadable(int sock);

// Creates dir and the folders above it that don't exist yet.
bool MakeDirs(const char *dir);
// The bytes the files under dir take, all folders down; 0 if it doesn't exist.
int64_t DirBytes(const char *dir);

}  // namespace backend
}  // namespace gta_toolkit
