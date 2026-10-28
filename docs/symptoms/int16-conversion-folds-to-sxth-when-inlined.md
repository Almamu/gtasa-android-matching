# An integer stored through an inlined float setter is `sxth`'d

Family: 4.7

**Symptom:** a function passes an `Int32` to an inlined setter that takes a `float` and stores it into an integer
array; the original stores the integer sign-extended from 16 bits (`sxth r1, r1; str r1, ...`) where ours converts
it to float and back (`vcvt.f32.s32`, `vcvt.s32.f32`). The setter's own out-of-line copy matches either way.

**Try:** convert through a 16-bit type in the setter: `StatTypesInt[index - 120] = (Int16)NewValue;`. InstCombine
folds `fptosi(sitofp(x))` only when the narrower of the two integers fits the float's mantissa, so the `int16`
conversion is what turns the round trip into a truncate and sign-extend; out of line, the backend drops the
`sext` of the `fptosi` and the code is unchanged. `CStats::SetStatValue`, inlined into
`CStats::RegisterFastestTime` and `RegisterBestPosition`.
