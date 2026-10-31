# Which branch of an if/else comes first, from an inlined call's line

Family: 4.2

**Symptom:** a bool test is `cbz r0` in the original and `cmp r0, #1; bne` in ours (or the reverse), and the blocks
of the two branches are placed differently.

**Try:** look for an inlined call of one branch in the DWARF (`tools/locals.py`): its line says where the branch is in
the source. In `CEventHandler::HandleEvents` the inlined `CEvent::UnTick` sat at 589, between the test (585) and
the `ComputeEventResponseTask` call (595), so the source is `if (bReadyForNewTask == false) { UnTick(); } else {
... }` (the `cbz`), not `if (bReadyForNewTask) { ... } else { UnTick(); }`. The same function's
`bReadyForNewTask` had `DW_AT_const_value (1)`: `bool bReadyForNewTask = true;` and `if (pTaskActive &&
pTaskActive->MakeAbortable(...) == false) bReadyForNewTask = false;` (const-local-initialised-then-flipped).
