# A store at the end of two cases that the original shares

Family: 4.3

**Symptom:** two cases (or if/else branches) end with the same kind of code (an indexed store, then counter
increments) and the original merges the last store into the shared tail (`strh rX, [base, idx, lsl #1]` after a
phi of `idx + C1` / `idx + C2`), while ours keeps a copy in each case and the tail only does the increments. The
register allocation around the loop changes with it (values kept in registers vs spilled), so the function looks
like a register-allocation miss, a few bytes short or long.

**Try:** the order of the statements that end each case. SimplifyCFG sinks common instructions from the case ends
into the shared tail, walking back in lockstep, and stops at the first instruction that would need two phis. In
`CBrightLights::Render` (specialfx.cpp) `TempBufferVerticesStored += 6; TempBufferIndicesStored += 12;` let the first
SimplifyCFG hoist the `TempBufferVerticesStored` load into the index loop's header (the loop body starts with the
same load), so the `+= 6` add stopped the sinking; `TempBufferIndicesStored += 12;` first sinks both increments
whole, and after the index loop is unrolled its last store sinks too. Look at the IR after the first
`Simplify the CFG` (`-mllvm -print-after-all`) to see what each case ends with.
