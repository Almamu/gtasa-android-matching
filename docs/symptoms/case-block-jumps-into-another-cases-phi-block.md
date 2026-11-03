# A case block jumps into another case's phi block

Family: 4.1

**Symptom:** In the original, one case of a `tbb` switch only sets a constant (`vmov.f32 s2, s26`) and falls or
branches into another case's block. That block copies the value out (`vmov.f32 s0, s2`) before the shared code, and
the other case's constant is set before the `tbb`. So the IR had a phi in the second case's block: case A's block
branches to case B's block, and case B comes straight from the switch. Ours gives every case its own copies, sunk into
one block with four-way phis, and BranchFolder tail-merges them. Reordering the case labels doesn't change it.

**Try:** look for an inline accessor the cases call with different constant arguments: in `CBike::SetupSuspensionLines`
the cases read the wheel scale through `GetWheelScale(true)` / `GetWheelScale(false)`, not the members (the arm64
build's DWARF, `lib/arm64-v8a/libGTASA.so`, kept one inlined `GetWheelScale` with `bFrontWheel = 0` in the merged
case block; the armv7 one dropped it). The SimplifyCFG right after mem2reg runs before the inliner, so the cases
still hold calls, and it sinks only the cases whose calls are identical: cases 0 and 1 go to a `sw.epilog.sink.split`
block, the rest later (`-print-after-all -filter-print-funcs=...` shows the switch's successors change in that pass).
With the members read directly all four cases sink at once. The case order then sets which constant is set before
the `tbb` (there, source order 0, 1, 2, 3). Proving the target shape with IR surgery first helps: add the extra block
and its phi to the `-S -emit-llvm -Xclang -emit-llvm-uselists` output, drop the `uselistorder` lines it breaks, and
compile with `-x ir -Xclang -disable-llvm-optzns`. A nested `switch (i)` that sets the constant also gives the shape,
but check the location lists (`tools/dwcmp.py --loclists`): there it put a `0.25f` range in `fYOffset` the original
lacks. An `if (i == 0)` inside `case 0: case 1:` doesn't fold into the switch: InstCombine shrinks the compare of an
`int16` to `i16` and the diamond becomes a select.
