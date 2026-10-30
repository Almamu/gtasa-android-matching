# A task pointer assigned in every arm keeps the shared tail call's branches

Family: 4.2

**Symptom:** a function that ends in one tail call (`CreateSubTask(type)`) whose argument the original takes from
a phi of constants reached by branches; ours, written as `return CreateSubTask(A);` in one arm and
`return CreateSubTask(B);` after it, if-converts the last test into a select (`ite eq; moveq; movwne`), 4 bytes
longer. The DWARF lists a `CTask *` local (`pNewTask`, `pSubTask`) that ours doesn't have.

**Try:** declare the local at the top (no initialiser) and assign `pNewTask = CreateSubTask(...)` in every arm,
including the fall-through one, then `return pNewTask;`.
`CTaskComplexGoToPointAiming::CreateFirstSubTask` (TaskGoTo.cpp) matched that way; its `CreateSubTask` matched with
`pSubTask = NULL`, a `switch`, one `new` per arm of `if (GetTaskType() == ...)` (the two `new`s merge into one
call with a selected argument) and one `return pSubTask`.
