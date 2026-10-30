# A script handler's preset return value shows which commands are empty cases

Family: 4.1

**Symptom:** a `ProcessCommandsN` handler sets the return register before the `tbh` (`movs r4, #0` in the original,
`movs r4, #0xff` in ours, or the other way round), and many table entries jump straight to the epilogue while ours
send them through a shared `movs r4, #0` block (or the reverse). The original's default (the `bhi` target) is a
`movs r4, #0xff` block.

**Try:** the commands whose entries go straight to the epilogue are explicit empty cases (`case 1809: ... case
1894: return 0;`), and every other unhandled command falls out of the switch to `return -1;`. List the empty cases
from the table (entries that reach the epilogue without code) and drop any `case N: return -1;` group. In
`script10.cpp`'s `ProcessCommands1800To1899` and `ProcessCommands1900To1999` this gave the original's prologue
(`movs r4, #0` / `movs r6, #0`) and default block.
