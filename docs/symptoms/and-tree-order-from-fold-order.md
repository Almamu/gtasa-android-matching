# An `&&` chain's test order comes from its fold order, then Reassociate's ranks

Family: 4.2

**Symptom:** three tests of one `if` merged into one `and` and tested in the wrong order, e.g. the original
`vcmp` (a float local), then `cmpeq rN, #1` (a bool phi), then the loaded type, ours the bool first; every spelling
of the terms in the source's order keeps it.

**Try:** permute the terms. SimplifyCFG folds the chain left to right into `and(and(t1, t2), t3)`, and Reassociate
only canonicalises each `and`'s two operands (lower rank on the left; a load or a phi ranks by its position in its
block, arithmetic by its operands; `-debug-only=reassociate` shows it doesn't re-linearise `i1` trees). So which
terms pair up first is the source's order, and only the order inside each pair is the compiler's.
`CPad::GetHandBrake` needed `type != BMX && !bIsFrontWheelDrive && fVehicleSpeed == 0.0f` (with `== false` instead of
`!` the code was far off) for the original's speed, bool, type. The line table only had the first `&&`'s column.
