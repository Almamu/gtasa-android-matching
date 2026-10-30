# Identical case bodies keep separate compares

Family: 4.1

**Symptom:** two adjacent case values that do the same thing are compared one by one in the original
(`cmp r0, r1; it ne; cmpne.w r0, #0x2c0`) but come out as a range check in ours (`subw r2, r0, #0x2bf; cmp r2, #2`),
and the switch's pivot (the binary split of the cases) differs from there on.

**Try:** give each case its own copy of the body (`case A: return f(...); case B: return f(...);`) instead of
stacking the labels: SelectionDAG only clusters cases with the same destination, and the copies are merged after
that. `CTaskComplexDestroyCar::CreateNextSubTask` (`TASK_COMPLEX_DRAG_PED_FROM_CAR`/`TASK_COMPLEX_LEAVE_CAR`, and
`TASK_COMPLEX_FALL_AND_GET_UP` apart from the bit-tested group).
