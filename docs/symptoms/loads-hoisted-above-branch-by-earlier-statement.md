**Symptom:** the original loads a local's fields before an `if`/`else` and keeps them in callee-saved registers
(`vldr s16, [sp, #0x70]` ahead of the branch, later passed to a call after the merge); ours loads them inside the one
branch that uses them and reloads them after the merge (`ldrd r0, r1, [sp, #0x70]` for a by-value argument).

**Try:** compute what reads them before the `if`, even if only one branch uses the result: `Diff = ExitPoint - Seat;
Diff.z = 0.0f;` ahead of `if (bike) {...} else { Length = Diff.Magnitude(); ... }`. Clang sinks the arithmetic into the
branch that needs it but leaves the loads, which also feed the later use (`CCarEnterExit::IsRoomForPedToLeaveCar`).
