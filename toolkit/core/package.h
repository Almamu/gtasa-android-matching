// Reading a mod package, a .gtamod file (specs/001-embedded-mod-toolkit/contracts/package.md): a zip of stored entries,
// mod.wasm at the root and the mod's data under data/.
//
// The toolkit's own reader, not the game's ZIPFile: packages come from anyone, and ZIPFile::Initialize copies each
// entry's name into a 128-byte stack buffer with the length the file gives (research R5). This one checks every
// header against the file's size before using it, accepts stored entries only, and checks each entry's CRC.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace gta_toolkit
{

// the largest package the toolkit reads (it is read into memory whole)
const uint32_t kMaxPackageBytes = 64u * 1024 * 1024;

struct PackageEntry
{
    std::string name;  // as stored ("mod.wasm", "data/..."), lowercase
    uint32_t offset;  // the data's offset in the package's bytes
    uint32_t length;
};

struct Package
{
    std::vector<uint8_t> bytes;
    std::vector<PackageEntry> entries;  // sorted by name, bytewise

    // the entry named name (compared case-insensitively), or nullptr
    const PackageEntry *Find(const std::string &name) const;
};

// Parses a package's bytes (moved into package.bytes). False with the reason if it isn't a zip, has an entry that
// isn't stored or is encrypted, a name breaking the path rules or given twice, an entry at the root other than
// mod.wasm, no mod.wasm, or an entry whose data doesn't match its CRC.
bool ParsePackage(std::vector<uint8_t> &bytes, Package &package, std::string &error);

// The path rules of contracts/package.md for a path inside an area: ASCII letters, digits and "_-./"; relative,
// '/'-separated, no empty, "." or ".." components, no component ending in '.'; at most 128 bytes.
bool ValidModPath(const std::string &path);

// path in lowercase (paths are compared case-insensitively, the same on every platform)
std::string LowerPath(const std::string &path);

}  // namespace gta_toolkit
