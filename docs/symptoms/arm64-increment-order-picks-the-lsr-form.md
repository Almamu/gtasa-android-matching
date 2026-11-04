# The order of two increments picks the pointer walk's form

Family: 4.5

**Symptom:** on arm64, a loop that walks a pointer and an index together (`curChar++; curPos++;`) keeps the pointer
as `base + index` computed at the top of the loop (`add x24, x9, x26`, shared by the body), where the original
computes it only where it's used (`add x8, x24, x27; ldrb w8, [x8, #1]` and again before the call), a few
instructions longer.

**Try:** the other order of the two increments. `CFileMgr::ReadLine` matched with `curPos++; curChar++;`: the line
table has the pointer's increment on its own line after (`566:11` is `curChar++`'s operator), and LSR picks another
formula. armv7 compiles both orders the same.
