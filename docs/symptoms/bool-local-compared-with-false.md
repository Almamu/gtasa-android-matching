# Bool local compared with `false`

Family: 4.8

**Symptom:** a `bool` local set on some paths and tested as `x == C && !flag` comes out as `cmp; it ne; movne; orrs`
with extra jump threading, where the original has `eor rT, rState, #C; orrs rT, rFlag`.

**Try:** write the test as `flag == false` at every use (`CCamera::UpdateTargetEntity`'s `bTargetCarIsLocked`, both
tests). With `!flag` InstCombine shrinks the flag to an `i1`; compared with `false` it stays a byte and folds into
`((state ^ C) | flag) != 0`, which also stops the jump threading. A `Bool8` local gives the same code but
contradicts the DWARF's `bool`.
