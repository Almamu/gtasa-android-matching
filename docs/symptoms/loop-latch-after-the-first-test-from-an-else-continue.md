# The loop's latch right after its first test: an `else continue;` on the inner `if`

Family: 4.5

**Symptom:** a list walk (`while (pNode) { p = pNode->GetPtr(); pNode = pNode->GetNextPtr(); if (scan code) {
SetScanCode; if (a && b && !(c && d)) { ... } } }`) where the original places the latch (`cmp r5, #0; bne top; b exit`)
right after the first test block, so the scan-code and flag tests are if-converted (`itttt ne` ... `bne body`) and
the body's last test jumps back with `beq latch; b return`; ours puts the latch at the bottom (`beq latch` after the
first compare, `cbnz r0, return` at the end) and is 4 bytes shorter. The IR is the same but for the order of its
blocks: LoopSimplify puts the loop's unique backedge block after the header's *oldest* in-loop predecessor
(`; preds =` lists them newest first), here the `&&` chain's false edge in the original and the last test's in ours.

**Try:** an `else continue;` on the inner `if` whose false edge must come first. The `continue` leaves the scope of
the loop body's local (`pEntity`, whose lifetime end is a cleanup), so it goes through the cleanup's dispatch block;
jump threading then gives the header its edges in an order where that `if`'s false edge is the oldest. It leaves no
code and no row. `CWorld::TestSphereAgainstSectorList` (#639; the original has lines its closing braces don't need
after the block). Same mechanism as `bool-call-cmp1-from-the-loop-backedge-block-placement.md`; an `else continue` on
the outer `if`, or a `continue;` at the end of the inner block, doesn't do it.
