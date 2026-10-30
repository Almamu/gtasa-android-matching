# Select chain from an else-if case table

Family: 4.2

**Symptom:** Two clamped values (`MAX(MAX(a, b), 0)` of `int8` fields) feed a long chain of conditional moves in the
original (`movgt r5, r3; movle r5, r6; ite le; movle r5, r3; uxtbgt r6, r4`, with `uxtb`/`sxtb` of the narrow maxima),
before a "both zero" test that leads to random picks; ours selects each value once and is a few bytes shorter. The
`if (a == 0 && b == 0)` form, `if/else`, `||` and nested `if`s all compile to the short form.

**Try:** A case table over both values, each branch assigning them: `if (l > 0 && r > 0) {...} else if (r > 0)
{ left = 0; ... } else if (l > 0) { ...; right = 0; } else { random }` (`Interior_c::Kitchen_FurnishEdges`; the order
of the two single-side branches decides which value gets the chain). The `&&`'s column in the line table
(`llvm-dwarfdump --debug-line`) gave the length of the first operand, `leftMin > 0`, so the test reads the copies
declared just before it.
