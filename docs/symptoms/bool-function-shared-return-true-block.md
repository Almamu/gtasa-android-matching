# A bool function's `return true`s share one block

Family: 4.2

**Symptom:** a `bool` function's early `return true`s, and its final `if (x) return true; return false;`, all branch
to one `movs r0, #1` block just before the epilogue in the original (the last test is a `cbz` to a `movs r0, #0`
block); ours has a separate `movs r0, #1; b` block for the early returns and a select (`cmp; it ne; movne r0, #1`)
at the end. Swapping the final test (`if (!x) return false; return true;`, `return x != NULL;`) changes nothing.

**Try:** wrap the body in the negated early-out condition and end with one `return true;`:
`if (DistSqr < MaxDist * MaxDist || MaxDist == 0.0f) { ...; if (!x) return false; } return true;`. The line table's
nesting confirms it (the body's statements one tab deeper than the function's first statements).
`CShadows::StoreStaticShadow`: with the enclosing `if`, the shared block came out and the function matched.
