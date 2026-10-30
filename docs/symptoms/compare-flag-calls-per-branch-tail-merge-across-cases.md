# A script handler's compare cases share the wrong tails

Family: 4.8

**Symptom:** in a `ProcessCommandsN` handler, a case that ends in `UpdateCompareFlag` branches to a shared
`movs r1, #1` (or `#0`) block that calls it, where the original computes the flag in the case (`cmp r1, #0;
it ne; movne r1, #1`, `cmp r1, #1; movne r1, #0`, or a bool return value in r1) and jumps into one shared
`mov r0, r4; bl UpdateCompareFlag; movs r5, #0; b exit` tail. Many other cases then differ only in their exit
(`movs r5, #0; b exit` merged or not) and the function is 40 bytes short.

**Try:** the flag local, not a call per branch: `if (Cond) LatestCmpFlagResult = TRUE; else LatestCmpFlagResult =
FALSE; UpdateCompareFlag(LatestCmpFlagResult);` (nested `if`s for `if (GarageIndex >= 0) { if (IsGarageOpen(...))
... } else ...`). `UpdateCompareFlag(TRUE)`/`(FALSE)` in the branches become separate calls that the backend
tail-merges across cases, which in turn merges the cases' exits. In `script4.cpp`'s `ProcessCommands900To999` this
fixed cases 944, 945, 970, 974, 976 and 978 and with them the exits of about 40 other cases. A case whose `if`
comes before the call in the line table (`if (CTheScripts::StuckCars.HasCarBeenStuckForAWhile(...))`) is this
shape even when a direct `UpdateCompareFlag(Func(...))` looks equivalent: the `cmp; movne` shows the conversion.
