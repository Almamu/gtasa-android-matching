**Symptom:** a call whose size argument depends on a condition: the original sets the call's other arguments in each
arm (a `movw r1, #0xffff; str r1, [sp]` before each branch to the call) and merges only the call itself, where ours
keeps the constant in a callee-saved register and makes one call; the function is 4 bytes longer.

**Try:** write the whole call in each arm instead of a `?:` argument or a size local (`ClumpAtomicStreamWrite`:
`if (!numGeoms) { if (!RwStreamWriteChunkHeader(..., RpAtomicStreamGetSize(atomic))) ... } else { ... }`). The arm
order matters too; there the `!` test came first.
