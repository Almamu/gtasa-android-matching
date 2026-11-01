# A value computed on its declaration line, before a branch, and sunk into the arm that uses it

Family: 4.3

**Symptom:** the same instructions in another order or other registers inside one arm of a branch (a distance
compare scheduled after the subtractions instead of before, two DotProducts' rows swapping registers), and dwcmp
reports an inlined call (`DotProduct`, `Magnitude2D`) "moved" to a line before the branch, or the line table has
lines with no rows between a test and the branch that uses the value.

**Try:** compute the value where the DWARF says, before the test, and let LLVM sink it: `CPed::KillPedWithCar`
initialises `fPedSidePos` and `fPedRelativeHeight` with their DotProducts on their declaration lines (420, 421; the
knock-up test then reuses `fPedRelativeHeight > 0.1f`), which also fixed a tail merge three blocks away;
`CCover::FindAndReserveCoverPoint` computes both target distances on lines 890-891, before `if (!bForAttack)` (the
non-attack arm's line, 895, comes before the attack arm's 903), in the DWARF's order (`Distance_PedToTarget` first).
