# Script parameters read into locals before an inline that stores a byte

Family: 4.3

**Symptom:** the original loads `ScriptParams[2]` (and `[3]`, as an `ldrd`) right after the pool lookup, before an
inlined `SetMission` (a byte store); ours reloads the `ScriptParams` address and the values after it, because the
byte store may alias them.

**Try:** assign the parameters to the function's locals before the inline (`fMinHeightAboveTerrain = *(float
*)&ScriptParams[2];` then `SetMission`, then the member stores from the locals). The load's line-table column is the
`*` of the assignment. Cases 1806, 1807 and 1828 of `ProcessCommands1800To1899` (`script10.cpp`).
