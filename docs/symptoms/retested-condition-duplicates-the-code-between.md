# A re-tested condition duplicates the code between its tests

Family: 4.2

**Symptom:** The line table has one copy of a few statements (one row each, after a test), but the code has two: the
normal one, and a second one in the other arm of the test where everything has folded to constants (a value picked
between `0.0` and `-0.0` by a bit, a clamp gone, a constant register copied into a result). A local whose value is
constant on that path has no constant entry in its location list (only the register). Writing the duplicate by hand
(the constant path as its own block) matches the bytes but adds the constant to the location list.

**Try:** Test the same condition again after the statements, with the result assigned in its arms: jump threading
knows the condition on each edge into the second test, so it duplicates the statements between the two tests into
each path, where they fold on the constant side, and the second test leaves no code. `CAEVehicleAudioEntity::
ProcessDummyTrainEngine`: `if (!bDerailed) fLinearSpeed = LinearSpeed; else fLinearSpeed = 0.0f;`, the direction
negation, then `if (!bDerailed) fRatio = MAX(0.0f, MIN(1.0f, ABS(fLinearSpeed))); else fRatio = 0.0f;` (the clamp at
two tabs, as the original's column 12 says; #732). Which way round the second test reads gave the same code and DWARF.
