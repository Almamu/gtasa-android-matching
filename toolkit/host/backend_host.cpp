// The host test program's backend: log lines go to stdout and are kept for the expectation checks; the user area is
// a directory the program chooses.
#include "../backend/backend.h"
#include "game_stub.h"

#include <stdio.h>
#include <time.h>

namespace
{

std::vector<std::string> g_lines;
std::string g_userDir;

}  // namespace

namespace gta_toolkit
{
namespace host
{

const std::vector<std::string> &LoggedLines()
{
    return g_lines;
}

void SetUserDir(const std::string &dir)
{
    g_userDir = dir;
    if (g_userDir.empty() || g_userDir[g_userDir.size() - 1] != '/')
        g_userDir += '/';
}

}  // namespace host

namespace backend
{

void LogLine(const char *text, uint32_t len)
{
    g_lines.push_back(std::string(text, len));
    printf("%.*s\n", (int)len, text);
}

const char *UserDir()
{
    return g_userDir.c_str();
}

uint32_t MonotonicMs()
{
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint32_t)(now.tv_sec * 1000u + now.tv_nsec / 1000000);
}

}  // namespace backend
}  // namespace gta_toolkit
