# A promoted byte keeps a zext user for instcombine

Family: 4.7

**Symptom:** a narrow value's zext is shared by several blocks, and an `and`/shift in one of them is narrowed to 16 bits
in ours (reading the narrow register, `and r2, r1, #0x7c0`) but works on the 32-bit zext in the original (`lsrs r4, r2,
#6`), although the expression is the one the columns give.

**Try:** instcombine narrows `and (zext x), C` only while the zext has one use, and it visits the blocks in DFS order,
so a block it visits later can still hold a user that it folds away only then. In `OS_ConvertUTF16toUTF8` (#1266) the
1-byte case as `utf16[src] % 256` (a byte taken from the promoted value; `& 0xFF`, `| 0`, `+ 0` and casts don't do
it) kept the 2-byte lead's `(utf16[src] & 0x1F << 6) >> 6` in 32 bits on armv7 and arm64. `-mllvm -print-after-all`
shows the zext's users going into the first instcombine.
