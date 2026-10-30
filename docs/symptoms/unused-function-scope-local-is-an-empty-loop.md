# An unused function-scope local is an empty loop

Family: 4.11

**Symptom:** the DWARF lists a function-scope local (`int i`) declared after everything that left code, and the
function's last line (its closing brace) is well past the last statement that has rows. The draft without it
differs in register assignment earlier in the function (two clamped bounds swap r2/r3, so their spills become
`strd` + `str` instead of `add` + `stm`, 4 bytes longer).

**Try:** a loop whose body left no code, declaring the local before it. `CPedDebugVisualiser::VisualiseNearbyAttractors`
(`int i` at line 309, closing brace at 322) matched with `int i; for (i = 0; i < 10; i++) {}` after the sector
loops; a bare `int i;` or `int i = 0;` didn't change anything, and `for (int i = 0; ...)` matched too but puts the
local in a block (the DWARF has it at function scope). The loop is deleted only after it has shaped the earlier
passes. The bound is a guess; 0 and 10 gave the same code.
