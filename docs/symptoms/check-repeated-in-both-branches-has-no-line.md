# Instructions with no source line after the two branches of an if

Family: 4.11

**Symptom:** the tail of a function (a test and the return) has no line in the line table (`tools/lines.py` shows it
under the previous line, `tools/anno.py -l` prints no marker), and both branches of an `if`/`else` jump into it.
Writing the statement once after the `if` gives different register use, or puts it in the wrong place.

**Try:** the same statements at the end of each branch: codegen merges identical tails and drops their line. In
`CWaterLevel::TestTriangleToGetWaterLevel` the depth test and `return *pWaterZ + 20.0f >= z;` are repeated after
each branch's `if (pBigWaves) { ... }`; written once after the `if`/`else`, the function was 12 bytes shorter.

Also seen in `babinwor.cpp`'s `PlaneSectorStreamRead` (RenderWare): the `if (!planeSector->leftSubTree) return NULL;`
check after each subtree's `if`/`else` is line 0 in the original, so it's in both branches. Written once after the
`if`/`else`, the last one became a `select` (which clang lowers with the call's result as the zero), `planeSector`
lost the return value's register and the error paths tail-merged differently (4 bytes longer).

And `RwResourcesFreeResEntry` (#487): the line table has `RwFree(entry)` on two lines (233 in the `if
(entry->link.next)` block, 246 after it) and the shared `ldr; mov; blx` at line 0, so the call was written in both
branches. Not every merge leaves line 0: a call sunk by SimplifyCFG into the join keeps one copy's line (in
`CTaskComplexUseEntryExit::CreateNextSubTask`, #724, the two `UseEntryExit(pPed)` calls give one inlined copy at the
second call's line), so a single line there doesn't rule out a duplicate.

`CBmx::ProcessDrivingAnims` (#186): the closing `m_fPedalAngleL/R = -m_fCrankAngle` has only its load at a line (720),
the negation and both stores at line 0: the two statements end each branch of `if (pAnimHop) ... else ...`; written
once after it (or chained), the negation was scheduled after the address add.
