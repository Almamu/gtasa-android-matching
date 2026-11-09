#include "files.h"

#include "../api/game.h"
#include "../backend/backend.h"

namespace gta_toolkit
{

int32_t ModFiles::Allocate()
{
    for (size_t i = 0; i < files.size(); i++)
        if (!files[i].open)
            return (int32_t)i;
    if (files.size() >= kMaxOpenFiles)
        return -1;
    files.push_back(OpenFile());
    return (int32_t)files.size() - 1;
}

OpenFile *ModFiles::Get(int32_t handle)
{
    if (handle < 0 || (size_t)handle >= files.size() || !files[handle].open)
        return nullptr;
    return &files[handle];
}

void ModFiles::Close(int32_t handle)
{
    OpenFile *file = Get(handle);
    if (!file)
        return;
    if (file->native)
    {
        if (file->area == FileArea_game)
            game::GameFileClose(file->native);
        else
            backend::FileClose(file->native);
    }
    *file = OpenFile();
}

void ModFiles::CloseAll()
{
    for (size_t i = 0; i < files.size(); i++)
        Close((int32_t)i);
    files.clear();
}

}  // namespace gta_toolkit
