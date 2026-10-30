# `== false` instead of `!` keeps a separate return for an and of two bools

Family: 4.8

**Symptom:** `if (a == b) { ...; return bIsPlayer && !bIsOtherPlayer; } return CEvent::TakesPriorityOver(e);`
matches on the first path, but the second path's inlined `x >= y` comes out as `mov r1, r0; movs r0, #0; cmp r5,
r1; movge r0, #1` where the original has `movs r1, #0; cmp r5, r0; movge r1, #1; mov r0, r1` (the last `mov` on the
closing brace's line). An IR edit shows the original's first path returns on its own, so the second path's value
isn't coalesced into the shared return phi. `if (a && !b) return true; return false;` splits the returns but turns
the first path into `!(!a | b)` (`orrs; eor`), because clang branches on `!b` by swapping the targets.

**Try:** `if (bIsPlayer && bIsOtherPlayer == false) return true; return false;`. The `&&` column (16 at two tabs,
`if(`) shows an `if`, and `== false` isn't folded into a target swap, so the `and` survives and the returns stay
apart. `CEventGunShot::TakesPriorityOver` and `CEventAcquaintancePed::TakesPriorityOver` matched.
