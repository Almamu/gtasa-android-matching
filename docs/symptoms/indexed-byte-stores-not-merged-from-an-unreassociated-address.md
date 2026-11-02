# Indexed byte stores not merged: the first store's address isn't reassociated yet

Family: 4.3

**Symptom:** a run of byte stores through `buf[len - 4]`, `buf[len - 3]`, ... (`len` a variable) comes out unmerged
and in another order (`strb` at -3, then -4, ...), where the original merges the first two into one `strh` and the
run follows the unchaining rule (`tools/storeruns.py`). Writing only the first store as pointer arithmetic
(`*(buf + len - 4) = 'P';`) matches, but puts the base `add` on that statement's line where the original has it on
the `buf[len]` statement's (`FxManager_c::LoadFxProject`, #372, still open).

**Try:** Why (LLVM 5's DAGCombiner, traced with `tools/cc-debug.sh -mllvm -debug-only=dagcombine`): an indexed store's
address starts as `(add FrameIndex, (add len, -4))`, and the pointer form's as `(add (add FrameIndex, len), -4)`.
`isAlias` (through `FindBaseOffset`) only sees a base and offset in an `add` with a constant right operand, so until
the first form is reassociated the two stores look like they may alias, and `findBetterNeighborChains` leaves the
second chained to the first: they never share a chain, so `MergeConsecutiveStores` can't merge them. The combiner
visits the last-created nodes first, so the earliest store's address is reassociated last. Moving the `buf[len]`
address earlier in the IR doesn't help, nor does putting the stores in a block of their own; making the first store's
IR address `gep(gep(buf, len), -4)` does (IR surgery). The source
shape that gives that with the base on the later line is still unknown.
