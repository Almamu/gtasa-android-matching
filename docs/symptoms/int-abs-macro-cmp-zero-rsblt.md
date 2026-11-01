# An integer absolute value is `cmp #0; rsblt` with the ABS macro, `cmp #-1; rsble` with abs()

Family: 4.7

**Symptom:** an `int` absolute value compared with a constant is `cmp rN, #0; it lt; rsblt rN, rN, #0` in the
original and `cmp.w rN, #-1; it le; rsble rN, rN, #0` in ours (or a `mov.w r0, #-1; cmp r5, r0` pair, two bytes
longer), and the DWARF lists no inlined call on the line.

**Try:** the `ABS(x)` macro (`((x) < 0) ? -(x) : (x)`) instead of `abs()`: clang lowers the libc builtin to
`x > -1 ? x : -x`, the macro keeps the `< 0` test. `CTaskSimpleJetPack::ProcessControlInput`'s `ABS(nLookUpDown) >
64` and `ABS(nLookLeftRight) > 64` (the macro's tokens share the column of the `if(`'s condition).
