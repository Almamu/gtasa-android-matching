# A multi-statement macro as a brace-less if's body runs its tail unconditionally

Family: 4.2

**Symptom:** A big function is a few dozen bytes off and allocates registers differently, and one conditional
line comes out wrong: the original's failed test branches to the plain loop latch (`ble.w` to the block after the
counter's `adds r0, #1; str`), ours merges the condition with the line's index check (`itt eq; orreq; cmpeq`) and
increments the counter on both paths, or tests the condition after the index. Branch-weight sweeps seem to fix the
size, because the extra `Index++` path changes every weight around it.

**Try:** Look at what the macro expands to. `CStats::ConstructStatLine`'s `STAT_*_LINE` macros end in `Index++`
after their `if (Index == LineID) { ...; return 0; }`, so `if (GetStatValue(n) > 0.0f) STAT_NUMBER_LINE(...)` counts
the line even when it's hidden. The original only counts it when the condition holds: with braces around the macro
(cases 252-257 and 173) the function went from 11836 to the original's 11920 bytes and an idiff ratio of 0.999,
where earlier sweeps of the loop's branch weights had come near the size without matching.
