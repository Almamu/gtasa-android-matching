# A loop latch keeps a `mov` that ours puts in a predecessor

Family: 4.9

**Symptom:** the original's loop latch ends with a copy into the header's register (`mov r1, r0`) shared by both
paths into it (the other path does `mov r0, r3` first), while ours copies into the header register in one
predecessor (`mov r1, r0; b latch`) and the latch has none: same instructions, a few bytes apart, other branch
layout. bameshop's `TriStripFollow` (590 against 596).

**Try:** it's RegisterCoalescer's block order: `compareMBBPriority` handles deeper loops first, then (with
`-join-splitedges`) copy-only blocks, then the blocks with more CFG edges, then block numbers. The original joined
the copy in the one-predecessor, one-successor block first (so the latch phi took the call's result register and the
header copy stayed); ours joined the latch (three edges) with the header first. Confirm with the debug compiler:
`-mllvm -join-splitedges` reproduces the original's layout (`TriStripFollow`: 596 bytes, idiff 0.99), and
`-mllvm -debug-only=regalloc` prints each block's name as the coalescer reaches it ("Considering merging ...").
The flag isn't a fix: look for the source shape that changes those blocks' edge counts or numbering (unsolved for
`TriStripFollow`).
