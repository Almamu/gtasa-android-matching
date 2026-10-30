# The function returns a test's own value after a merged early-return check

Family: 4.2

**Symptom:** the original computes two compares into registers (`moveq r1, #1`, `moveq r0, #1`, `orrs r0, r1`),
then `it eq; cmpeq.w r8, #0; bne` to a return that returns `r0` as is: when only the third test (`r8`) holds, the
function returns 0. A draft with `if ((a == b) | (a == 0) || c) return true;` gets `cmp; it ne; cmpne` and a
constant 1 instead.

**Try:** two early returns with different constants, `if (a == b || a == 0) return true; if (c) return false;`.
SimplifyCFG merges both into one return block whose phi is the first condition, and folds the branches into one
`or`. `CPlayerPed::DoesPlayerWantNewWeapon` (#160) matched this way (the `||` sits at the column of the `orrs`).
