# A path that skips the next null test is an `else if`

Family: 4.2

**Symptom:** after `if (a) a->X();`, the original's path through `a->X()` jumps past the test of the next
`if (b)`, straight to the statement after it; the draft tests `b` on both paths. Other signs: the next statement's
operands are computed twice in the original (once inside `if (b)`, predicated, once after), because GVN's PRE has no
dominating copy to reuse.

**Try:** `if (a) a->X(); else if (b) b->Y(...);` (the column of `b`'s test is an `else if (` one's).
`CEventHandler::ComputePedCollisionWithPlayerResponse`'s gang-follower bodies:
`if (pTaskAvoidPed) SetQuitFlag(); else if (pTaskGoTo) pTaskGoTo->SetTargetRadius(fDist + 0.1f);`. A logic fix.
