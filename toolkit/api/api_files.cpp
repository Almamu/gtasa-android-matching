// Files (contracts/mod-abi.md "Files"; research R8): three areas, one set of path rules (contracts/package.md).
//   pkg:  (0) the mod's package's data/ entries, read only
//   game: (1) the game's data, through the game's own file layer (OBB and APK reads on Android), read only
//   data: (2) the mod's own area, mods/<id>/ in the user area, read, write and append, within kDataQuota
#include "api.h"

#include "../backend/backend.h"
#include "../core/mod.h"
#include "game.h"
#include "registry.h"

#include <string.h>

#include <string>

namespace gta_toolkit
{

namespace
{

const int32_t kModeRead = 0;
const int32_t kModeAppend = 2;

std::string DataDir(const Mod &mod)
{
    return std::string(backend::UserDir()) + "mods/" + mod.manifest.id;
}

}  // namespace

int32_t Import_file_open(wasm_exec_env_t execEnv, int32_t area, uint32_t path, uint32_t len, int32_t mode)
{
    Mod *mod = CallingMod(execEnv);
    const char *bytes = (const char *)ModRange(execEnv, path, len);
    if (!mod || !bytes || len > 128)
        return -2;
    std::string name(bytes, len);
    if (!ValidModPath(name) || area < FileArea_pkg || area > FileArea_data || mode < kModeRead || mode > kModeAppend)
        return -2;
    if (area != FileArea_data && mode != kModeRead)
        return -3;  // the package and the game's data are read only
    // the same names on every platform, whatever the file system does with case
    name = LowerPath(name);

    OpenFile file;
    file.open = true;
    file.area = area;
    file.mode = mode;
    if (area == FileArea_pkg)
    {
        const PackageEntry *entry = mod->package.Find("data/" + name);
        if (!entry)
            return -6;
        file.offset = entry->offset;
        file.size = entry->length;
    }
    else if (area == FileArea_game)
    {
        file.native = game::GameFileOpen(name.c_str());
        if (!file.native)
            return -6;
    }
    else
    {
        std::string full = DataDir(*mod) + "/" + name;
        if (mode != kModeRead)
        {
            if (mod->files.dataBytes < 0)
                mod->files.dataBytes = backend::DirBytes(DataDir(*mod).c_str());
            size_t slash = full.rfind('/');
            if (!backend::MakeDirs(full.substr(0, slash).c_str()))
                return -2;
            if (mode == 1)
            {
                // truncating gives the old size back to the quota
                if (void *old = backend::FileOpen(full.c_str(), kModeRead))
                {
                    mod->files.dataBytes -= backend::FileSize(old);
                    backend::FileClose(old);
                }
            }
        }
        file.native = backend::FileOpen(full.c_str(), mode);
        if (!file.native)
            return mode == kModeRead ? -6 : -2;
    }
    int32_t handle = mod->files.Allocate();
    if (handle < 0)
    {
        if (file.native)
        {
            if (area == FileArea_game)
                game::GameFileClose(file.native);
            else
                backend::FileClose(file.native);
        }
        return -4;
    }
    mod->files.files[handle] = file;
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
    if (file->mode != kModeRead)
        return -3;
    if (file->area == FileArea_game)
        return game::GameFileRead(file->native, out, (int32_t)len);
    if (file->area == FileArea_data)
        return backend::FileRead(file->native, out, (int32_t)len);
    uint32_t n = file->size - file->position < len ? file->size - file->position : len;
    memcpy(out, mod->package.bytes.data() + file->offset + file->position, n);
    file->position += n;
    return (int32_t)n;
}

int32_t Import_file_write(wasm_exec_env_t execEnv, int32_t handle, uint32_t buffer, uint32_t len)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    if (!file)
        return -1;
    const char *in = (const char *)ModRange(execEnv, buffer, len);
    if (!in || (int32_t)len < 0)
        return -2;
    if (file->area != FileArea_data || file->mode == kModeRead)
        return -3;
    if (mod->files.dataBytes + len > kDataQuota)
    {
        if (!mod->dataQuotaReported)
        {
            Log("%s: its data area is full (%d MiB)", mod->Label().c_str(), (int)(kDataQuota >> 20));
            mod->dataQuotaReported = true;
        }
        return -7;
    }
    int32_t n = backend::FileWrite(file->native, in, (int32_t)len);
    if (n > 0)
        mod->files.dataBytes += n;
    return n;
}

int32_t Import_file_size(wasm_exec_env_t execEnv, int32_t handle)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    if (!file)
        return -1;
    if (file->area == FileArea_game)
        return game::GameFileSize(file->native);
    if (file->area == FileArea_data)
        return backend::FileSize(file->native);
    return (int32_t)file->size;
}

int32_t Import_file_seek(wasm_exec_env_t execEnv, int32_t handle, int32_t position)
{
    Mod *mod = CallingMod(execEnv);
    OpenFile *file = mod ? mod->files.Get(handle) : nullptr;
    if (!file)
        return -1;
    if (position < 0 || position > Import_file_size(execEnv, handle))
        return -2;
    if (file->area == FileArea_game)
        return game::GameFileSeek(file->native, position) ? 0 : -2;
    if (file->area == FileArea_data)
        return file->mode == kModeRead && backend::FileSeek(file->native, position) ? 0 : -3;
    file->position = (uint32_t)position;
    return 0;
}

int32_t Import_file_close(wasm_exec_env_t execEnv, int32_t handle)
{
    Mod *mod = CallingMod(execEnv);
    if (!mod || !mod->files.Get(handle))
        return -1;
    mod->files.Close(handle);
    return 0;
}

}  // namespace gta_toolkit
