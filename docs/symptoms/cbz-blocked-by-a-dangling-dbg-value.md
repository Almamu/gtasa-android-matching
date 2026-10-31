# `cmp #0; beq` from a dbg.value left dangling in the block instruction selection visited before

Family: 4.11

**Symptom:** a null test is `cmp rN, #0; beq` in the original and `cbz` in ours, the code is otherwise identical, and
no variable of the original's DWARF has a location starting at the branch. Moving `dbg.value`s around inside the
test's own block never helps (they are emitted before the compare).

**Try:** look for an inlined call that leaves no code, taking an argument the test block uses, in the block that
instruction selection visits just before the test (reverse post-order: a switch's cases in reverse case-list order).
LLVM 5's SelectionDAG never records arguments and values from other blocks in its node map, so a `dbg.value` of such
a value dangles until the next block that reads the value; that block emits it with the old block's (large) order,
after all of its own instructions, i.e. between the compare and the branch, where it stops the constant-island pass
from forming `cbz`. The inline's scope has no code, so the DWARF shows nothing of it. In
`CTaskComplexSeekEntity<T>::CreateNextSubTask` (`src/Code/Task/TaskSeekEntity.h`) the TIRED case ends with
`pNextSubTask = CreateSubTask(CTaskTypes::TASK_FINISHED, pPed);` (NULL, inlined away), and two empty case labels
before it put STAND_STILL ahead of TIRED in the case list (4.1's removeCase), so TIRED's dangling `pPed` reaches the
STAND_STILL test; in `ControlSubTask` the `m_pEntity == NULL` branch's `CreateSubTask(TASK_FINISHED, pPed)` does the
same for the final `m_pEntity` test. The DWARF confirmed the shape: the NULL ranges of `pNextSubTask` (TIRED block)
and of the STAND_STILL inline's `pSubTask` (LEAVE_CAR block) follow which block resolves each dangling NULL. To check
a hypothesis, add the `dbg.value` to the optimised IR (`-S -emit-llvm`, compile with `-Xclang -disable-llvm-passes`)
at the end of the block before the test, or reorder the switch's cases there.

**Before looking for a dbg.value, read the line table.** A sweep of every `wip/` draft for this pattern (ours `cbz`
facing the original's `cmp #0; b<cond>`, 2026-10-31) found 28 functions; in the two it could fix, the cause was the
draft's shape, not a debug value. `CTaskComplexDieInCar::ControlSubTask` tested the timer with an extra
`m_pauseTimer.IsSet() &&` where the original's `IsOutOfTime` inline (`TaskTimer.h:53`) starts with that same test,
inside its own `if` at line 634; `CTaskComplexUseSequence::CreateNextSubTask`'s `cbnz` came from the inlined
`CTaskComplexSequence::CreateNextSubTask`, whose plain mode the line table puts first (`if (m_iRepeatMode == 0)`) and
whose clones sit at two depths. Such a test only comes out as `cmp`/`b` when its block or its neighbours differ (an
if-converted `itt`, another branch target), so `tools/lines.py --cols` on both sides decides which case it is.
