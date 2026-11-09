// Files (contracts/mod-abi.md "Files"; research R8). The mod's package (pkg:, read only) for now; the game's data
// (game:) and the mod's own data area (data:) come with User Story 4 (tasks T059, T060), and return -3 until then.
#include "api.h"

#include "../core/mod.h"
#include "registry.h"

#include <string.h>

#include <string>

namespace gta_toolkit
{

namespace
{

const int32_t kModeRead = 0;

}  // namespace

int32_t Import_file_open(wasm_exec_env_t execEnv, int32_t area, uint32_t path, uint32_t len, int32_t mode)
{
    Mod *mod = CallingMod(execEnv);
    const char *bytes = (const char *)ModRange(execEnv, path, len);
    if (!mod || !bytes || len > 128)
        return -2;
    std::string name(bytes, len);
    if (!ValidModPath(name))
        return -2;
    if (area != FileArea_pkg)
        return area == FileArea_game || area == FileArea_data ? -3 : -2;
    if (mode != kModeRead)
        return -3;  // the package is read only
    // a package's files are its data/ entries
    const PackageEntry *entry = mod->package.Find("data/" + name);
    if (!entry)
        return -6;
    int32_t handle = mod->files.Allocate();
    if (handle < 0)
        return -4;
    OpenFile &file = mod->files.files[handle];
    file.open = true;
    file.area = area;
    file.offset = entry->offset;
    file.size = entry->length;
    file.position = 0;
    return handle;
}

int32_t Import_file_read(wasm_exec_env_t execEnv, int32_t handle, uint32_t buffer, uint32_t len)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    if (!file)
        return -1;
    char *out = (char *)ModRange(execEnv, buffer, len);
    if (!out || (int32_t)len < 0)
        return -2;
    uint32_t n = file->size - file->position < len ? file->size - file->position : len;
    memcpy(out, mod->package.bytes.data() + file->offset + file->position, n);
    file->position += n;
    return (int32_t)n;
}

int32_t Import_file_write(wasm_exec_env_t execEnv, int32_t handle, uint32_t buffer, uint32_t len)
{
    Mod *mod = CallingMod(execEnv);
    if (!mod || !mod->files.Get(handle))
        return -1;
    return -3;  // only the data area is writable (task T059)
}

int32_t Import_file_size(wasm_exec_env_t execEnv, int32_t handle)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    return file ? (int32_t)file->size : -1;
}

int32_t Import_file_seek(wasm_exec_env_t execEnv, int32_t handle, int32_t position)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    if (!file)
        return -1;
    if (position < 0 || (uint32_t)position > file->size)
        return -2;
    file->position = (uint32_t)position;
    return 0;
}

int32_t Import_file_close(wasm_exec_env_t execEnv, int32_t handle)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    if (!file)
        return -1;
    file->open = false;
    return 0;
}

}  // namespace gta_toolkit
