// backend.h's directory and file functions for the POSIX platforms (Android, Linux, the host test program).
#include "../backend.h"

#include <dirent.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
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

void *FileOpen(const char *path, int mode)
{
    static const char *const kModes[] = {"rb", "wb", "ab"};
    if (mode < 0 || mode > 2)
        return nullptr;
    return fopen(path, kModes[mode]);
}

int32_t FileRead(void *file, void *buffer, int32_t len)
{
    return (int32_t)fread(buffer, 1, (size_t)len, (FILE *)file);
}

int32_t FileWrite(void *file, const void *buffer, int32_t len)
{
    size_t n = fwrite(buffer, 1, (size_t)len, (FILE *)file);
    fflush((FILE *)file);
    return (int32_t)n;
}

int32_t FileSize(void *file)
{
    struct stat info;
    fflush((FILE *)file);
    return fstat(fileno((FILE *)file), &info) == 0 ? (int32_t)info.st_size : -1;
}

bool FileSeek(void *file, int32_t position)
{
    return fseek((FILE *)file, position, SEEK_SET) == 0;
}

void FileClose(void *file)
{
    fclose((FILE *)file);
}

bool MakeDirs(const char *dir)
{
    std::string path(dir);
    for (size_t i = 1; i <= path.size(); i++)
        if (i == path.size() || path[i] == '/')
        {
            std::string part = path.substr(0, i);
            if (mkdir(part.c_str(), 0755) != 0 && errno != EEXIST)
                return false;
        }
    return true;
}

int64_t DirBytes(const char *dir)
{
    DIR *folder = opendir(dir);
    if (!folder)
        return 0;
    int64_t total = 0;
    while (struct dirent *entry = readdir(folder))
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        std::string path = std::string(dir) + "/" + entry->d_name;
        struct stat info;
        if (stat(path.c_str(), &info) != 0)
            continue;
        total += S_ISDIR(info.st_mode) ? DirBytes(path.c_str()) : (int64_t)info.st_size;
    }
    closedir(folder);
    return total;
}

}  // namespace backend
}  // namespace gta_toolkit
