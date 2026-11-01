# A switch whose case is threaded past the first test was an `if` chain

Family: 4.1

**Symptom:** the original's `tbb` has a separate entry for one value (KNIFE) that jumps straight into a later test
of the case's code, skipping the tests before it; ours, written as a `switch` with that value among a group of case
labels, has one destination for the group (or, with the label split off and falling through, the table but no
threading). The code of the original's switch has an operator's column (`||` at 37), not the `switch` keyword's.

**Try:** an `if (x == A || x == B || ...)` chain instead of the `switch`, with the case value's own test first in the
inner condition (`if (nAttackCombo != MCOMBO_KNIFE && (...)) ... else if (nAttackCombo == MCOMBO_KNIFE && (...))`).
SimplifyCFG builds the switch from the `i8` compares after InstCombine has narrowed them, so the switch and the inner
tests are on the same value and LazyValueInfo can thread the KNIFE edge; a source `switch (int8)` switches on the
`sext` while the inner test is on the `i8`, so it can't (`CTaskSimpleFight::BeHitWhileBlocking`, 256 to 268 bytes).
