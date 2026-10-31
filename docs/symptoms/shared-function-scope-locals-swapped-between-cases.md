# Two function-scope locals swapped in some cases of a command handler

Family: 4.11

**Symptom:** a big `switch` (a script command handler with `CVector TempVec, CentreVec;` at function scope) is the
right size, and one case stores a vector's components in another order or to another stack slot. `tools/dwcmp.py
... --frame` shows the two locals' stack slots disagreeing: the original has `TempVec` at one offset and
`CentreVec` with no location at all, ours the other way round. A local with no location in the DWARF never needed a
stack slot, so every case that takes its address (a `const CVector &` argument) or stores it whole uses the other
one.

**Try:** find the cases that use the local on the stack in the original (the `add rN, sp, #off` before a call, the
`strd`/`stm` into its slot) and check their columns: `ProcessCommands2300To2399`'s case 2332 is
`TempVec = CVector(NewX, NewY, NewZ)` ('=' at column 12, NewZ at 32 at three tabs), not `CentreVec`, and case 2361
writes the rotation into `TempVec` and the position into `CentreVec`. After the swap ours also gave `CentreVec` no
location; the order of the two stack slots was still open (#98).
