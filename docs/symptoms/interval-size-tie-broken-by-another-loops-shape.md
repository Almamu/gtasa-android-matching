# Interval size tie broken by another loop's shape

Family: 4.9

**Symptom:** one of two similar loops in a function swaps the registers of its two induction variables (counter and
slot offset), while the other loop matches. In the greedy trace (`-debug-only=regalloc`) the swapped loop's offset and
the other loop's counter are queued with the same size, so the lower virtual register goes first and takes a register
before an eviction frees the one the original uses.

**Try:** look for a source shape difference in the *other* loop that adds instructions before coalescing (slot indexes
keep the gaps of coalesced copies, so interval sizes change while the final code doesn't). In
`CStreaming::RequestSpecialModel` the object loop's `if (pObj && pObj->GetModelIndex() == index && pObj->CanBeDeleted())`
was three nested ifs (lines 4962/4964/4966 at depths 4/5/6), as in the ped loop; that fixed the ped loop's registers.
