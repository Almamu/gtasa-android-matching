# A reload on the previous statement's row: the test after it is a separate if

Family: 4.11

**Symptom:** the code matches but `tools/dwcmp.py` lists an inlined getter more in ours (`calls-extra:
CPed::GetPlayerData`), and the original's line table puts a reload of the getter's pointer and of the counter it
reads (`ldr r0, [r4, #0x444]; ldrb r1, [r0, #0x21]`, after a byte store through it) on the decrement's row
(`625:39`, the `--`), while the test that uses it has its own row at the outer depth's condition column (`627:5`).
The draft nests the test in the decrement's block (`if (c) { c--; if (c == 0) p = NULL; } else p = NULL;`), so
the reload keeps the inner getter's scope.

**Try:** two separate statements, `if (c) c--;` then `if (c == 0) p = NULL;` (the column of the second `if` gives
its depth). GVN's load PRE moves the second `if`'s load into the decrement's block, where it takes that block's
location, and jump threading sends the `c == 0` path of the first test straight to the store: the same code, the
original's DWARF. `CPlayerPed::ProcessControl` (`m_nCarDangerCounter`).
