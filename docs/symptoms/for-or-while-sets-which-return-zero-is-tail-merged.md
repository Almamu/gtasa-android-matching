# A `for` or a `while` decides which early return's 0 is tail-merged

Family: 4.5

**Symptom:** a `bool` function with early `return false`s before a search loop (`return true` inside it) is the
original's size, but one early return's `movs r4, #0` sits after the test's branch in ours (or the test branches to
the loop exit's shared `movs r4, #0`), where the original sets it before the `cmp` and branches straight to the
`mov r0, r4` of the return. MachineCSE and MachineSink traces look the same on both sides of the difference.

**Try:** the loop as `int i = 0; while (i < N) { ...; i++; }` instead of a `for`; check the loop compare's column
against the keyword (`while(i<N)` puts the `<` 7 columns after it, a `for` puts it further). With the `for`,
`for.inc` and the loop exit's 0 come right before the return block, so the control-flow optimiser tail-merges every
early return's sunk 0 into that fall-through block; with the `while` the return-true cleanup precedes the return,
the 0 blocks aren't merged before placement, and HoistCommonCode lifts the 0 that both of a test's successors start
with above its compare. `CTaskComplexWanderStandard::LookForChatPartners` (`TaskGoTo.cpp`, #1230).
