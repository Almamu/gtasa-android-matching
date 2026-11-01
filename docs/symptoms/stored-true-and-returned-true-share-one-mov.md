# Stored true and returned true share one mov

Family: 4.1

**Symptom:** a `bool` function's case stores `true` through a pointer and returns `true`; the original materialises
the 1 twice (`movne r0, #1; strbne r0, [r2]; movne r0, #1; bxne lr`, then `movs r0, #1; bx lr` for the pointer's
NULL path), ours once (`movne r0, #1; strbne r0, [r2]; bxne lr`), 2 bytes short. With `*p = true; return true;` in
the case, the stored and returned 1 are one DAG constant. With `if (p) *p = true; break;` the store block branches to
the `return true` after the switch, and the second `mov` only comes when the post-RA tail duplicator copies that
`movs r0, #1; bx lr` block into the store block, which it won't do for a fall-through predecessor
(`TailDuplicator.cpp`: "Don't duplicate into a fall-through predecessor"): the case order decides whether the store
block sits right before the return block.

**Try:** `CPhysical::CanPhysicalBeDamaged` (Physical.cpp) matched with `if (pBeingShotAt) *pBeingShotAt = true;
break;` in each case (the original's store block is line 0, merged from three cases; the `bxne` has the closing
brace's line) and the flamethrower case moved where the line table has it (6060, between the bullets and the
explosions). Read the case order from each case's first line in `tools/lines.py`, and the shared return from the
`ret`'s line (the closing brace).
