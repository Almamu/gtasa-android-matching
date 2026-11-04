# arm64 `fmin` where ours has `fminnm`

Family: 4.6

**Symptom:** a `MIN`'s select lowers to `fmin` in the original and to `fminnm` in ours (arm64); the rest aligns.

**Why:** SelectionDAGBuilder turns a min select into `FMINNUM` (`fminnm`) when its `fcmp` has `nnan` (every compare
clang emits under `-ffinite-math-only` has it) and into `FMINNAN` (`fmin`) only when the compare has no fast-math
flags and the select returns the NaN operand. Removing `nnan ninf` from that `fcmp` in the IR gives the original's
`fmin` (`CAEVehicleAudioEntity::GetFreqForPlayerEngineSound`, line 4562). So the original's compare was built by a
pass that makes a new `fcmp` without flags (InstCombine's `fcmp (fpext x), C` or `fcmp (fneg x), C` folds, ...);
which source gives it is **unconfirmed**: a `double` `1.0` in the `MIN` didn't, nor `MIN(1.0f, x)`.
