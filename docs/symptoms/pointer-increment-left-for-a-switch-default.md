# A lone `add rX, rX, #4` after a loop, with its own source line, feeding a switch

Family: 4.1

**Symptom:** after an inner loop, the original has one `add sl, sl, #4` on a line of its own (in the middle of the
function, far from its neighbours) and then a `cmp; bls` into a `tbb` switch whose cases all reload the same
register; the default edge (`bhi`) uses the incremented value. Ours has no add, and the switch's register and spill
slots differ.

**Try:** a `pList++;` after the inner loop (the line and column give its place: `\t\tpList++;` puts `++` at column
8). The switch that picks the list overwrites it on every reachable path, so its only trace is the default edge,
which LLVM can't prove unreachable for a `while (count--)` counter. `CPhysical::ProcessShiftSectorList` (line 5112);
its sibling `ProcessCollisionSectorList` has no increment: its default edge loads through NULL (`movs r0, #0`).
