# Measuring a caller while its callees are empty or weak stubs

Family: 4.4

**Symptom:** a draft looks far off (a missing call, arguments not computed, values reloaded after every call) while
the unit's other functions are still stubs, and comes right once they have bodies.

**Try:** measure in a test copy whose remaining empty stubs are `__attribute__((noinline, weak))` and use their
arguments (the §4.4 row), but not for a callee the original only reads memory in: a `weak` body can be replaced at
link time, so clang can't infer `readonly` and reloads everything after each call.
`CAEVehicleAudioEntity::ProcessPlayerVehicleEngine` keeps three floats in `d8`-`d11` across its
`GetFreqForPlayerEngineSound` calls (which only read memory and call `sinf`): with the callee a weak stub, 0.69 of
it aligned; with a read-only, `noinline`, non-weak test body, 0.93. Also, an inline callee's shape can change its
callers even when the callee matches on its own: `GetAccelAndBrake` matched as an if/else, but `ProcessPlayerProp`
(which inlines it) only matched with it written as two early returns (its zero stores have line 0 in the original,
merged from two sites).
