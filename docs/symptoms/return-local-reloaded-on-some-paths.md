**Symptom:** a `ControlSubTask` returns `m_pSubTask` loaded at the top on some paths, but on others (the `else` of
the main test, or after a nested block) the original reloads `ldr r6, [r5, #8]` just before the shared return, where
ours keeps the first load.

**Try:** assign the member again on those paths: `pReturnTask = m_pSubTask;` at the end of the `else` (the line
table puts the reload on its own line, `CTaskComplexFleePoint::ControlSubTask` line 288), and at the end of the
blocks that reach the reload (`CTaskComplexSmartFleePoint::ControlSubTask`'s new-flee-point block and the `else` of
its first distance test).
