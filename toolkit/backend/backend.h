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

}  // namespace backend
}  // namespace gta_toolkit
