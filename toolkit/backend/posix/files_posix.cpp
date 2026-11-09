// backend.h's directory and file functions for the POSIX platforms (Android, Linux, the host test program).
#include "../backend.h"

#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>

namespace gta_toolkit
{
namespace backend
{

bool ListDir(const char *dir, std::vector<std::string> &names)
{
    DIR *folder = opendir(dir);
    if (!folder)
        return false;
    while (struct dirent *entry = readdir(folder))
    {
        std::string path = std::string(dir) + "/" + entry->d_name;
        struct stat info;
        if (stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode))
            names.push_back(entry->d_name);
    }
    closedir(folder);
    return true;
}

bool ReadFile(const char *path, std::vector<uint8_t> &out, uint32_t maxBytes)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    uint8_t buffer[16384];
    size_t n;
    bool ok = true;
    while (ok && (n = fread(buffer, 1, sizeof(buffer), file)) > 0)
    {
        if (out.size() + n > maxBytes)
            ok = false;
        else
            out.insert(out.end(), buffer, buffer + n);
    }
    ok = ok && !ferror(file);
    fclose(file);
    return ok;
}

}  // namespace backend
}  // namespace gta_toolkit
