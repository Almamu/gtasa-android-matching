# arm64 `fmin` where ours has `fminnm`

Family: 4.6

**Symptom:** a `MIN`'s select lowers to `fmin` in the original and to `fminnm` in ours (arm64); the rest aligns.

**Why:** SelectionDAGBuilder turns a min select into `FMINNUM` (`fminnm`) when its `fcmp` has `nnan` (every compare
clang emits under `-ffinite-math-only` has it) and into `FMINNAN` (`fmin`) only when the compare has no fast-math
flags and the select returns the NaN operand. Removing `nnan ninf` from that `fcmp` in the IR gives the original's
`fmin` (`CAEVehicleAudioEntity::GetFreqForPlayerEngineSound`, line 4562). So the original's compare was built by a pass that makes a new `fcmp` without flags. **Found** (2026-11-05):
`MIN(1.0, x)` with a `double` `1.0`, in both places the function computes that `MIN` (line 4562 and the bike block's
4570). InstCombine narrows `fcmp (fpext x), 1.0` to a `float` compare without flags; EarlyCSE/GVN then merge the
bike block's copy into the first and intersect their flags (`andIRFlags`), so the kept compare has none; and `1.0 < x
? 1.0 : x` returns the NaN operand, which is what `FMINNAN` needs. Either half alone gives `fminnm` (or two
compares): `MIN(x, 1.0)`, `MIN(1.0f, x)` and the double constant in only one of the two `MIN`s all fail. So when the
`MIN` is computed twice and the second has no row in the line table, change both. The columns can't tell `1.0` from
`1.0f` (a macro's tokens share its column).
