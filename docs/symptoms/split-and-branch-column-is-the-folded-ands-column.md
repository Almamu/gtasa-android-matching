# A split `and i1`'s first branch has the column of the `&&` it was folded at

Family: 4.2

**Symptom:** a test in an `&&` chain branches (often a `cbz`/`cbnz`) at a column that looks like a member's or a
call's column, not an `&&`'s, and the draft has the same tests in another order (or a missing `it` block: the
if-converter predicated the wrong block, so the function is a few bytes off). The last terms of the chain were folded
by SimplifyCFG into an `and i1` (a speculatable term: a bitfield test whose load GVN or EarlyCSE forwarded) and split
again by SelectionDAG into two branches: the first branch keeps the location of the folded `br`, the column of the `&&`
whose left operand ends with the block that branched; the second piece has no location of its own. Reassociate orders
the `and i1`'s operands by rank, so the earlier-loaded test comes first whatever the source order, and the split's
probabilities (66.7% for the second piece instead of 50%) decide which blocks the if-converter predicates.

**Try:** count the column as an `&&` before reading it as a member: in `CPhysical::AttachEntityToEntity` (both
overloads) the hanging test's `cbnz` at 5566:23 is the `&&` in `\t&& GetIsTypeObject() && !m_nPhysicalFlags.bHangingPhysics)`
(`GetIsTypeObject()` is 17 characters from column 5), not the `bHangingPhysics` member of
`\t&& !m_nPhysicalFlags.bHangingPhysics && GetIsTypeObject())`. Swapping the two terms matched both (the type test,
now last, is the split's second piece and its stores are predicated). IR surgery that only reorders the operands of
an existing `and i1` doesn't show it: put the terms' blocks in the source order and let the optimiser fold them.
