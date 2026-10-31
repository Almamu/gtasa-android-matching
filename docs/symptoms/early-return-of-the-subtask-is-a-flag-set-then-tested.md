# The original shares one `return m_pSubTask` where ours has two

Family: 4.2

**Symptom:** a `ControlSubTask` ends with `return m_pSubTask` on two paths: the "nothing changed" path and the
"MakeAbortable failed" path. Ours keeps a separate load on each path. The original computes `&m_pSubTask` on both
paths and loads it once, in a block whose line is the final `return` (`adds r5, #8; b` and `ldr r0, [r5, #8]!`).
Ours is 8 bytes shorter. Reordering the condition's operands changes nothing.

**Try:** the line table. The "nothing changed" path goes to the final `return`'s line, and the columns put
`MakeAbortable`'s `if` one tab deeper than the function body. That means it sits inside an `if` of its own.
`CTaskComplexWalkRoundCar::ControlSubTask` (TaskCollisionResponse.cpp) matched as `if (!m_pVehicle) newTaskType =
TASK_FINISHED; else { ...; if (moved || turned || turned) newTaskType = TASK_FINISHED; }` then
`if (newTaskType != TASK_NONE) { if (MakeAbortable(...) == true) { ...; return NULL; } } return m_pSubTask;`.
Jump threading folds the flag test away, and SimplifyCFG merges the newTaskType test with the last condition into
one `or`. Instruction selection splits that `or` again with newTaskType first, so the condition's last `vcmpe` has
no line.
