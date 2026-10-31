# `b - a * r` whose multiply comes out with swapped operands

Family: 4.6

**Symptom:** `z = start.z - rd.z * r` gives `vmul s18, s18, s11` where the original has `vmul s18, s11, s18`, and
whichever order the source gives, Reassociate puts the lower-ranked operand first. The line table puts the `*` before
the `-`/`+` (columns 13 and 17 for `y = ...` at three tabs), which doesn't fit `start - rd * r`.

**Try:** write it as `rd.z *-r + start.z`: the multiply by a negated operand keeps the source's order and InstCombine
turns the `fadd` of the negated product into the original's `fsub`. `CCollision::TestLineBox_DW` (Collision.cpp)
lost one of its two swaps that way; the `+` lines (`rd.z * r + start.z`) still follow the rank.
