// The Android game builds' backend (task T064): the log goes to logcat with the tag gtasa-mods (adb logcat -s
// gtasa-mods); the user area is where the game keeps its own user files, StorageRootBuffer and BasePath as
// OS_FileOpen joins them for OSFDA_User (src/OSWrapper/OS_AND/ANDFile.cpp).
#include "../backend.h"

#include <android/log.h>
#include <time.h>

#include <string>

extern char StorageRootBuffer[512];  // src/OSWrapper/OS_AND/BUILD/jnilibs/nv_util/nv_util.h
extern const char *BasePath;  // src/OSWrapper/OS_AND/ANDFile.cpp

namespace gta_toolkit
{
namespace backend
{

void LogLine(const char *text, uint32_t len)
{
    __android_log_print(ANDROID_LOG_INFO, "gtasa-mods", "%.*s", (int)len, text);
}

const char *UserDir()
{
    // set by the time the toolkit starts (game.init); built each time in case the game changes it
    static std::string dir;
    // StorageRootBuffer ends in '/' (the game logs "Storage root is .../files/"); OS_FileOpen adds one anyway
    dir = StorageRootBuffer;
    if (dir.empty() || dir[dir.size() - 1] != '/')
        dir += '/';
    dir += BasePath ? BasePath : "";
    if (dir.empty() || dir[dir.size() - 1] != '/')
        dir += '/';
    return dir.c_str();
}

uint32_t MonotonicMs()
{
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint32_t)(now.tv_sec * 1000u + now.tv_nsec / 1000000);
}

}  // namespace backend
}  // namespace gta_toolkit
