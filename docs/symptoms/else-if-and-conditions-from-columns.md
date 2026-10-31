# Nested `if`s that were `if (a && b) ... else if (c && d)`

Family: 4.2

**Symptom:** a clamp-like block (`if (x > 0) { if (y + x > 0) ... } else if (x < 0) { if (y + x < 0) ... }`) is 4
bytes off with its compares in another order; the line table puts both tests of each branch on one line, the second
at the `&&`'s column.

**Try:** `if (x > 0.0f && y + x > 0.0f) { ... } else if (x < 0.0f && y + x < 0.0f) { ... }`: the else branch is also
taken when the first test passes and the second fails, which changes the CFG though not the result. Check whether the
function's locals in the DWARF include every value the draft names: `CPhysical::ApplySpringDampening` has no
damping-factor local, so `fImpulseMagnitude` starts as `fDampeningScalar*timeStep` (columns 44 and 21 on its lines)
and is clamped and doubled before becoming the impulse; with both changes it matched (560 bytes).
