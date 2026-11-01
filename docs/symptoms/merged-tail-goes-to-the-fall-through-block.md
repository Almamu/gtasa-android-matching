# A shared store tail lands in the block that falls through, so its constant block isn't tail-duplicated

Family: 4.2

**Symptom:** two paths store different constants to the same field and continue to the same block (`movs r0, #1;
strh r0, [r6, #0xe]` and `movs r0, #2; strh ...`). The original duplicates one `movs r0, #2; b` into several
predecessors; ours keeps a single `movs r0, #2` that falls through into the shared `strh`.

**Why:** the post-RA Control Flow Optimizer tail-merges the two `strh`s and keeps the common tail in the block that
falls through to the successor (`PredBB`, BranchFolding.cpp `CreateCommonTailOnlyBlock`); that block then falls
through into the tail, and neither the post-RA tail duplicator (skips blocks that can fall through) nor MBP's
layout tail duplication (skips single-successor blocks) copies it. When the constant's block isn't the successor's
layout predecessor in IR order, the tail goes elsewhere and the `movs; b` block is duplicated.

**Check:** IR surgery: move the constant's block after the successor in the optimised IR (`-S -emit-llvm
-Xclang -emit-llvm-uselists`, edit, compile with `-Xclang -disable-llvm-passes`). In
`CPedStuckChecker::TestPedStuck` (`PedIntelligence.cpp`) moving `m_nStuck = 2`'s block after the `m_nStuck == 0`
test's block matches the whole function; the source shape that gives that order wasn't found (unconfirmed).
