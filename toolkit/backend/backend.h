// The toolkit's platform backend: the little the toolkit needs from each platform, so toolkit/core and toolkit/api
// stay the same everywhere (constitution, Principle III). One implementation per platform under toolkit/backend/, and
// the host test program's in toolkit/host/.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace gta_toolkit
{
namespace backend
{

// Writes one line of the game's log (no newline in text).
void LogLine(const char *text, uint32_t len);

// The game's user area, where the mods folder and the mods' data areas live, ending in '/'.
const char *UserDir();

// Milliseconds from a monotonic clock (wraps after 49 days; only differences are used).
uint32_t MonotonicMs();

// A directory's entries (files only, names without the directory), in no particular order. False if it can't be read.
bool ListDir(const char *dir, std::vector<std::string> &names);

// A whole file's bytes, up to maxBytes; false if it can't be read or is larger.
bool ReadFile(const char *path, std::vector<uint8_t> &out, uint32_t maxBytes);

// Plain files, for the mods' data areas (toolkit/api/api_files.cpp). mode: 0 read, 1 write (create or truncate),
// 2 append. nullptr if it can't be opened.
void *FileOpen(const char *path, int mode);
int32_t FileRead(void *file, void *buffer, int32_t len);
int32_t FileWrite(void *file, const void *buffer, int32_t len);
int32_t FileSize(void *file);
bool FileSeek(void *file, int32_t position);
void FileClose(void *file);
// Creates dir and the folders above it that don't exist yet.
bool MakeDirs(const char *dir);
// The bytes the files under dir take, all folders down; 0 if it doesn't exist.
int64_t DirBytes(const char *dir);

}  // namespace backend
}  // namespace gta_toolkit
