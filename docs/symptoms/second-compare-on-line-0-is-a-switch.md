# Two compares on one value, the second on line 0, are a small `switch`

Family: 4.1

**Symptom:** `if (x == -2) x = -1; else if (x == -1) x = ...;` matches on armv7, but on arm64 the two registers around
it swap. The original's second compare has line 0 (`script8.cpp:0:14`), where an `else if` would have its own line.

**Try:** a `switch (x)`. The phi's order changes and with it the registers. The compare order then follows the blocks:
ISel moves the case whose body comes next in the function to the end, so `case -1:` written before `case -2:` tests
-2 first, as the original does and as its line table says (the `case -1` body's line is the earlier one).
`CRunningScript::ProcessCommands1500To1599`'s case 1525.
