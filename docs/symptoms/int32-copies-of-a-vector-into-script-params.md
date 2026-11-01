# A vector copied into an int array is an ldm/stm in the original, a vldr d16 and an ldr in ours

Family: 4.9

**Symptom:** the original copies a 12-byte CVector into `ScriptParams` with `ldm r2, {r0, r1, r2}; stm r5!, {...}`
(or a 16-byte `vld1`/`vst1` plus single words for a bounding box), ours with `vldr d16` + `ldr` + `vstr d16` + `str`
(a struct copy lowered with a double), and the stores' line rows sit at the `=` of `ScriptParams[N] = ...` (column 21
or 22 for a deref at function depth) rather than at a `*(CVector *)&ScriptParams[0] =` or `*(float *)&` spelling.

**Try:** copy through a CVector local and store each component as an int: `TempVec = <call or member>;`
then `ScriptParams[0] = *(Int32 *)&TempVec.x;` and so on (ProcessCommands2000To2099's cases 2020, 2058 and 2064, #99).
The float loads/stores become i32 (InstCombine, as they're only stored) and the load/store optimiser pairs them into
ldm/stm (SLP makes the 4-word vector of a bounding box). If the local has no DWARF location, it's SROA'd (a
function-scope `TempVec` here); if it has one, it's the copy in memory.
