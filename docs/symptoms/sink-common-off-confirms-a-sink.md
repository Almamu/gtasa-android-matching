# Confirming that a SimplifyCFG sink is the only difference

Family: 4.11

**Symptom:** the original keeps a computation in each arm of an if/else chain (three DotProducts ending in their own
`vadd`/`vsub` and `b`), ours computes the shared last term once after the join (one load, fmul and fadd with a phi
for each operand).

**Check:** compile with `-mllvm -simplifycfg-sink-common=false` (`tools/cc-debug.sh`, or `tools/cc.sh`) and compare.
If the function then matches, the sink (`SinkThenElseCodeToEnd`, `-debug-only=simplifycfg` prints `SINK:` lines) is
the only difference and the source has to stop it (different last instructions in one arm, more than one
conditional predecessor of the join, or a value used twice). The flag changes other functions, so it is a
diagnostic, never a fix. In `CCollisionEventScanner::ScanForCollisionEvents` (`PedIntelligence.cpp`) the
function matches with it; what stopped the sink in the original isn't known yet.
