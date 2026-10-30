# A discarded new task returns NULL

Family: 4.9

**Symptom:** a few bytes shorter and the result's register differs: the original keeps the returned task in a
callee-saved register (`mov r0, r4` before the epilogue), and on one path that register still holds the `0` it was
loaded with for `false` arguments, after a `new` and a constructor call whose result is never moved into it. Ours
returns the constructor's `this` in `r0`.

**Try:** the original drops that task: call the sub-task function without assigning its result, so the path returns
the `NULL` the result started with (`CTaskComplexMedicTreatInjuredPed::CreateDealWithNextAccidentTask`, whose
`CreateSubTask(TASK_COMPLEX_GO_TO_POINT_AND_STAND_STILL)` leaks). Check the path's return value in the original
before treating it as a register-allocation difference.
