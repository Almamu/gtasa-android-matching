# A conditional classification keeps the shared return block in place

Family: 4.2

**Symptom:** a same-size function puts its shared failure return at the end,
where the original places it after an early state test. Its pain/interrupt check
also tests the special context before classifying pain. Branch-weight changes
move the return but leave the later code different (`AddSayEvent`, 1464 bytes).

**Try:** express the dispatch as `IsGlobalContextPain(ctx) ? ctx != 358 :
IsGlobalContextImportantForInterupting(ctx)`. The pain and interrupt sets are
disjoint, making this equivalent to the draft's `(IsPain(ctx) && ctx != 358) ||
IsImportant(ctx)` here. The conditional expression matches all 1464 bytes under
both Linux and Windows NDK r15c, including the return after GameState. It also
fits the original's line 252 (pain and special-context tests) followed by 253
(interrupt test). An inverted nested if matches the bytes too, but moves the
special-context comparison after the interrupt test in source; preserve the
recorded test order when choosing the form.
