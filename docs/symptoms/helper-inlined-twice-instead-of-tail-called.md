**Symptom:** a small `switch` that calls a helper with a different constant in each case comes out much longer in
ours: the helper is inlined into each case, while the original tail-calls it once (`b` to it with the argument in a
register).

**Try:** assign each case's result to a local and return it after the `switch`
(`CTaskComplexWalkAlongsidePed::CreateNextSubTask`: `pSubTask = CreateSubTask(...); break;`). Picking the argument
in the cases and calling once (`subTaskType = ...`) gave the single call but another default path.
