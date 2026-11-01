# In an else-if chain over the same flag bits, a later test on the first `if`'s line comes first in its `&&`

Family: 4.2

**Symptom:** an `if`/`else if` chain tests flag bits and a float (`(f & 0x20) && (f & 0x40)`, then `TimeFade < 1.0f
&& (f & 0x20)`, then `TimeFade > 0.0f && (f & 0x40)`). The original branches on the float and then on the flag in
the second test and folds the third into selects (`it gt; movgt`, `ands`, `vmovne`); ours does the opposite. The
original's `ands r1, r0, #0x20` and `and r0, r0, #0x40` in the later branches carry the first `if`'s line and the
columns of its two `&`s (GVN reused them), and the third `else if`'s flag test sits at the condition's first column.

**Try:** put the flag test first in the later `&&`s: `else if ((f & 0x20) != 0 && TimeFade < 1.0f)` and `else if
((f & 0x40) != 0 && TimeFade > 0.0f)` (the first `if`'s columns also fitted `(f & 0x20) != 0 && (f & 0x40) != 0`).
The chain then matched instruction for instruction (`CEntity::ProcessLightsForEntity`, `Coronas.cpp`).
