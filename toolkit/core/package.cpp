#include "package.h"

#include <algorithm>

namespace gta_toolkit
{

namespace
{

const uint32_t kLocalHeader = 0x04034b50;  // "PK\3\4"
const uint32_t kCentralHeader = 0x02014b50;  // "PK\1\2"
const uint32_t kEndOfCentral = 0x06054b50;  // "PK\5\6"

uint32_t U16(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8;
}
uint32_t U32(const uint8_t *p)
{
    return U16(p) | U16(p + 2) << 16;
}

uint32_t Crc32(const uint8_t *data, uint32_t len)
{
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; i++)
        {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    uint32_t crc = 0xffffffffu;
    for (uint32_t i = 0; i < len; i++)
        crc = table[(crc ^ data[i]) & 0xff] ^ (crc >> 8);
    return crc ^ 0xffffffffu;
}

bool NameLess(const PackageEntry &a, const PackageEntry &b)
{
    return a.name < b.name;
}

}  // namespace

std::string LowerPath(const std::string &path)
{
    std::string out = path;
    for (size_t i = 0; i < out.size(); i++)
        if (out[i] >= 'A' && out[i] <= 'Z')
            out[i] = (char)(out[i] - 'A' + 'a');
    return out;
}

bool ValidModPath(const std::string &path)
{
    if (path.empty() || path.size() > 128)
        return false;
    size_t start = 0;
    while (start <= path.size())
    {
        size_t end = path.find('/', start);
        if (end == std::string::npos)
            end = path.size();
        std::string part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == ".." || part[part.size() - 1] == '.')
            return false;
        for (size_t i = 0; i < part.size(); i++)
        {
            char c = part[i];
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
                  c == '.'))
                return false;
        }
        start = end + 1;
    }
    return true;
}

const PackageEntry *Package::Find(const std::string &name) const
{
    PackageEntry key = {LowerPath(name), 0, 0};
    std::vector<PackageEntry>::const_iterator it = std::lower_bound(entries.begin(), entries.end(), key, NameLess);
    return it != entries.end() && it->name == key.name ? &*it : nullptr;
}

bool ParsePackage(std::vector<uint8_t> &bytes, Package &package, std::string &error)
{
    package.bytes.swap(bytes);
    package.entries.clear();
    const uint8_t *data = package.bytes.data();
    uint32_t size = (uint32_t)package.bytes.size();
    uint32_t pos = 0;
    // the local headers, one after another, then the central directory: everything the zip holds is in the local
    // headers, so the central directory is only checked to start where they end
    while (pos + 4 <= size && U32(data + pos) == kLocalHeader)
    {
        if (pos + 30 > size)
        {
            error = "a header runs past the end of the file";
            return false;
        }
        const uint8_t *h = data + pos;
        uint32_t flags = U16(h + 6), method = U16(h + 8), crc = U32(h + 14);
        uint32_t compSize = U32(h + 18), uncompSize = U32(h + 22), nameLen = U16(h + 26), extraLen = U16(h + 28);
        uint32_t dataPos = pos + 30 + nameLen + extraLen;
        if (dataPos > size || compSize > size - dataPos)
        {
            error = "an entry runs past the end of the file";
            return false;
        }
        std::string name((const char *)h + 30, nameLen);
        if (flags & 1)
        {
            error = name + ": encrypted";
            return false;
        }
        if (flags & 8)
        {
            error = name + ": sizes after the data (a data descriptor): repackage with the SDK";
            return false;
        }
        if (method != 0 || compSize != uncompSize)
        {
            error = name + ": compressed (packages are stored zips: repackage with the SDK)";
            return false;
        }
        if (name.empty() || name[name.size() - 1] != '/')  // directories are only names; skipped
        {
            bool atRoot = name.find('/') == std::string::npos;
            if (atRoot ? LowerPath(name) != "mod.wasm"
                       : LowerPath(name).compare(0, 5, "data/") != 0 || !ValidModPath(name.substr(5)))
            {
                error = name + ": not mod.wasm or a data/ file following the path rules";
                return false;
            }
            if (Crc32(data + dataPos, compSize) != crc)
            {
                error = name + ": damaged (its CRC doesn't match)";
                return false;
            }
            PackageEntry entry = {LowerPath(name), dataPos, compSize};
            package.entries.push_back(entry);
        }
        pos = dataPos + compSize;
    }
    if (pos + 4 > size || (U32(data + pos) != kCentralHeader && U32(data + pos) != kEndOfCentral))
    {
        error = package.entries.empty() && pos == 0 ? "not a zip file" : "unexpected bytes after the entries";
        return false;
    }
    std::sort(package.entries.begin(), package.entries.end(), NameLess);
    for (size_t i = 1; i < package.entries.size(); i++)
        if (package.entries[i].name == package.entries[i - 1].name)
        {
            error = package.entries[i].name + ": given twice (names are compared case-insensitively)";
            return false;
        }
    if (!package.Find("mod.wasm"))
    {
        error = "no mod.wasm at its root";
        return false;
    }
    return true;
}

}  // namespace gta_toolkit
