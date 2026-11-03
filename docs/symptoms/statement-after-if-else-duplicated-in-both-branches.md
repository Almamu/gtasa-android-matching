# Statement after an if/else duplicated in both branches

Family: 4.9

**Symptom:** Same size, every instruction aligns, but two values swap registers through the whole function (the
result pointer and a pointer local swap r4/r5) and the vectors that reach a shared tail put y and z in each other's
registers. In the original the shared tail's call and copies have no line-table row of their own (or a line-0 row),
while one inlined call in it keeps a line right after one branch's last statement.

**Try:** Write the shared statement at the end of each branch instead of once after the if/else. The copies are
merged later (sunk or tail-merged), and merging two different lines drops the location: no row, or line 0 at the
block's start; an inlined call from the same header line keeps its location (the first copy's). The duplicate
changes the IR the register allocator sees (two calls and their phis until the merge). `CCarEnterExit::
GetPositionToOpenCarDoor` (TaskCarUtils.cpp) matched with `vecPositionToRunAnim = vehicle.GetMatrix() *
vecPositionToRunAnim;` in both the windscreen branch and its else: the inlined GetMatrix is at line 859, right after
the else's 858 sum, and the `operator*` call after it has no row.
