# A `sizeof` factor's position decides whether JumpThreading copies a block

Family: 4.2

**Symptom:** the original has a second copy of a short block (`lsl x0, x22, #2; bl malloc; mov x22, x0`) reached from an
earlier failed test, and skips the next loop's guard there; ours has one copy and tests again. 4 or 5 instructions
short, and a load hoisted over the first test. `-mllvm -debug-only=jump-threading` says `Not threading BB ... - Cost is
too high: 7`; the limit is 6 and a call costs 4.

**Try:** make the block cheaper. `n * 2 * sizeof(RwInt16)` is `shl i32`, `sext`, `shl i64`; `n * sizeof(RwInt16) * 2` is
`sext`, `shl i64` (`_rpGeometryNativeWrite`). The same family: `n * sizeof(RwUInt16) * 4` keeps a 64-bit `lsl #3` of its
own where `n * 4 * sizeof(RwUInt16)` shares the `lsl #2` with the other arm, and `const int size = n * sizeof(RwUInt32);
malloc(size)` gives `lsl w8, w19, #2; sxtw x0, w8` (the DWARF's `compressedSize`, a register, not a constant).
