**Symptom:** both arms of an `if`/`else` (or the cases of a `switch`) end with the same call, and the original
repeats the call's set-up (the GOT load of `RwEngineInstance` for `RwFree`) in each arm, branching to a shared call
only at the machine level; ours sinks the call into one block after the `if` and is shorter. The original's line
table gives each copy its own line.

**Try:** write the call in each arm instead of once after the `if` (`RpWorldDestroy`'s
`_rwPluginRegistryDeInitObject`/`RwFree`, `WorldSectorDestroyRecurse`'s `RwFree(sector)` in each `switch` case,
`RWMBR/SDK/world/baworld.cpp`).
