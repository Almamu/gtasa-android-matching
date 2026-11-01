# A bool's phi web truncated in every failing test's block instead of one join block

Family: 4.8

**Symptom:** a bool flag set in several nested ifs (`bFreeDoor = true;`) is normalised again and again (`cmp rX, #0;
it ne; movne rY, #1` before each of several branches, extra `mov`s between callee-saved registers) where the original
normalises it once (`cmp r5, #0; it ne; movne r5, #1` in a block of its own) and keeps it in one register; the
function is larger and its register assignment shifts. In the IR (`-print-after-all`) the first merge's phi is still
`phi i8` and the later ones are `phi i1` (`%bFreeDoor.1.off0`) fed by `%extract.t = icmp ne i8 %bFreeDoor.0, 0` in
each predecessor.

**Why:** an `i8` phi is an illegal integer type on ARM (`n32`), so InstCombine's `SliceUpIllegalIntegerPHI` rewrites
the phi web to `i1`, starting from the first phi it visits (the first InstCombine's depth-first walk pops a branch's
*false* successor first) and following only phi *users*; the web's earlier phis stay `i8` and each incoming edge from
them gets a trunc (`extract.t`) in its incoming block. When the edges come straight from the failing tests of nested
ifs, every test's block computes the trunc before its branch. In `CCarEnterExit::GetNearestCarPassengerDoor` (#171)
the original slices from the same phi (corrected 2026-10-31: the first note here said the original's web started at
the earlier phi; its single `movne` at 0x507768 says it didn't), but its three failing edges reach the later phi
through one block that holds the one trunc and the door's 999.0 defaults. IR surgery that joins the three edges in a
block that survives the first SimplifyCFG (a store to a promoted local in it) gave 1092 -> 1012 bytes against 1008;
`int bFreeDoor` (diagnostic only, the DWARF said bool) gave 1020.

**Try:** a source shape whose failing paths share a non-empty block before SROA: an `if (A && B && C) {...} else
{...}` whose else only stores to locals that SROA promotes gives it (1012 there), but check the line table: that
door's tests are on three lines two apart, like the nested ifs around them. Check with `-debug-only=instcombine`
(`SLICING UP PHI`, `IC: ADD: %extract.t`) and the final IR: one `extract.t` in a block of its own is the target.
Unsolved for GetNearestCarPassengerDoor (#171).
