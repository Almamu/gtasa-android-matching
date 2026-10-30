# A select between a task type and TASK_FINISHED comes out inverted

Family: 4.2

**Symptom:** the original loads the non-finished constant first and overrides it on the null test
(`movw r1, #X; cmp r0, #0; it eq; movweq r1, #TASK_FINISHED`); ours does the opposite (`movw r1, #TASK_FINISHED; ...
movne r1, #X`), or the reverse.

**Try:** the operand order of the `?:` and the test's sense: `NULL == p ? CTaskTypes::TASK_FINISHED : X` rather than
`p ? X : CTaskTypes::TASK_FINISHED`. It fixed both `CreateNextSubTask`s of `CTaskComplexEnterCarAsPassengerWait` and
`CTaskComplexLeaveCarAsPassengerWait` (TaskCar.cpp). `CTaskComplexEnterCarAsPassengerWait::CreateFirstSubTask`, whose
original selects with `ite eq` (both constants after the compare), wasn't matched by any of ~15 shapes.
