#include "files.h"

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

void ModFiles::CloseAll()
{
    files.clear();
}

}  // namespace gta_toolkit
