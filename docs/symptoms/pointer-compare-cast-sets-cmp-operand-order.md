# A pointer compare's operands the other way round

Family: 4.9

**Symptom:** everything matches but one compare of two pointers: ours `cmp sl, r0`, the original `cmp r0, sl`
(the call result first), here a `CPed *` from a call against a `CEntity *` local.

**Try:** cast the other operand to the first one's type (`pPed == (CPed *)pTargetEnt` instead of the implicit
upcast `pPed == pTargetEnt`). The upcast emits a bitcast on `pPed`, which changes how InstCombine orders the
`icmp` operands. `CPlayerPed::ProcessGroupBehaviour` (#160) matched; the columns (`&&` at 12, `==` at 20 on
`if(pPed && pPed == ...)`) can't tell the cast apart, so it's a plausible source form rather than a confirmed one.
