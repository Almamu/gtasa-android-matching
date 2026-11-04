# Three `||` terms after a load come out in the wrong order, the last one first

Family: 4.2

**Symptom:** in `if (A || B || C || D)`, where B's block loads something (so A stays a branch of its own), the
original tests B, C, D in source order. Ours tests D first (D, C, B). The line table fits `||`: the merged branch has
the `||` after B as its column, then a `0:<same column>` row. arm64 gives the same wrong order. In `CompareRequest`
(#1381), B and D both compare against `sorted + numberOfEntries`.

**Try:** this happens before code generation. SimplifyCFG's FoldBranchToCommonDest folds one block at a time, and
with BonusInstThreshold=1 a block that already holds an `or` can't fold again, so `||` always gives the left-nested
`or(or(B, C), D)`. Reassociate's LinearizeExprTree then takes the root's direct leaf first (LeafOrder `[D, B, C]`).
Its stable sort by rank keeps D before B when they tie, and they do when the operand ranked highest is the same value
(`(BB<<16)+3` for both, from the end GEP). Code generation emits `Ops[0], Ops[2], Ops[1]`. Only `B` as the root's
direct leaf, `A || (B | (C | D))`, gives the original's bytes, but then the branch takes the condition's first column
(a FAKEMATCH). Look for a source where B's compare ranks above D's. Moving D's block before C's in the frontend IR fixes
the order but not the layout (the merged block can't fold into B any more).

**Trace (2026-11-04):** the tie is structural: `getRank` is 1 + the highest operand rank, and only loads and calls
get position-based ranks (`BuildRankMap`), so two compares against the same GEP always tie; only a load placed after
the GEP's (one EarlyCSE can't merge) would break it. Trees that give `[B, D, C]`: `or(B, or(C, D))`,
`or(or(C, D), B)`, `or(or(B, D), C)`, `or(C, or(B, D))`; the `||` order A, B, D, C builds the third but changes the
layout (if-converted `cmp; cmpls`). `A || B | (C || D)` (one `|`) also matches both builds, with the same line-table
objection.
