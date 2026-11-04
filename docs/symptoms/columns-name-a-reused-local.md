# Columns name the variable an assignment writes, and an argument stored in a member first

Family: 4.11

**Symptom:** armv7 matches but arm64 is off by many instructions in the register allocation of a few blocks that
repeat one pattern (here: two copies of a vertical line test's success block that the original merges on arm64).
The line table's columns for the assignments in those blocks are a few characters short or long of what the draft's
variable names give, and a call argument's arithmetic has a row of its own on the line before the call.

**Try:** count the columns for each candidate name: `RearPoint.x = Result.m_vecPosition.x` puts the member at 38
where `ResultCoors.x = ...` gives 40. Then write the argument as the store its row says, a member of a local that is
later overwritten anyway: `FrontPoint.z = TestHeight - 2.0f;` before `ProcessVerticalLine(HighPoint, FrontPoint.z,
...)`. `CCarCtrl::DragCarToPoint` keeps its armv7 bytes and matches arm64 (1248 bytes, from 1344) with the rear point
written to `RearPoint` (not a separate `ResultCoors`) and each line's low end stored in the point's `z` first.
