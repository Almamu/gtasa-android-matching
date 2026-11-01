# A test with no line of its own: an `and` that CodeGenPrepare split back

Family: 4.2

**Symptom:** the original tests `x <= 0` with the fallthrough into the second test (`bgt.w skip`, then
`vmov s2, #1.0; ...; vcmpe; bge`), where ours falls through into the skip block (`ble.w test`, `ldr; b`). The second
test's block starts with a line-0 row (`0:88`), and its compare has no row of its own (it shares the inlined
getter's). Ours has a row for it.

**Cause:** InstCombine turns a single-use `br (fcmp ole)` into `br (fcmp ugt)` with the successors swapped, and a
50/50 tie in MachineBlockPlacement keeps the first successor as the fallthrough. A branch on an `and` of the two tests
isn't inverted. CodeGenPrepare's `splitBranchCondition` splits it back into two branches in the order
[second test, skip], and gives the new branch no line (the line-0 row).

**Try:** look for an `and`/`or` of the two tests in the original's IR. `(x <= 0.0f & y < 1.0f)` reproduces it (and
matched `CPlayerPed::SetRealMoveAnim`), but the original's first branch kept the `&&`'s column, so the `&` is a
FAKEMATCH there (#1042). The original's `and` probably came from SimplifyCFG's FoldBranchToCommonDest on an `&&`, which
needs the second test's load to be speculatable. To check a branch-order theory quickly, swap the successors (and the
predicate) in the optimised IR and compile it with `-Xclang -disable-llvm-passes`.
