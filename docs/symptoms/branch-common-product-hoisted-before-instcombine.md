# A product both branches compute: hoisted, or folded into negated constants

Family: 4.6

**Symptom:** an if/else whose branches both use `x * k` comes out with the product computed once before the branch
and its line-table row missing (the instruction continues the row before it), and the other branch keeps `k` and a
`vsub`; ours has `-k` in the constant pool, a positive divisor where the original's is negative, and a `vadd`
instead of the `vsub`.

**Try:** write the same leading expression in both branches, so the first SimplifyCFG (which runs before
InstCombine) hoists their identical first instructions: the product then has two uses and InstCombine no longer
turns `a - x * k` into `a + x * -k` or `(.. * x * k) / -c` into `(.. * x * -k) / c`. `C3dMarkers::PlaceMarker`: both
size branches are `pMarker->m_fStdSize = fSize + fSize * 0.3f * (25.0f - fCamRange) / (5.0f - 25.0f);` /
`= fSize - fSize * 0.3f;` (the operand order inside the multiply decides whether the prefix is identical). The draft
had stored the product in a local first, which also hid a logic slip: `fSizeMult = fSize; ... m_fStdSize = fSize -
fSizeMult` stored 0 where the original stores `fSize`. The DWARF had `fSizeMult` at constant 0 for the whole
function: the local isn't used.
