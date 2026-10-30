# Line-skipping test placed after the loop body, compared in source order

Family: 4.5

**Symptom:** a `LoadLine` loop that skips `'#'` and empty lines: the original jumps from the preheader to the test,
places the body above it (ending in a `b` to the latch) and compares `'#'` first (`cmp #0x23; it ne; cmpne #0`),
4 bytes longer; ours makes a two-case switch (0 first) that falls into the body. Every `while`/`for`/`do`/`continue`
shape of a single loop compiles like ours.

**Try:** the `'#'` edge has loop branch weights in the original (backend-only IR experiments: switch weights
default:'#':0 of 1:30:1 reproduce it). An inner loop on `'#'` gives them (`while (*pLine == '#') { pLine =
LoadLine(fid); if (!pLine) goto done; }`), but needs a second `LoadLine` call the line table doesn't have:
FAKEMATCH, #675 (`CStats::LoadActionReactionStats`). LoopSimplify's `separateNestedLoop` splitting the `while` on a
header PHI that only the `'#'` edge leaves unchanged is the likely real source.
