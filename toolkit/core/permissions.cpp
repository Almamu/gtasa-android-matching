#include "permissions.h"

#include "../backend/backend.h"
#include "mod.h"

#include <algorithm>
#include <vector>

namespace gta_toolkit
{
namespace permissions
{

namespace
{

std::vector<std::string> g_network;  // the ids granted the network

}  // namespace

void Load(const std::string &modsDir)
{
    g_network.clear();
    std::vector<uint8_t> bytes;
    if (!backend::ReadFile((modsDir + "/permissions.cfg").c_str(), bytes, 64 * 1024))
        return;
    std::string text(bytes.begin(), bytes.end()), line;
    for (size_t i = 0; i <= text.size(); i++)
    {
        if (i < text.size() && text[i] != '\n')
        {
            line += text[i];
            continue;
        }
        // "<id> network", blank lines and # comments ignored
        size_t a = line.find_first_not_of(" \t\r");
        if (a != std::string::npos && line[a] != '#')
        {
            size_t b = line.find_first_of(" \t", a);
            std::string id = line.substr(a, b == std::string::npos ? std::string::npos : b - a);
            std::string rest = b == std::string::npos ? std::string() : line.substr(b);
            size_t c = rest.find_first_not_of(" \t\r"), d = rest.find_last_not_of(" \t\r");
            if (c != std::string::npos && rest.substr(c, d - c + 1) == "network")
                g_network.push_back(id);
        }
        line.clear();
    }
}

bool Network(const Mod &mod)
{
    return (mod.manifest.permissions & kPermissionNetwork) &&
           std::find(g_network.begin(), g_network.end(), mod.manifest.id) != g_network.end();
}

bool NetworkWaiting(const Mod &mod)
{
    return (mod.manifest.permissions & kPermissionNetwork) && !Network(mod);
}

}  // namespace permissions
}  // namespace gta_toolkit
