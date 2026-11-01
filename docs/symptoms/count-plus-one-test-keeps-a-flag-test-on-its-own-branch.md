# A count test written as `n + 1 < N` keeps the flag test before it on its own branch

Family: 4.2

**Symptom:** `if (flag && n < 31 && ...)` inside a loop: the original tests the flag first with its own `cbz` (and,
after a call, merges it into the call's test as `cmp r0, #1; itt eq; ldreq; cmpeq #1`), ours tests the count first
and the flag second (`cmp #0x1e; bgt; ldr; cmp r0, #1; bne`): the first SimplifyCFG folded the count test into the
flag's branch (`and i1`), InstCombine put the `icmp` first and CodeGenPrepare split it back in that order.

**Try:** a count test that computes `n + 1` (`nNoOfCollisions + 1 < 32`): at the first SimplifyCFG it has two bonus
instructions (load, add), one too many for `FoldBranchToCommonDest`, and once InstCombine rewrites it as `n < 31` the
`add` stays, CSE'd with the body's `nNoOfCollisions++`, and its second use still stops the fold. Both loops of
`CCollision::ProcessColModels`' first sphere loop then come out in the original's shape (unconfirmed spelling: any
test whose block computes the incremented count would do; the function doesn't match yet).
