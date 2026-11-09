// A mod's open files (contracts/mod-abi.md "Files"; research R8): one table per mod, a handle is its index.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

namespace gta_toolkit
{

// at most this many open files per mod (FR-028)
const uint32_t kMaxOpenFiles = 16;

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
    // pkg: the entry's data in the mod's package
    uint32_t offset = 0, size = 0;
    uint32_t position = 0;
};

struct ModFiles
{
    std::vector<OpenFile> files;

    // a free slot (a new handle), or -1 when kMaxOpenFiles are open
    int32_t Allocate();
    // the open file a handle names, or nullptr
    OpenFile *Get(int32_t handle);
    void CloseAll();
};

}  // namespace gta_toolkit
