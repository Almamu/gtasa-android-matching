# A branch's sense set by the tail merge after block placement

Family: 4.2

**Symptom:** arm64: one test reads `b.ls exit; b rest` where the original has `b.hi rest; b exit` (same blocks, same
layout, neither target next), both successors 50/50 at instruction selection, and the exit is a `return NULL` copy
(`mov x24, xzr`) that ten tests share.

**Why:** machine block placement first puts the test's own copy of the exit after it (`b.hi rest`, falling through),
then runs the branch folder: the tail merge keeps the copy that falls into the return block and turns the others into
branches, which go; in its next round `rest`, a join with two predecessors, has the test re-read as one of them and
FixTail writes `b.ls exit; b rest` because the exit isn't the next block any more. Which copy precedes the return
block (by frequency in the first layout) decides it; `-debug-only=block-placement,branchfolding` on an AArch64 debug
clang shows each step.

**Try:** IR block order (the -O2 output with `-Xclang -disable-llvm-passes`): in `p2define.cpp`'s
`RxPipelineInsertDebugNode` moving any of 16 blocks to the end of the function gives the original's bytes; the source
shape for it is still open.
