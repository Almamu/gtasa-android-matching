#include "mod.h"

#include "net.h"

namespace gta_toolkit
{

const char *StateName(ModState state)
{
    switch (state)
    {
    case ModState::Found:
        return "found";
    case ModState::Refused:
        return "refused";
    case ModState::Loaded:
        return "loaded";
    case ModState::Running:
        return "running";
    case ModState::Disabled:
        return "disabled";
    }
    return "?";
}

bool Refuse(Mod &mod, const std::string &reason)
{
    if (mod.state != ModState::Found && mod.state != ModState::Loaded)
        return false;
    mod.state = ModState::Refused;
    mod.reason = reason;
    Log("%s: refused: %s", mod.Label().c_str(), reason.c_str());
    return true;
}

bool Disable(Mod &mod, const std::string &reason)
{
    if (mod.state != ModState::Loaded && mod.state != ModState::Running)
        return false;
    mod.state = ModState::Disabled;
    mod.reason = reason;
    mod.files.CloseAll();  // FR-032: everything a disabled mod had open is closed
    net::CloseAll(mod);
    Log("%s: disabled: %s", mod.Label().c_str(), reason.c_str());
    return true;
}

void Start(Mod &mod)
{
    if (mod.state == ModState::Loaded)
        mod.state = ModState::Running;
}

}  // namespace gta_toolkit
