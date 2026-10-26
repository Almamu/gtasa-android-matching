**Symptom:** a loop's early-out tests run in a different order: the original checks two equalities first
(`cmp r2, #0x2b; it ne; cmpne r2, r6; beq`) and only then a range (`cmp r2, #0x14; bhi`), ours the range first.

**Try:** write the `&&` terms in the original's order, even when another order reads more naturally:
`if (readType != 0x2b && readType != type && readType > 0x14) return FALSE;` before the `readType == type` test
(`RwStreamFindChunk`). Moving the found-test above it or using `!(... || ...)` gave other orders.
