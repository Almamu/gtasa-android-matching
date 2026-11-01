# A recomputed expression keeps an `&&`'s pointer test first

Family: 4.2

**Symptom:** `if (p && x > 0.0f)` with `x` a local computed earlier tests `x` first in ours and the pointer first in
the original (`ldr; cbz` before the `vcmpe`); writing the operands the other way round is worse, and the columns say
the pointer comes first. `-print-after-all` shows Reassociate swapping the `and`: it ranks the `fcmp` by its operand's
block (the early one where `x` was computed), the null test by the reload of `p` in the late block.

**Try:** whether the local really holds that value. In `CBike::DamageKnockOffRider` the DWARF inlines `CMaths::Abs`
on `fFrontDotProd`'s declaration line and line 716's constant sits at column 20, which fits `if(fFrontDotProd >
0.85f)`: the local is the absolute value, and line 744 recomputes the dot product (`p && DotProduct(...) > 0.0f`).
The recomputation's loads sit in the late block after the pointer's reload, so Reassociate keeps the pointer first;
GVN merges the loads later. The function matched with it (and with line 756's `flag == 3 && fFallImpulse > 20.0f`
from its columns).
