# A local whose value has no line row: a loop-invariant assignment inside the loop

Family: 4.5

**Symptom:** a search loop is the same size but its registers and multiply order differ, and `tools/dwcmp.py` lists
other locals than the draft's (`missing:nCount,fThrust,fSpeed extra:fVelocity,fForce`). In the original, the value
the loop compares against (`fThrust`) is computed in the preheader under `line 0` (no row of its own line, which has
no rows at all), its location list starts at a constant (`=0`, then a register), another local's starts at a
constant too (`fDrag` `=0x42c80000` (100.0f)), and the loop's guard and latch are both on the loop statement's line
and column (`402:2`) while the guard tests only one term of the latch's two.

**Try:** a `while` loop whose locals are initialised to constants that make the second term true on entry, with the
invariant value assigned inside the body: `float fThrust = 0.0f; float fDrag = 100.0f; float fSpeed = ...;
while (fSpeed > 0.0f && fDrag > fThrust) { fThrust = ...; fSpeed -= 0.01; ... }`. LICM hoists the assignment
(dropping its line), the guard folds `100.0f > 0.0f`, and the latch tests `fDrag > fThrust` first (the cheap term
swap of §4.2). A draft computing the value before an `if (x > 0) do {...} while (...)` keeps its declaration line in
the preheader. `cHandlingDataMgr::ConvertDataToGameUnits` (also an unused `uint16 nCount = 0;`, the DWARF's constant
0, and `MIN` for two `CMaths::Min` calls that dwcmp listed as extra).
