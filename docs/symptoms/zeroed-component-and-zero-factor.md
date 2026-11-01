# A vector difference computed for x and y only, or a product with a 0.0 register

Family: 4.6

**Symptom:** the original subtracts two `CVector`s as a 2-wide NEON operation (`vsub.f32 d16, d17, d16`) and adds a
register holding 0.0 into `Magnitude()`'s sum; ours subtracts all three components. Or the original multiplies a
value by a register loaded from a `0.0` literal (`vmul.f32 s6, s6, s12`) where ours has a real factor.

**Try:** a component (or the whole value) set to zero in the source: with `-ffinite-math-only` but no `nsz`, LLVM
folds `0 * 0` but keeps `x + 0.0f` and `x * 0.0f`. `CWaterLevel::RenderBoatWakes` sets `camToBoat.z = 0.0f` between
the difference and `Magnitude()` (a horizontal distance; the line between them has no code), and its first wake alpha
is `fWakeAlphaA = 0.0f;` followed by `fWakeAlphaA *= 0.15f + speed * 0.01f;` (the first wake point fades in from 0,
like the loop's `nWakePoint / 3.0f` factor for the first points). Both were logic slips in the draft.
