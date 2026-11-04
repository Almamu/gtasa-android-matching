# arm64's widened loop counter shows that a compiled-out body indexed with it

Family: 4.5

**Symptom:** an empty loop that the original keeps (its body compiled to nothing, so armv7 shows only the counter and
the bound) matches on armv7 with any stand-in body, but on arm64 the original's counter is 64 bits wide (`ldrsw`/
`sxtw` on the bound, `x` registers for the counter, a 64-bit compare) where ours stays 32-bit.

**Try:** give the stand-in a use of the counter as an array index (`pNodes[Region][Node]`): IndVars widens a counter
that has a `sext` user, and it does so before the dead body is folded away, so the widening survives the empty loop.
`CPathFind::CheckGrid` (#697) matched on both builds this way; nothing else of the body is recoverable.
