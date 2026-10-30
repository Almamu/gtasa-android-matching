# The DWARF's order of a function's locals shows where they get their first value

Family: 4.11

**Symptom:** the function compiles to the right size but registers, spills or a few instruction pairs differ, and
the statement order looks right. Compare the order the DWARF lists the function-level locals in (ours from
`llvm-dwarfdump --show-children our.o`, the original's from the binary): LLVM emits a scope's variables in the order
of their first `DBG_VALUE` in the final code, so a local listed earlier in the original than in ours gets its first
value earlier (an initialiser at the declaration, or an assignment split off an expression). Variables whose first
values land at the same address come out in reverse source order.

**Try:** move the initialisations until the listing matches. In `CWorldScan::ScanWorld` it showed three things:
`int32 tempLeftValue = 9999, tempRightValue = -9999;` initialised at the declaration (listed before `highestY`),
`leftValue = HullPoints[left].x; ... leftValue += difference * leftDelta;` (listed right after `nextLeft`, from the
walk loop's load; the line table's `+=` column confirmed it), and `count` as a `const_value` (see
`loop-test-count-first-with-bitwise-and.md`). With the listing identical the function matched.
