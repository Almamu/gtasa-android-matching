# A loop's copy left in a one-predecessor block instead of the latch: the coalescer's block priority

Family: 4.9

**Symptom:** Same instructions, but on one path into a loop latch ours has an extra block (`mov r1, r0; b latch`). The
original branches straight to the latch and does the copy there (`mov r1, r0` at the end of the shared tail, before
the loop body). The header phi's register is the same on both sides. Phi orders, branch weights and block moves in the
optimised IR don't change it. Seen in `TriStripFollow` (#1068): the not-last path into the shared "append v3" latch.

**Mechanism:** after PHI elimination each phi input is a COPY at the end of its predecessor: `latchphi = COPY new` in
the path's block, `headerphi = COPY latchphi` at the end of the latch. `RegisterCoalescer::joinAllIntervals` visits
blocks in `compareMBBPriority` order: deeper loops first, then more `pred_size() + succ_size()`, then the lower block
number. The first copy joined wins. If the latch (2 predecessors + 1 successor = 3) comes first, its copy joins the
latch phi into the header phi. The path's copy then interferes (the old value is still live on another path) and stays
in the path's block. If the path's block has two predecessors (3, a tie, and a lower number), its copy joins first,
and the latch's copy is the one left (the original's shape). Early tail duplication can't give the path block a
second predecessor: a `cmp; bcc; b` test is 3 instructions against `TailDuplicateSize` 2. So the extra predecessor
has to be in the IR.

**Try:** find what gives the path's block two predecessors in the IR. In #1068 it was one test per arm of an
`if (attempt <= 3) x = A; else x = B;` followed by `if (x)`. Written that way, the first module-level SimplifyCFG sinks
both arms' compares into one merge block (`SinkThenElseCodeToEnd`, `.sink` phis in `-print-after-all`). It does this
once `FoldCondBranchOnPHI` has threaded the constant edges away, since two conditional predecessors stop the sinking.
Written as the condition of the `if` itself (`if (c ? A : B)`), clang's `EmitBranchOnBoolExpr` branches from each arm
straight to the `then`/`else` blocks, so nothing is sunk. Splitting the sunk test in the optimised IR checks it in
seconds. Check the result against the line table: the original's columns may still say the arms were assignments.
