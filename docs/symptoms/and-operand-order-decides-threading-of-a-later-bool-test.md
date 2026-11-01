# The && operand order decides whether a later test of the same bool is threaded

Family: 4.2

**Symptom:** a bool local (`bPedIsOnScreen = pPed->GetIsOnScreen()`) is tested in an `&&` and again a few lines
later (`if (bPedIsOnScreen == true)`); ours threads the second test into the first (the on-screen path jumps straight
to the second test's body and the flag set between them is threaded too), the original keeps both tests and the flag
as a value tested after them (16 bytes more, `CPopulation::ManagePed`).

**Try:** put the bool second. `if (CTimer::GetTimeInMilliseconds() > pPed->DontUseSmallerRemovalRange &&
!bPedIsOnScreen)` matches; written `!bPedIsOnScreen && ...` the second test is threaded. The machine code tests the
bool first either way, and that branch carries the `&&`'s column (81, the member load at 54): the column says which
operand is written first even when the code doesn't. Presumably (**unconfirmed**; check with
`-mllvm -print-after-all`) SimplifyCFG folds the cheap second operand into one `and` branch, which jump threading
can't see through, and CodeGenPrepare splits it again with the bool first.
