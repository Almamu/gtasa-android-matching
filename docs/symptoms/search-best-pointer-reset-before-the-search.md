# A best-candidate pointer kept in a slot across the outer loop: reset it before the search

Family: 4.9

**Symptom:** a function 12 bytes longer than the original with differences spread all over it (other spill slots,
a zero constant split in ours and kept in one callee-saved register in the original), around a search loop that
remembers the best candidate (`if (length > bestLength) { bestTri = entry; offset = j; bestLength = length; }`)
inside an outer loop. Ours reloads and stores `bestTri` in a stack slot at every update; the original keeps it in a
register (`movgt r12, r11`) that is zeroed just before the search (`mov.w r12, #0`), and the DWARF's first location
for `bestTri` is that register, starting at an unrelated null store (the dangling null `dbg.value` of
`null-dbg-value-resolved-at-a-later-null-store.md`). An uninitialised `bestTri` is an `undef` phi carried round the
outer loop, which changes the allocation of the whole function.

**Try:** `bestTri = NULL;` next to the other resets before the search (`bestLength = -0x7FFFFFFF - 1;`).
bameshop's `TriStripStripTrisExhaustive` (inlined into `BuildMeshGenerateExhaustiveTriStrip`) went from 2680 bytes to
the original's 2668 and matched with it and `buildStrip = NULL;` after the final frees; about 30 variants of the
search loop's statements had changed nothing. Compare the location lists of every local
(`llvm-dwarfdump --name=F --show-children` on both) before trying statement orders.
