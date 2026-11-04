# arm64 spill slots in another order: a hoisted address's use sits in a block with the wrong frequency

Family: 4.9

**Symptom:** every instruction of a large function aligns on arm64, but four callee-saved registers are rotated and
three spill slots of hoisted addresses are swapped; armv7 matches. Machine code, block order and the IR's instruction
order all agree, and `if (size == 0x2c || size == 0x28)` compiles to the same `orr w9, w8, #4; cmp w9, #0x2c`.

**Why:** the slots are spill weights. StackSlotColoring sorts the slots by weight, so the slot order reads off the use
blocks' frequencies, and the eviction order in greedy (`-debug-only=regalloc`) follows the same weights. A literal
`size == 0x2c || size == 0x28` ends up as `(size | 4) == 0x2c`, one branch. With a 64-bit `sizeof` on both sides (one
side isn't enough) the final IR is a `switch` with two cases on one block instead, which should give that block more
of the edge weight (2/3 against 1/2, from BPI's rules, not measured) and SelectionDAG lowers it to the same
`orr`/`cmp`. Same instructions, different frequency. armv7's `sizeof` is 32 bits, and both spellings match there.

**Try:** order the spill slots by which value is reloaded and compare with the frequencies of the reload blocks; a
block heavier in the original than ours points at its branch. Then write the sizes as `sizeof` (`size_t`) rather
than literals. `RpGeometry2dEffectStreamRead`: `effectFileSize == sizeof(CEntryExitAttr) || effectFileSize ==
sizeof(CEntryExitAttr) - 4` (the column of the `||` fits the `sizeof`; the second operand's spelling is
**unconfirmed**, only its 64-bit type shows).
