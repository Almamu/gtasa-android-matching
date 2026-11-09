// The Linux port's backend: the log is stderr (where the port's own messages go), the user area is the one the port
// sets up at startup (port/linux/platform/SDL.cpp: $XDG_DATA_HOME/gtasa/ or ~/.local/share/gtasa/).
#include "../backend.h"

#include <stdio.h>
#include <time.h>

extern char StorageRootBuffer[512];

namespace gta_toolkit
{
namespace backend
{

void LogLine(const char *text, uint32_t len)
{
    fprintf(stderr, "%.*s\n", (int)len, text);
}

const char *UserDir()
{
    return StorageRootBuffer;
}

uint32_t MonotonicMs()
{
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint32_t)(now.tv_sec * 1000u + now.tv_nsec / 1000000);
}

}  // namespace backend
}  // namespace gta_toolkit
