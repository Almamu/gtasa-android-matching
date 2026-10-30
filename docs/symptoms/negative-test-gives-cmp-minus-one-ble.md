# `cmp #-1; ble` is a `< 0` test with the arms the other way round

Family: 4.2

**Symptom:** the original tests a signed value with `cmp rX, #-1; ble` (or `bgt`) where ours, written
`if (x >= 0) A else B` or `if (x > -1)`, has `cmp rX, #0; blt`.

**Try:** `if (x < 0) B else A`. In `CRunningScript::ProcessCommands1700To1799` case 1704 (script9.cpp) only
`if (iMaxSeekTime < 0)` (the task built with 50000, else with the given time) gave the original's compare.
