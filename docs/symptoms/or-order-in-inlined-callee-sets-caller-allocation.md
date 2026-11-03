# Or-operand order in an inlined callee sets the caller's allocation

Family: 4.9

**Symptom:** same size and instructions, only registers and a spill differ in the caller's early blocks (here a
constant CSE'd across blocks kept in a callee-saved register instead of rematerialised, and the other long-lived value
spilled), while an inlined callee further down matches instruction for instruction, also out of line. Branch weights
on the caller's own tests come close but never exact.

**Try:** read the inlined callee's columns in the caller (`tools/lines.py --cols`): an `||`/`&&` chain whose operand
order disagrees with the columns gives the same instructions but other branch probabilities, so other frequencies
for every live range that spans it. `updateUsage` (Telemetry.cpp, #1211): the inlined `UpdateTelemetry`'s
`lastUpdateTime + DelayBetweenSends < curTime || curTime < lastUpdateTime || lastUpdateTime == 0 || (...)`, in that
order, though the code tests the first two operands' merge first.
