# A cbz skips two calls: the second call belongs inside the null test

Family: 4.2

**Symptom:** ours has `cmp r0, #0; it ne; blne Foo` and then an unconditional call; the original has `cbz r0, next`
over both calls (and, for the last copy, a `beq` to the function's end and a tail-merged call elsewhere), a few bytes
shorter overall. The line table puts the second call one tab deeper than ours.

**Try:** both calls in the `if`'s block: `if (fxSysPtr) { fxSysPtr->PlayAndKill(); pPed->m_PedAudioEntity.AddAudioEvent(...); }`
(`CTaskSimpleSwim::ProcessEffects`: the splash sound only plays when the effect was created; a logic fix). Check the
target of a `cbz` before blaming if-conversion or tail merging.
