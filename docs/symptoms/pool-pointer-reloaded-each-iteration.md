# The original reloads a pool pointer on every loop iteration

**Symptom:** a pool loop in the original reloads `CPools::ms_p*Pool` (a GOT load and a dereference) at the top of
each iteration, where ours keeps the pool in a register.

**Try:** call `CPools::GetObjectPool()` (or the pool's accessor) inside the loop for both `GetSize()` and
`GetSlot(i)` instead of keeping a reference: when the loop body calls a function that may change the pool pointer,
clang has to reload it. `CPopulation::ConvertAllObjectsToDummyObjects` (the body calls `ConvertToDummyObject`).
