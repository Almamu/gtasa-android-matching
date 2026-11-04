# A dead read before a call orders its argument loads

Family: 4.4

**Symptom:** a call's two member arguments are loaded the other way round (`ldrh` of the first argument before the
`ldrsh` of the second in the original, ours the other way), on armv7 and arm64 alike, and swapping the two `load`s
in the optimised IR is the whole difference: the original's IR reads the second argument first. A local holding the
second argument fixes it, but the DWARF lists no such local (at -O2 every function-scope local is listed).
`CAEVehicleAudioEntity::ProcessPlayerBicycle` and `ProcessPlayerVehicleEngine`, `IsSoundBankLoaded(m_DummyEngineBank,
m_DummySlot)` (#731).

**Try:** a dead read of the second argument just before the call, `(void)(m_DummySlot != -1);`: EarlyCSE meets the
load first, while its compare still uses it, makes the call's load reuse it, and then deletes the dead compare. Both
builds' code and the DWARF match; the load takes the call's row (it's folded into the call's `sextload`), so the line
table can't show the dead statement. A dead read that only feeds a local or an empty `if` doesn't work: SROA and the
first SimplifyCFG delete it before EarlyCSE runs. What the original's read was (an assertion that still evaluates its
condition?) stays open, so it's still marked FAKEMATCH.
