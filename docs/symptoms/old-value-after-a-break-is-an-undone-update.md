# Old value after a break is an undone update

Family: 4.5

**Symptom:** a loop accumulates (`total += size`), then breaks when the new total is too big; the code after the loop
reads the accumulator in the same register in both versions, but the original's break edge copies the *old* value
(`mov r5, r3` on the exit block, where r3 is the value before the add), and ours keeps the new one. Ours is a few bytes
shorter and the whole loop allocates differently, which looks like a register-allocation problem.

**Try:** an undo before the break, `if (total > limit && i > 0) { total -= size; break; }`: InstCombine folds
`(total + size) - size` back to `total`, so it leaves no code and no line, only the old value on that exit. Read every
exit edge's copies before blaming the allocator. `CStreaming::RequestModelStream` (8 bytes short for several sessions)
matched in size at once, and the unit's in-unit call encodings with it.
