# arm64 merges the two higher constant stores, ours the two lower

Family: 4.3

**Symptom:** three adjacent `float` constant stores (a vector's x, y, z); the arm64 original merges y with z
(`str wzr, [x0, #0x10]; stur x8, [x0, #0x14]`), ours always x with y (`str x8, [x0, #0x10]; str wzr, [x0, #0x18]`),
whatever the order of the three statements.

**Why:** DAGCombiner's `MergeConsecutiveStores` sorts the candidates by offset and merges from the lowest, so with
three `float` stores x always goes with y. A `float` store doesn't take an integer store as a candidate (an integer
store takes `float` constants), so when x is an `i32` store in the IR, a visit from y or z leaves it out and merges y
with z. Editing our optimised IR to `store i32 0` for x gives the original (`TestMatrix`, `fxManager.cpp`, both its
`up` and `at` blocks; armv7 also needed z before y there, which only moves which constant goes in r1 or r2).

**Try:** the IR first: every order of the stores (they don't change the merge) and each store as `i32` (a bitcast
pointer), on both builds. A store becomes `i32` in InstCombine when its value is a load whose only user is the store
(a copy, canonicalised to an integer load and store, then folded if the load is known), or from a 4-byte
`memset`/`memcpy`. `TestMatrix`'s source for it isn't known: it matches through `*(RwUInt32 *)&x = 0` as a FAKEMATCH
(#2034), which lists what was ruled out.
