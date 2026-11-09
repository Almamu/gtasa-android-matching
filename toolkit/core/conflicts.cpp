#include "conflicts.h"

#include "hooks.h"

#include <string>

namespace gta_toolkit
{

void ResolveConflicts(const std::vector<Mod *> &mods)
{
    for (int hook = 0; hook < Hook_count; hook++)
    {
        if (kHookKinds[hook] != HookKind_replaceable)
            continue;
        std::vector<Mod *> claims;
        std::vector<uint8_t> policies;
        for (size_t i = 0; i < mods.size(); i++)
        {
            if (mods[i]->state != ModState::Loaded)
                continue;
            const Manifest &m = mods[i]->manifest;
            for (size_t k = 0; k < m.replaces.size(); k++)
                if (m.replaces[k].first == kHookNames[hook])
                {
                    claims.push_back(mods[i]);
                    policies.push_back(m.replaces[k].second);
                }
        }
        if (claims.size() < 2)
            continue;
        Mod *winner = claims[0];
        std::string others;
        for (size_t i = 1; i < claims.size(); i++)
        {
            Mod &loser = *claims[i];
            bool required = policies[i] == kPolicyRequired;
            others += (others.empty() ? "" : ", ") + loser.Label() + (required ? " (refused)" : " (loads without it)");
            if (required)
                Refuse(loser, "replaces " + std::string(kHookNames[hook]) + " (required), which " + winner->Label() +
                                  " holds");
            else
                loser.lostHooks.push_back(kHookNames[hook]);
        }
        Log("conflict on %s: %s holds it; %s", kHookNames[hook], winner->Label().c_str(), others.c_str());
    }
}

}  // namespace gta_toolkit
