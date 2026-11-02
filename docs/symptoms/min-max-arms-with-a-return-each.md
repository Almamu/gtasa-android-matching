# Clamp arms kept as branches with a line-0 tail: a return in each arm

Family: 4.6

**Symptom:** `if (v >= 0) v = MIN(v, a); else v = MAX(v, b); return k / (v + k);` comes out as two selects and one
tail in ours (`vmin`, `vmax`, `it lt; vmovlt`) where the original branches to a `vmin` block and a `vmax` block and
then shares a line-0 `vadd`/`vdiv` tail.

**Try:** a `return` in each arm (`{ v = MIN(v, a); return k / (v + k); }`): the arms then end in an `fdiv` too costly
to speculate, and codegen tail-merges the identical returns (the line-0 tail). A `CMaths::Min`/`Max` the DWARF
doesn't list as inlined is the `MIN`/`MAX` macro (`dwcmp`'s `calls-extra`).
`CAEAudioEnvironment::GetDopplerRelativeFrequency`.
