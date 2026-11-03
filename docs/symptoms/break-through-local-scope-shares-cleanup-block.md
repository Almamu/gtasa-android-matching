# Breaks out of a local's scope share a cleanup block

Family: 4.9

**Symptom:** The code is the same except for one spill reload. The original reloads a loop-invariant value
between a `cmp` and the `beq` that leaves the loop. Ours reloads it later, in the loop latch, and the test becomes
`cbz`. Several `break`s leave the loop to the same failure code.

**Try:** Move the address-taken locals (`RwV2d tmpV2d; RwV3d tmpV3d;`) to the scope `tools/locals.py`'s
declaration lines give them. Here that is the top of the loop body, not inside an `if`. Breaks that leave such a
scope go through one `lifetime.end` cleanup block. CodeGenPrepare keeps that block, so the failure edges share one
block (one edge bundle) at register allocation. `RtTileRender` (#1249) matched this way. `dwcmp --scopes` didn't
flag the old scope.
