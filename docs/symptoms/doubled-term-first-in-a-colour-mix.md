# The doubled operand written first: same instructions, other registers

Family: 4.9

**Symptom:** a function the original's size whose instructions all align but one value is computed early into a free
register: ours spills a parameter the original keeps in `r1` all along (`strd r1, r2, [sp, #4]` against
`str r2, [sp]`), and the post-RA scheduler then moves an `lsr` up into the freed register.
`dxtSwizzler_DecodeDXTColorBlock8888` (#10) had `colorTable[3] = ((c0 & 0xFF) + 2 * (c1 & 0xFF)) / 3 | ...`.

**Try:** find which operand each line starts with from the columns: line 295 (`colorTable[2]`) and line 299
(`colorTable[3]`) both have their first instruction at column 9, and in 299 it is `2 * c1`'s
(`and.w r4, r2, lr, lsl #1` with `lr` = colorTable[1]), so the source is `(2 * (colorTable[1] & 0xFF) +
(colorTable[0] & 0xFF)) / 3`. Swapping the `+`'s operands changed only the register assignment, and matched.
