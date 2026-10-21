**Symptom:** a value clamped to `[lo, hi]` compiles in the original to three conditional moves on `lt` around two
compares (`vcmpe x, #lo; vcmpe x, hi; it lt; vmovlt ...` three times), with no branch and no `vmin`/`vmax`; ours uses
`vmin`/`vmax` or branches.

**Try:** the macro-style double ternary with the upper bound inside, written on the full expression rather than on
an updated variable: `t = ((e) < hi ? (e) : hi) < lo ? lo : ((e) < hi ? (e) : hi);` with `e` the new value
(`CBmx::ProcessControl`'s `fHackedBunnyHopTimer`). Updating the variable first (`t -= d;` then clamping `t`) gives
`vmin`/`vmax`, as do `MIN`/`MAX` and the other ternary orders.
