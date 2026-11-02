# An inlined call's line and its test's line apart: two statements, not one expression

Family: 4.8

**Symptom:** a bit test on an inlined getter (`((CTimer::GetTimeInMilliseconds() >> 10) ^ C) & 1`) gives the same
instructions, but the original then normalises the merged bool before using it (`cmp r0, #0; it ne; movne r0, #1`
before an `and`), and ours doesn't. In the original's line table the getter's `call_line` is a few lines above the
`eor`/`and`, and both of those carry the same column: a condition's first column, not their operators' columns.

**Try:** count the lines and read the column as an `if`'s condition start: two `if`s, the second one changing the
bool the first set. `CEntity::ProcessLightsForEntity` (Coronas.cpp, #69): `if ((CTimer::GetTimeInMilliseconds() >>
10) & 1) { ApplyOnVersion = true; }` then `if (C & 1) { ApplyOnVersion = !ApplyOnVersion; }` with braces lands
the call at 2491, the `eor`/`and` at 2496 and the next statement at 2502, as in the original. The `!` on the bool
keeps its phi an i8, so codegen normalises it (unconfirmed why: probably an `xor i8` user that stops InstCombine's
SliceUpIllegalIntegerPHI; check with `-mllvm -debug-only=instcombine`). Same logic as
the one-expression test, 4 bytes more.
