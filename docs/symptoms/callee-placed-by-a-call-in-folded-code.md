# A function's place is set by a call in code that was folded away

Family: 4.10

**Symptom:** a function sits earlier in the unit's `.text` than ours puts it, and nothing that survives in the
original calls it there. `CIdleCam::IsItTimeForIdleCam` (which returns `false`) comes right before `CIdleCam::Init`
in the original, and `CIdleCam::SetTargetPlayer` between `ProcessIdleCamTicker` and `Run`.

**Try:** the module's function order is the order of first references, made while clang emits each body, before
any folding: a call in a block that a constant condition later removes still declares its callee there. Find the
body emitted just before the callee's slot whose source lines have a gap (`IdleCamGeneralProcess`'s lines
2574-2581 left no code) and put the call there: `if (IsItTimeForIdleCam()) ... else
g_InterestingEvents.SetActive(false);`, and `SetTargetPlayer()` inside `CIdleCam::Process`'s dead
`if (IsItTimeForIdleCam())` block before `Run()`. The code doesn't change; only the order does.
