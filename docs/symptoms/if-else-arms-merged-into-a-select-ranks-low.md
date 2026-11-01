# A constant picked by a ternary multiplies the wrong way round: write the if/else the original had

Family: 4.6

**Symptom:** a block of updates scaled by a constant chosen on a flag (`(bWindScreen ? 0.01f : 0.02f) *
CTimer::GetTimeStep()`) matches but for one `vmul` whose operands are commuted (`vmul s1, s1, s3` for the
original's `vmul s1, s3, s1`), whatever the order of the factors. In the original's line table the whole block,
selects included, carries the line and column of a condition (`185:7`, `if (` plus 4) and the only inlined call
left is on the line after next.

**Try:** an `if (flag) { ... } else { ... }` with the same statements in both arms and the constants written in
each. SimplifyCFG sinks the arms' common code into the join, which leaves a phi of the two constants there: a phi
ranks below the time-step load for Reassociate, so it is the first operand, where a `select` built from a ternary
ranks above it. The merged instructions lose their lines (`applyMergedLocation`), so they continue the condition's
row. `CFallingGlassPane::Update` matched this way (the line table's 16 lines between the condition and the next
statement fit two arms of four statements).
