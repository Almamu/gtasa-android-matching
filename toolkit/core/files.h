// A mod's open files (contracts/mod-abi.md "Files"; research R8): one table per mod, a handle is its index.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

namespace gta_toolkit
{

// at most this many open files per mod, and this much in its data area (FR-028)
const uint32_t kMaxOpenFiles = 16;
const int64_t kDataQuota = 16 * 1024 * 1024;

enum FileArea
{
    FileArea_pkg = 0,
    FileArea_game = 1,
    FileArea_data = 2,
};

struct OpenFile
{
    bool open = false;
    int area = 0;
    int mode = 0;  // 0 read, 1 write, 2 append
    // pkg: the entry's data in the mod's package
    uint32_t offset = 0, size = 0;
    uint32_t position = 0;
    // game: and data: the open file (toolkit/api/game.h's, or the backend's)
    void *native = nullptr;
};

struct ModFiles
{
    std::vector<OpenFile> files;

    // a free slot (a new handle), or -1 when kMaxOpenFiles are open
    int32_t Allocate();
    // the open file a handle names, or nullptr
    OpenFile *Get(int32_t handle);
    // closes one, or all (when the mod is disabled, and at exit)
    void Close(int32_t handle);
    void CloseAll();
    // the bytes the mod's data area holds, counted when it's first written in a session (-1: not yet)
    int64_t dataBytes = -1;
};

}  // namespace gta_toolkit
