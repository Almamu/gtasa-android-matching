# A branch past a store puts the store inside the if

Family: 4.2

**Symptom:** same size, same instructions, a register spilled in ours that the original keeps (or borrows and
rematerialises). The disassemblies look aligned, but one early branch targets the instruction *after* a store in the
original (`blt +0xda`, past `str.w fp, [sb, r4, lsl #2]`) and the store itself in ours.

**Try:** compare branch targets, not just mnemonics: the store is inside the `if`. In
`CStreaming::RemoveCurrentZonesModels`, `ms_pedsLoaded[i] = -1;` belongs inside `if (ms_pedsLoaded[i] >= 0)` (its
column, 21, is one tab deeper than the loop body's statements). A logic fix: slots already negative aren't rewritten.
