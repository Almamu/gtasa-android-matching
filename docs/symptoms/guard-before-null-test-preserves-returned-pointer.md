# A null return gets an extra constant-zero block

Family: 4.2

**Symptom:** a function saves a member pointer in a local, conditionally replaces it, and returns the local.
The original returns the loaded pointer on the null path. Our code instead branches to `movs r4, #0`, adding
a branch and four bytes even though all the other instructions align.

**Try:** put the independent member guard before the local's null test in the source. In
`CTaskComplexInAirAndLand::ControlSubTask` (#175), changing
`if (pNewSubtask && !m_bIsFallingToDeath && pNewSubtask->GetTaskType() == TASK_SIMPLE_IN_AIR)` to
`if (!m_bIsFallingToDeath && pNewSubtask && pNewSubtask->GetTaskType() == TASK_SIMPLE_IN_AIR)` removes the extra
zero block and matches all 276 bytes. Nesting the pointer/type test inside `if (!m_bIsFallingToDeath)` gives the
same result. The original machine code still tests the pointer first: instruction order alone did not reveal
the source guard order. Both NDK r15c host compilers reproduce this result.

The original line table supports this reconstruction: the guard is at line 989, column 26, and `GetTaskType`
at column 57. With the unit's one-tab indentation and `if(` spelling, the reordered expression puts its first
`&&` at column 26 and `GetTaskType` at 57; the pointer-first expression puts the first `&&` at 18.

Moving the member/null tests between the saved local and `m_pSubTask`, separating declaration and assignment,
and an explicit early return on null all retain the 280-byte draft. The DWARF's locals stay unchanged:
`pNewSubtask` (line 987), `pTaskInAir` (991) and `nHeight` (994).
