# Pool size cached in an existing local

Family: 4.5

**Symptom:** A pool loop's exit test is `cmp rSize, rIndex; bne` in the original, with the size loaded once before
the loop (`ldr.w r9, [r5, #8]`), where ours reloads `GetSize()` at the latch and tests `blt`; the function is a few
bytes longer. The DWARF has the inlined `GetSize` on a line of its own before the `for`, and no local for it.

**Try:** Assign the size to a local declared earlier for another pool and loop on it:
`nPoolSize = ObjectPool.GetSize();` then `for (int ndx = 0; ndx < nPoolSize; ndx++)` (`CPlayerPed::HandleTapToTarget`'s
object and vehicle loops reuse the ped loop's `nPoolSize`, 4 bytes). The loop body calls functions in other units,
so only a local keeps the bound invariant, and an invariant bound lets the exit test become `!=`.
