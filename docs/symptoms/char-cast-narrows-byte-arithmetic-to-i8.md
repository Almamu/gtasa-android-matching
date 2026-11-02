# A (char) cast narrows a byte's arithmetic to 8 bits

Family: 4.7

**Symptom:** a byte built from a shifted 16-bit value (`smallbuf[1] = ... (c >> 6) ... | 0x80`) comes out in the
original as `lsrs rX, rC, #6` and a `bfi` with `0x3FFFFFE` (an i8 `or` with -128, sign-extended by the DAG's
promotion), while ours masks and ors in 32 bits (`and #0xfc0`, `orr #0x80, lsr #6`). The original's `or` has the
column where the right-hand side starts (the implicit conversion's location: instcombine's narrowed copies take the
`trunc`'s), not the `|`'s.

**Try:** a cast to a narrow type on the shift: `0x80 | (char)(utf16[src] >> 6) & 0x3F` and `0xE0 | (char)(utf16[src]
>> 12)` (`OS_ConvertUTF16toUTF8`). Instcombine folds `trunc(lshr(zext x))` into an i16 shift and evaluates the rest in
i8; the shift then takes the cast operand's column (the `(` after `(char)`), which is how the line table tells which
cast width and where (any 1- or 2-byte cast gives the same code). Watch the side effect: the fold drops a use of the
shared `zext` of the loaded value, and instcombine's first pass visits a diamond's else-branch before its then-branch
(its worklist is a DFS that pops the last successor first), so a sibling block's `and (zext x), C` may now see the
zext single-use and move into i16 (`foldLogicCastConstant`) where the original kept it in 32 bits (#1266).
