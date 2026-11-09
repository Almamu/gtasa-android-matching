// The player's permissions (FR-029, FR-030; research R10): mods/permissions.cfg in the mods folder, one grant a line,
// "<mod id> network". A mod gets the network only when its manifest asks for it and the player granted it.
#pragma once

#include <string>

namespace gta_toolkit
{

struct Mod;

namespace permissions
{

// Reads the mods folder's permissions.cfg (none: nothing granted).
void Load(const std::string &modsDir);

// Whether mod may use the network.
bool Network(const Mod &mod);

// Whether mod asks for the network and the player hasn't granted it: the toolkit then shows a notice.
bool NetworkWaiting(const Mod &mod);

}  // namespace permissions
}  // namespace gta_toolkit
