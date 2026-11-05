# A `?:` argument against an `if`/`else` that calls in both arms

Family: 4.4

**Symptom:** arm64 only: around an inlined member call whose argument is a choice (`AddNewEnt(b ? NULL : p)`), the
original materialises the element size of the object's address (`mov w11, #0x18`) before the condition's `tst`, ours
after it; everything else (the `csel`, the stores) is the same. The condition has an `if`'s column in the line table
(the `if (` start plus four), not a call argument's.

**Try:** `if (b) obj.f(NULL); else obj.f(p);`: SimplifyCFG sinks the two calls' common code into the join with a
select, which leaves the address arithmetic ahead of the test. `CCollision::SphereCastVsEntity`'s six
`pCache[*pNumCacheEntries].AddNewEnt(...)` matched with it.
