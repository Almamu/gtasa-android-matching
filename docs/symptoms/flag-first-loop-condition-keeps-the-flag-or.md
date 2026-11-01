# A found-flag loop keeps its `or` only with the flag tested first

Family: 4.5

**Symptom:** a search loop sets a bool when it finds something and stops on it. The original ORs the bit test into
the flag (`movne r0, #1; orrs r6, r0`) and tests it in the latch after the counter test (`cmp #1; blt`, decrement,
`lsls r6, #31; beq top`); ours has no `or`: the bit test leaves the loop directly (`cbnz` to the exit) and the
counter test is a `cmp #0`/`bgt` pair. The flag's DWARF location list is const 0, then const 1 from the bit test on.

**Try:** the flag first in the condition: `while (!bFound && iType >= 0)`, not `while (iType >= 0 && !bFound)`.
With the counter first, InstCombine turns the latch's condition into `or(bFound, iType < 1)` and branches on its
false edge, which GVN's `propagateEquality` splits into `bFound == false`: it replaces the header phi's backedge
value, the phi folds to false and the `or` goes. With the flag first, the latch is `and(iType > 0, xor(bFound,
true))` taken on true, and GVN (r300080) doesn't look through the `xor`, so the phi and the `or` stay. In
`CPedAcquaintanceScanner::FindClosestAcquaintance` (`PedIntelligence.cpp`), after ~20 other loop shapes.
