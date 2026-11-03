# A positive version arm fixes an inlined reader's register rotation

Family: 4.2

**Symptom:** an inlined stream reader has the original size and the same instructions, but list
addresses and a loop counter rotate through different registers. Declaration-order and status-local
changes do not fix it. The read's original line columns place it one indentation level deeper than
the draft.

**Try:** perform the read inside `if (version >= base && version <= current)`, with an explicit
failure `else`, rather than rejecting the complementary range with an early return. In
`GeometryListStreamRead`, this fixes every byte of its caller RpClumpStreamRead. The original call,
assignment and ! columns are 49, 47 and 21; the early-return draft had 45, 43 and 17. The optimized
IR retains opposite range predicates/branch successors and another order of the inlined return phi's
null predecessors. That source distinction reaches register allocation even though the final range
check has the same instruction sequence. All 67 functions of baclump.o and the whole-library relink
then match without a workaround.
