# A clamp that sets two flags and selects is MAX(lo, MIN(hi, x))

Family: 4.6

**Symptom:** a clamp to [lo, hi] with no inlined call in the DWARF comes out as `movs r1, #0; movs r0, #0`, a
`movgt r1, #1` on `x > hi`, a compare of the clamped value with lo (`movlt r0, #1`) and `orr`/`it ne` selects (or the
same shape with `vmov`/`it` selects); `CMaths::Clamp`, `CMaths::Min`/`Max` and the `?:` forms give `vmin`/`vmax` or
branches instead.

**Try:** the macros nested as `MAX(lo, MIN(hi, x))` (Maths.h's `MIN`/`MAX`, which evaluate the inner one twice):
`CTaskSimpleSwim::ProcessControlInput`'s torso clamp (lines 2009/2045) matches it; the dive-angle clamp (2054) still
compares x where the original compares the clamped value.
