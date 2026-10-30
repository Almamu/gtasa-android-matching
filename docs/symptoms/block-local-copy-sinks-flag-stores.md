# Flag stores in both arms of an if/else-if sunk into one block

Family: 4.3

**Symptom:** `if (cheat) { flag = true; total = 1000; } else if (flag) flag = false;` before a common call: the
original stores `flag` once, in a block both arms reach with the value in a register (`movs r0, #1; b` and
`movs r0, #0`), and the else-if's false path skips it; ours stores in each arm and is 8 bytes longer. The DWARF has a
lexical block with an extra `float` local (`_SexAppealTotal`) whose location is the total's register.

**Try:** the block-local copy the DWARF shows: `float saved = total; if (cheat) { flag = true; total = 1000.0f; }
else if (flag) { flag = false; total = saved; }` (`CStats::UpdateSexAppealStat`). Assigning the copy in the cheat
arm and `total = saved;` after the chain also sinks the stores; the form above is the one where the copy never holds
1000, as its location list says. Without a copy, no shape sinks them.
