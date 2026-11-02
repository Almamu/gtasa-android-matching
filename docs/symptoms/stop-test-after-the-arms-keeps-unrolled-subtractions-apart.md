# Two subtractions merged into one in an unrolled loop's last iteration

Family: 4.5

**Symptom:** a loop of five fully unrolled iterations, each `if (a[Num]) { if (Gap >= W) { Gap -= W; NumCars++; }
else break; } else { ...L... }`: the last iteration has one `vsub` of `vmov s0, s21` / `vmov s0, s19` (4 bytes
longer) where the original has two `vsub.f32` with their own lines. InstCombine's `FoldPHIArgBinOpIntoPHI` folds
`phi(Gap - W, Gap - L)` into `Gap - phi(W, L)` before the loop is unrolled; jump threading splits the copies again,
but not the last one, whose successor is the loop exit.

**Try:** (partial, still a FAKEMATCH) no `break` in the arms and a stop test after them, `if (NumCars == Num) break;`
(or `<=`): the merge phi then has four inputs (both arms also pass `Gap` unchanged) and nothing folds; jump threading
removes the test, and the bytes and the counter's location list match. The original's vsubs in iterations 1-4 have
line 0 (merged after unrolling, then split), ours keep their lines, so the original blocks the fold before the unroll
some other way. `CRoadBlocks::CreateRoadBlockBetween2Points` (#662), which had the fifth iteration peeled by hand.
