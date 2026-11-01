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

To check one sink without the flag's side effects, edit the IR instead: emit it with `-S -emit-llvm -Xclang
-disable-llvm-passes`, give one of the arms' last instructions a harmless difference (a store's `align 4` to
`align 8`), and compile it with `tools/cc.sh --c f.ll f.o`. `CWeather::Update` (`weather.cpp`) matched that way.

The sink only has to be stopped where it happens: once a later pass makes the arms' last instructions differ for good
(InstCombine rewriting a `-1.0f *` arm's last `fadd` into an `fsub`), no later SimplifyCFG sinks them. Anything that
makes one arm's last instruction differ at that run, or keeps an extra unconditional predecessor in the join until
then, is enough. `ScanForCollisionEvents` builds from `src/` with a `__builtin_assume` after one arm (FAKEMATCH,
cleanup #1126).
