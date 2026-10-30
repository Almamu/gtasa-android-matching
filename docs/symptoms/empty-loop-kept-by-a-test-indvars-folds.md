# An empty loop survives in the original

Family: 4.5

**Symptom:** the original keeps a loop with an empty body (a counter, a compare against the bound, a branch back),
nested in another loop, often in a debug function whose lines are almost all missing from the line table; ours
deletes both loops. An empty body, a dead counter or an inner empty loop are all deleted too.

**Try:** give the body a side effect behind a test that only IndVars proves false, such as `if (Node < 0)` on the
loop's own counter. LoopDeletion runs when the call is still there, so the loop stays; the later InstCombine and
SimplifyCFG drop the dead block and leave the empty loop. Tests that IPSCCP folds (a counter that is only ever 0)
or a non-const static flag (GlobalOpt) go too early. Check the DWARF: locals assigned only in the dead block have
no location, and one changed only there is a constant. `CPathFind::CheckGrid` (a `FAKEMATCH`: the original's
compiled-out checks are unknown).
