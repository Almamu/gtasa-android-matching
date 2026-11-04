# A memset that isn't a tail call is a counter loop

Family: 4.5

**Symptom:** on arm64 the function's last statement is a `memset` (a buffer cleared in the last iteration of an
unrolled loop, or after an `if`), and the original calls it with `bl` and then runs its epilogue, where ours
restores the registers first and tail-calls it (`ldp ...; b memset`), 8 bytes shorter. The DWARF lists counter locals
ours doesn't have (`Counter`, `Counter2`), and the memset's line is a store's column (`= 0`), not a call's.

**Try:** clear the buffer element by element in a counter loop (`for (Counter2 = 0; Counter2 < 128; Counter2++)
m_BigMessage[Counter][Counter2] = 0;`): LoopIdiomRecognize turns the loop into the memset but doesn't mark the call
`tail`, so it isn't a tail call. Use the DWARF's counters, declared where it says. `CHud::GetRidOfAllHudMessages`
(hud.cpp) matched on arm64 that way, armv7 unchanged.
