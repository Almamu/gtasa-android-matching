**Symptom:** an inner loop's latch compares with `!=` (`cmp r11, #4; bne`) and its exit jumps past the outer loop
(setting the counter to the bound on the way), where ours compares with `<` (`blo`), falls back into the outer loop
and the outer loop's latch is `bne` instead of `blo`. Inlined `SkinFindMaxWeights` in `rpskin.cpp`'s `SkinCreate`,
`SkinAtomicRead` and `SkinGeometryRead`; the line table puts the `== 4` compare two lines after the increment.

**Try:** an early `return` from the inline when the inner loop reaches its bound:
`maxWeights++; if (maxWeights == 4) return;`. A `break` after the inner loop gives a different exit block, and none
of `break`/`j = 4`/do-while shapes did it.
