# A float return moved to r0 after the epilogue

Family: 4.9

**Symptom:** a small function returning a float restores its registers (`pop.w {r7, lr}`) and then moves the result
(`vmov r0, s0; bx lr`) where the original moves it first and returns with `pop {r7, pc}`. Returns in each branch,
an `else if` chain or a ternary all give ours.

**Try:** look for a local in the DWARF (`llvm-dwarfdump --name=MANGLED --show-children` when `tools/locals.py` says
"(no DWARF)"): `CPed::GetBikeRidingSkill` declares `float fBikeSkill = 0.0f;`, sets it in an `if`/`else if` and
returns it once at the end, and matched that way.
