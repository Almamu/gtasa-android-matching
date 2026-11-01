# Set/clear pairs on one flag word in two branches merge only in clear-then-set order

Family: 4.3

**Symptom:** both branches of an `if` update the same flag word with one bit set and another cleared, and the
original merges them into one tail: `ldr; bic rX, rX, #(A|B); orrs rX, rC; str` with `rC` = A or B per branch. Ours
sinks them too but keeps two varying constants (`orrs` with one, `ands` with the other's inverted mask).

**Try:** in the branch the DWARF doesn't describe (its inlined calls were merged away), write the clear before the
set (`ClearFlag(4); SetFlag(16);`). `(f & ~4) | 16` has its mask widened to `~0x14` by demanded bits, and InstCombine
turns the other branch's `(f | 4) & ~16` into `(f & ~0x14) | 4` (`OptAndOp`), so both have the same shape and
SimplifyCFG merges them with one phi. Set-then-clear in both branches sinks early as two phis
(`CTaskSimpleUseGun::AimGun`, the `CPedIK` flags 4 and 16).
