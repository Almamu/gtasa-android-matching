// The toolkit's platform backend: the little the toolkit needs from each platform, so toolkit/core and toolkit/api
// stay the same everywhere (constitution, Principle III). One implementation per platform under toolkit/backend/, and
// the host test program's in toolkit/host/.
#pragma once

#include <stdint.h>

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

}  // namespace backend
}  // namespace gta_toolkit
