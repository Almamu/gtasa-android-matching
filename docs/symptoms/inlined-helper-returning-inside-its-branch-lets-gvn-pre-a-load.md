# An inlined helper's return inside its hit branch lets GVN PRE a later load

Family: 4.4

**Symptom:** a function calls an inline helper with a cached path (`if (bDone) return cached;`) twice, each result
fed to an inline that loads a global (`CTrainNode::GetLightingFromCollision` then `CColTriangle::CalculateLighting`,
which loads `CCustomBuildingDNPipeline::m_fDNBalanceParam`). The original reloads the global for the second copy in
a block of its own at line 0, which only the helper's computed paths reach; its cached path jumps past the reload
and reuses the first copy's value (and the first copy's load is scheduled later, after its divisions). Ours reloads
it on every path, with its own line, and the DWARF lists an extra `cbrGetDayNightBalanceParam` inlined there
(`tools/dwcmp.py`).

**Try:** the helper's shape: return from inside the hit branch (`if (ReturnValue) { lighting = ...; bDone = true;
return lighting; } return 72;`) instead of setting a result variable in both branches and returning it once. The
optimized helper then keeps two returns, so its inlined copy has a block joining the hit and miss paths before the
final join; GVN's load PRE needs exactly one predecessor where the value isn't available, and that block is it
(`CTrain::ProcessControl`, which then matched; the out-of-line helper is the same either way).
