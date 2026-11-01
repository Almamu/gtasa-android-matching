# A test reached through a `cmp rN, #1; beq` on a local flag is guarded by the flag

Family: 4.2

**Symptom:** on a path where the original already knows a value (so the next test is decided), it still compares a
bool local kept in a register (`cmp.w r10, #1; beq.w X; b Y`) before jumping into the test; ours jumps straight past
the test. The other paths into the test come only from the flag's true side.

**Try:** the flag is part of the condition: `if (bDoThePositionChange && (m_nHeightForPos == CLIMB_FINISHED ||
...))` in `CTaskSimpleClimb::ProcessPed` (line 2627: the `cmp r10, #1` has the `&&`'s column, 26). A logic slip, not
a layout one: without the flag the test also ran on frames where the position didn't change.
