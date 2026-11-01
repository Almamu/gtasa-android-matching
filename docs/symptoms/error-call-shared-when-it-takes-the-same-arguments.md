# Two error calls shared in the original, and a loop counter in an argument register

Family: 4.4

**Symptom:** two error paths that call the same function (RenderWare's `_rwerror` through `RWERROR`) end in one shared
`blx` in the original (one block loads its arguments and branches into the other's call), while ours has a call in
each, and the block layout around the function's tail differs. Often a loop counter also sits in an argument register
(r2, r3) in the original for the whole loop, in another register in ours.

**Try:** give the calls the same number of arguments: the one with fewer probably passed the counter too. The calls
stay separate in the IR; it's codegen's tail merging (BranchFolder) that shares them, and it only counts two call
instructions as a common tail when they're identical, implicit uses of the argument registers included: a 2-argument
`bl` (r0, r1) doesn't match a 3-argument one (r0-r2). Once the counter is the extra argument, the register allocator
also keeps it in that register for the loop. `_PropagateDependenciesAndKillDeadPaths` (inlined into
`_rxChaseDependencies`, `src/RWMBR/SDK/src/pipe/p2/p2dep.cpp`): `RWERROR((E_RX_DEP_NULLCLUSTERDEF,
node->nodeDef->name, j))` shares the duplicate-cluster error's call and puts j in r2.
