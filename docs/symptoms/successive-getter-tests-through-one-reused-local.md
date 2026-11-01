# Successive getter tests through one reused local

Family: 4.11

**Symptom:** a function fetches several tasks (or entities) one after the other and tests each with
`if (p && p->GetTaskType() == X)`. The line table gives every test the same columns (here 11, 21, 34 and 5 for the
null test, the virtual call, the constant and the branch), which only fits if the tested variable has the same name
each time, and the DWARF declares the locals that keep the results (`pTaskHold`, `pTaskFacial`) one line *after*
the inlined getter call that fills them. Ours, with one local per getter (`CTask *pTaskHold = GetTaskHold(true);`
then `pTaskHold = pTaskHold->Clone()` or `= NULL` in each branch), duplicates the defaults' stores into a path the
original sends to a shared block (`objCreatedBy = -1; bVisible = false`), 10 bytes longer.

**Try:** reuse the first local for every fetch and declare the result locals after it, initialised to `NULL`:
`pTask = GetTaskHold(true); CTask *pTaskHold = NULL; ... if (pTask && pTask->GetTaskType() == ...) { ...
pTaskHold = pTask->Clone(); }`, then `pTask = GetTaskSecondaryFacialComplex(); CTask *pTaskFacial = NULL; ...`
(`CPedIntelligence::FlushImmediately`, which then matches).
