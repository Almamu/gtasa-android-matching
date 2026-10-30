# A do/while's `eq && count++ < n`: the original tests the count first, after both sides' calls

Family: 4.5

**Symptom:** a `do { ... } while (Floor(a) == Floor(b) && count++ < n);` walk where the original computes both
`floorf` calls, then branches on the count (`cmp r6, r11; bge exit`), increments it, and only then branches on the
equality. Ours branches on the equality first and tests the count in a second block; the frame, the spills and
everything after the loop differ (`CWorldScan::ScanWorld`: 2440 bytes against 2412). Swapping the `&&` operands is
worse. The DWARF gives it away: `count` has `DW_AT_const_value` (its only surviving value is the initial one).

**Try:** a bitwise `&` with a pre-increment from 0: `count = 0; do { ... } while ((Floor(a) == Floor(b)) &
(++count < n));`. SimplifyCFG can't fold `&&`'s second block into the first (the increment feeds the loop phi, not
the compare), so it keeps two blocks; with `&` both compares are one `and` that codegen splits with the cheap one
first, and `count`'s `dbg.value`s vanish as in the original. The line table agrees: the increment and the count
compare share one column (the start of `++count < n`). `CWorldScan::ScanWorld` (`src/Code/Renderer/worldscan.cpp`)
matched this way.
