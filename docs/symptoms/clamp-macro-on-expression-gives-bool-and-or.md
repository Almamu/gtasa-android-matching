# A clamp kept as bools (`cset`, `and`, `orr`) is a macro clamp on the whole expression

Family: 4.6

**Symptom:** arm64's original computes `x < lo`, `x > hi` and `x <= hi` as bools (`cset lt`, `cset gt`, `cset le`
after two `fcmp`s, the `hi` one first), picks `lo` or `hi` on `lt & le` (`tst`, `fcsel`) and guards it with
`lt | gt` (`orr`, `cmp`, `fcsel`); armv7's original has four predicated `vmov`s for the same thing. Every
instruction of the clamp, the computation of `x` included, is at one line and column (a macro). Ours gives nested
`fcsel`s and an `fccmp` on arm64 (armv7 can match by luck), or branches.

**Try:** the clamp as a macro of the full expression, `MAX(MIN(e, hi), lo)` written out with the upper bound
inside, `x` evaluated up to three times: `((e) > hi ? hi : (e)) < lo ? lo : ((e) > hi ? hi : (e))`. InstCombine
folds the compare of the inner select against `lo` into `lt & !gt` and the selects into `select(lt | gt, ...)`,
and with `lt` and `gt` used twice nothing simplifies them further. `Maths.h`'s `MIN`/`MAX` (`<` and `>` tests) give
another code; the `>`/`<` spellings above (or `<=`, or the operands swapped) all match.
`cTransmission::CalculateDriveAcceleration` (#238): 17 statement and ternary forms on a variable didn't. The
`(fVal < 0.1f || fVal > 1.0f) ? ...` FAKEMATCH matched armv7 only.
