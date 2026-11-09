#include "manifest.h"

#include <string.h>

namespace gta_toolkit
{

namespace
{

const uint32_t kMagic = 0x444F4D47;  // "GMOD"
const uint32_t kKnownPermissions = kPermissionNetwork;
const char kSectionName[] = "gta.manifest";

// A little-endian reader over the section that remembers the first failure.
struct Reader
{
    const uint8_t *p;
    size_t left;
    std::string error;

    bool Need(size_t n, const char *what)
    {
        if (!error.empty())
            return false;
        if (left < n)
        {
            error = std::string(what) + ": the section ends early";
            return false;
        }
        return true;
    }
    uint32_t U(size_t n, const char *what)
    {
        if (!Need(n, what))
            return 0;
        uint32_t value = 0;
        for (size_t i = 0; i < n; i++)
            value |= (uint32_t)p[i] << (8 * i);
        p += n;
        left -= n;
        return value;
    }
    std::string Str(size_t limit, const char *what)
    {
        uint32_t n = U(2, what);
        if (!Need(n, what))
            return std::string();
        if (n > limit)
        {
            error = std::string(what) + " is " + std::to_string(n) + " bytes, at most " + std::to_string(limit);
            return std::string();
        }
        std::string s((const char *)p, n);
        p += n;
        left -= n;
        return s;
    }
};

bool ValidUtf8(const std::string &s)
{
    size_t i = 0;
    while (i < s.size())
    {
        unsigned char c = (unsigned char)s[i];
        size_t extra = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : 4;
        if (extra == 4 || i + extra >= s.size())
            return false;
        for (size_t k = 1; k <= extra; k++)
            if (((unsigned char)s[i + k] >> 6) != 2)
                return false;
        i += extra + 1;
    }
    return true;
}

bool ValidId(const std::string &id)
{
    if (id.empty() || id.size() > 32)
        return false;
    for (size_t i = 0; i < id.size(); i++)
    {
        char c = id[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return false;
    }
    return true;
}

bool EndsWith(const std::string &s, const char *suffix)
{
    size_t n = strlen(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

// An unsigned LEB128 value of at most 32 bits.
bool Leb(const uint8_t *&p, const uint8_t *end, uint32_t &out)
{
    out = 0;
    for (int shift = 0; shift < 35; shift += 7)
    {
        if (p == end)
            return false;
        uint8_t byte = *p++;
        out |= (uint32_t)(byte & 0x7f) << shift;
        if (!(byte & 0x80))
            return true;
    }
    return false;
}

}  // namespace

bool ValidHookId(const std::string &id)
{
    if (id.empty() || id[0] == '.' || id[id.size() - 1] == '.' || EndsWith(id, "before") || EndsWith(id, "after"))
        return false;
    for (size_t i = 0; i < id.size(); i++)
    {
        char c = id[i];
        if (c == '.' ? id[i + 1] == '.' : !((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
            return false;
    }
    return true;
}

bool ParseManifest(const uint8_t *wasm, size_t len, Manifest &out, std::string &error)
{
    // walk the module's sections for custom sections named gta.manifest: exactly one may exist
    const uint8_t *end = wasm + len;
    const uint8_t *section = nullptr;
    uint32_t sectionLen = 0;
    int found = 0;
    if (len < 8 || memcmp(wasm, "\0asm\1\0\0\0", 8) != 0)
    {
        error = "not a WebAssembly module";
        return false;
    }
    const uint8_t *p = wasm + 8;
    while (p < end)
    {
        uint8_t id = *p++;
        uint32_t size;
        if (!Leb(p, end, size) || size > (size_t)(end - p))
        {
            error = "the module's sections are malformed";
            return false;
        }
        const uint8_t *body = p, *bodyEnd = p + size;
        p = bodyEnd;
        uint32_t nameLen;
        if (id != 0 || !Leb(body, bodyEnd, nameLen) || nameLen > (size_t)(bodyEnd - body))
            continue;
        if (nameLen == sizeof(kSectionName) - 1 && memcmp(body, kSectionName, nameLen) == 0)
        {
            found++;
            section = body + nameLen;
            sectionLen = (uint32_t)(bodyEnd - section);
        }
    }
    if (found != 1)
    {
        error = found ? "manifest: more than one gta.manifest section" : "manifest: no gta.manifest section";
        return false;
    }

    Reader r = {section, sectionLen, std::string()};
    Manifest m;
    uint32_t magic = r.U(4, "magic");
    uint32_t format = r.U(2, "format");
    if (r.error.empty() && magic != kMagic)
        r.error = "magic: not a gta.manifest section";
    else if (r.error.empty() && format < kManifestFormat)
        r.error = "format: " + std::to_string(format) + " is unknown";
    m.apiVersion = r.U(4, "api_version");
    m.id = r.Str(32, "id");
    m.name = r.Str(64, "name");
    m.version = r.Str(16, "version");
    m.permissions = r.U(4, "permissions");
    uint32_t replaces = r.U(2, "replaces");
    for (uint32_t i = 0; i < replaces && r.error.empty(); i++)
    {
        std::string hook = r.Str(0xffff, "replaces");
        uint8_t policy = (uint8_t)r.U(1, "replaces");
        m.replaces.push_back(std::make_pair(hook, policy));
    }
    uint32_t observes = r.U(2, "observes");
    for (uint32_t i = 0; i < observes && r.error.empty(); i++)
        m.observes.push_back(r.Str(0xffff, "observes"));

    if (r.error.empty())
    {
        std::vector<std::string> hooks;
        if (!ValidId(m.id))
            r.error = "id: \"" + m.id + "\" is not 1-32 characters [a-z0-9_-]";
        else if (m.name.empty() || !ValidUtf8(m.name))
            r.error = "name: empty or not UTF-8";
        else if (!ValidUtf8(m.version))
            r.error = "version: not UTF-8";
        else if (m.apiVersion == 0)
            r.error = "api_version: 0";
        else if (m.permissions & ~kKnownPermissions)
            r.error = "permissions: unknown bits";
        else if (format == kManifestFormat && r.left)
            r.error = std::to_string(r.left) + " bytes after the last field";
        for (size_t i = 0; i < m.replaces.size() && r.error.empty(); i++)
        {
            if (m.replaces[i].second != kPolicyOptional && m.replaces[i].second != kPolicyRequired)
                r.error = "replaces: " + m.replaces[i].first + ": policy is neither optional nor required";
            hooks.push_back(m.replaces[i].first);
        }
        hooks.insert(hooks.end(), m.observes.begin(), m.observes.end());
        for (size_t i = 0; i < hooks.size() && r.error.empty(); i++)
        {
            if (!ValidHookId(hooks[i]))
                r.error = "hook id \"" + hooks[i] + "\" is malformed";
            for (size_t k = 0; k < i && r.error.empty(); k++)
                if (hooks[k] == hooks[i])
                    r.error = "hook " + hooks[i] + " listed twice";
        }
    }
    if (!r.error.empty())
    {
        error = "manifest: " + r.error;
        return false;
    }
    out = m;
    return true;
}

}  // namespace gta_toolkit
