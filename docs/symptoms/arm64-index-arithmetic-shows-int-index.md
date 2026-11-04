# arm64 tells `a[len + k]` from `*(a + len + k)` when armv7 can't

Family: 4.11

**Symptom:** a store through `a + len - 4` (an `int` length) matches armv7 only as pointer arithmetic, while the
columns say `a[len - 4]`. On armv7 both index forms are 32-bit, so only a DAG-level difference (a store merge) tells
them apart.

**Try:** compare with arm64. There an `int` index is sign-extended after the 32-bit add: `lsl x8, x0, #32; add xN,
x8, #k<<32; asr xN, #32; strb [base, xN]` (InstCombine's `ashr(add(shl))`), while pointer arithmetic gives
`add xB, base, w0, sxtw; sturb [xB, #-4]`. In `FxManager_c::LoadFxProject` (#372) every one of the seven stores is
the index form on arm64, so the armv7 FAKEMATCH's pointer arithmetic was not the original's spelling; the schedule came
from dead stores (`dead-stores-keep-index-arithmetic.md`).
