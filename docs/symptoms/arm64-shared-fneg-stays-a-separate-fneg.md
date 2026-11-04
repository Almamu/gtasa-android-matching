# arm64: two `-x * y` with the same negated operand give an `fneg` and two `fmul`s

Family: 4.6

**Symptom:** arm64 only (armv7 already matches): the original has two `fnmul` (`fnmul s3, s11, s9; fnmul s4, s11,
s0`) where ours has one `fneg` of the shared operand and two `fmul`s, and the stores around them are scheduled
differently. The source negates the same variable twice (`zx = -cax * say; xy = -cax * saz;`): the two `fneg`s are
merged into one with two uses, and instruction selection only folds a single-use `fneg` into `fnmul`.

**Try:** spell one of them so that it doesn't negate the same variable: `-saz * cax` or `-(cax * saz)` (both give the
original's bytes; which one the original had is unconfirmed). `CMatrix::SetRotate(float, float, float)` (#1847's
batch, `docs/journal/2026-11-04-1830-arm64-core-big-units.md`).
