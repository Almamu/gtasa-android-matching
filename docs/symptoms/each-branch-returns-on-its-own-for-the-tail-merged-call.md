# Each branch returns on its own, which decides where a tail-merged call goes

Family: 4.2

**Symptom:** Two branches end in the same call, `AudioEngine.ReportCollision(..., fImpulseMagnitude / x, ...); return
true;`, and the branch folder tail-merges the two calls. The instructions match, but the argument set-up is scheduled
differently in each branch. The original divides early in one branch and late in the other, and ours does the
opposite. The post-RA scheduler gives the divide a latency edge to the region exit only in the block that falls
through into the merged tail. It gives none in the block that ends with `b`, because successor live-ins don't count
after a barrier. `BranchFolder::TryTailMergeBlocks` puts the tail after the predecessor that falls through into the
common successor (or the cheapest one), so which block falls through depends on how the returns are laid out.

**Try:** Put a `return false;` at the end of each branch: `if (a) { ...; if (c) { ...; return true; } return false; }
else { ...; if (c) { ...; return true; } return false; }`, not one shared `return false;` after the `if`/`else`.
`CPhysical::ApplyCollision(CEntity *, CColPoint &, float &)` and `ApplyCollisionAlt` (Physical.cpp, #1259) matched
this way. A `return false;` in only one of the branches, or `!flag` with the branches swapped, did not. To find the
block, use `tools/cc-debug.sh ... -mllvm -debug-only=post-RA-sched` (look for `ExitSU` on the divide), or compile with
`-mllvm -post-RA-scheduler=false`.
