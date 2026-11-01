# A bool's phi web sliced from a later merge leaves cmp/movne normalisations

Family: 4.8

**Symptom:** a bool flag set in several nested ifs (`bFreeDoor = true;`) is normalised again and again (`cmp rX, #0;
it ne; movne rY, #1`, extra `mov`s between callee-saved registers) where the original keeps it in one register as
plain `movs r5, #0` / `#1`; the function is larger and its register assignment shifts. In the IR (`-print-after-all`)
the first merge's phi is still `phi i8` and the later ones are `phi i1` (`%bFreeDoor.1.off0`) fed by
`%extract.t = icmp ne i8 %bFreeDoor.0, 0` in the predecessors.

**Why:** an `i8` phi is an illegal integer type on ARM (`n32`), so InstCombine's `SliceUpIllegalIntegerPHI` rewrites
the phi web to `i1`, but it starts from the first phi it visits and follows only phi *users*: the web's earlier phis
(incoming values) stay `i8` and are read through `extract.t`. The visit order is the first InstCombine's depth-first
walk of the CFG, which pops a branch's *false* successor first; in `CCarEnterExit::GetNearestCarPassengerDoor` it
reaches the merge after `if (bike || tandem) {...} else {...}` through the else before the tandem path's own merge
(`cc-debug.sh ... -mllvm -debug-only=instcombine`, grep `SLICING UP PHI`). Declaring the flag `int` (diagnostic
only, the DWARF said bool) gave the original's registers, 1092 -> 1020 bytes against 1008.

**Try:** find the source shape that makes the DFS reach the first merge first, or that leaves fewer phis in the web
(the order and nesting of the ifs that set the flag, an early `return`, which branch is the then); check with the
`SLICING UP PHI` line: the original's web starts at the first phi. Unsolved for GetNearestCarPassengerDoor (#171).
