# Both arms of an `if`/`else if` jump to one shared store where the original has one per arm

Family: 4.3

**Symptom:** two arms that end with the same global store (`X = y;`) share one copy of it in ours (one GOT address,
the other arm branches into the middle of the first, tail-merged further up); the original keeps a store in each
arm, each with its own `ldr`/`add pc`, and only the final `ldr; vstr` is tail-merged. Ours is a few bytes shorter.

**Try:** SimplifyCFG's `SinkThenElseCodeToEnd` sinks the arms' common trailing instructions into a `.sink.split`
block whenever the join has at least two unconditional predecessors ending the same way and at most one conditional
one (the `else if`'s false edge); the first SimplifyCFG already does it on the unoptimised `load; store` pair. The
original's join must have had a second conditional predecessor or a predecessor without the store. In `CWeather::Update`'s heat haze fade
in/out (`HeatHazeFXControl = fHeatHaze`) the source that did it is still unknown: a separate `if` instead of
`else if` stops the sinking but loses the threading of the fade-in path past the fade-out test (4788 bytes for
4784), a local assignment after one store or an inline no-op call only delays the sinking to a later SimplifyCFG
(there are five before GVN), and every `||`/`&&`/`== true` form of the test still sinks. Giving one of the two
stores `align 8` in the `-disable-llvm-passes` IR (`-S -emit-llvm`, edit, `tools/cc.sh --c f.ll f.o`) stops the
sinking at every run and matches the whole function, which confirms the sink is the only difference; GVN then PREs
the join's `HeatHazeFXControl` load into the split no-fade edge, as in the original. The unit builds from `src/`
with a `__builtin_assume(hCurrent < hEnd)` after the fade-in store (an `llvm.assume` leaves no code, BasicAA treats
it as touching no memory, and the call makes the arm's last instruction differ): a FAKEMATCH, cleanup issue #1087.
