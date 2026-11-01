# An if/else of two inlined calls not if-converted: the branches are the other way round

Family: 4.2

**Symptom:** `if (x) f(2); else f(3);` with `f` an inlined setter: ours tests with `cbz` and shares one store with
another branch; the original if-converts the pair (`itee ne`). `tools/locals.py` shows each inlined copy's call line.

**Try:** order the branches by those lines: the original has `f(3)` on the `if` line + 1 and `f(2)` after the `else`,
so the test is `x == 0`. Written `!x` it still doesn't if-convert; `x == 0` does. `CObjectData::Initialise`'s
`SetDynamicIndex` pairs (`m_CamAvoidThis == 0`; #137).
