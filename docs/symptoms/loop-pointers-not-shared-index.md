**Symptom:** a copy loop where the original advances the source and the destination as two pointers
(`ldrb r2, [ip], #1` and `strb r2, [r3], #1`) and pushes registers only after its early returns, ours indexes both
with one counter (`strb.w r3, [ip, r2]`) and pushes at entry.

**Try:** write the destination as a pointer that's incremented (`*pLineStart = c; pLineStart++;`) instead of an index
shared with the source (`pLineStart[linePosn] = c`); a counter that's only incremented can stay
(`CFileLoader::LoadLine(uint8 **, int32 &)`, which also needed the size test first in the loop condition).
