# A tail-merged case call still sets the callee's place in the unit

Family: 4.10

**Symptom:** a unit moved to `src/` matches function by function, but `make` differs in function order: the original
places a callee before another one that the switch calls first in the draft (`CWeapon::Fire`: the original has
`FireInstantHit` before `FireSniper`, ours after, from the sniper case's `if (...) FireSniper(...); else
FireInstantHit(...);`). Nothing in the line table shows an earlier call: the only other `FireInstantHit` call sits at
line 0 (the sniper case's call and the shotgun case's, identical, were merged into one).

**Try:** look for a case placed earlier in the switch whose code was merged away. Clang creates each `llvm::Function`
at its first mention, before any optimisation, so a call that tail merging later folds into another still counts.
The line table finds it: in `Fire` the lines between the `switch` (308) and the sniper case's `if` (320) have no code,
and between the pistol case's end (349) and the rocket case's `if` (356) there's no room for the shotgun case's 5
lines, so the shotgun case comes first in the switch. Moving it there fixed the order without changing a byte of
`Fire`. Order the definitions by the DWARF's `decl_line`s first (`tools/defsites.py`): that alone placed
`FireFromCar` and `FireInstantHitFromCar` right.
