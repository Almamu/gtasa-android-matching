# An argument is set up for a callee that never reads it

Family: 4.4

**Symptom:** the original passes an argument (`add r1, sp, #0x10` for a `const CVector &`) to a function of the same
unit whose body never reads that parameter, while ours passes `undef` (no setup, so the call site is a few bytes
shorter and the scheduling around it moves). In `CCam::Process`, the calls to `Process_1stPerson` and
`Process_1rstPersonPedOnPC` got `ThisCamsTarget` in the original, but not their unused `SpeedVar`/`SpeedVarDesired`.

**Try:** dead argument elimination replaces an external function's argument at its call sites only when the
parameter has no use at all *when the pass runs* (`RemoveDeadArgumentsFromCallers`, early in the module pipeline,
before the inliner; it's not transitive: passing the parameter on to another callee counts as a use until that
callee is processed, in module order). So the original's callee read the parameter in a way only removed later: a
copy into a local that escapes into a not-yet-inlined call, or into a dead local. `TargetCoors = ThisCamsTarget;`
(both functions have a `TargetCoors` without a location in the DWARF) brought the setup back and kept both callees
matching. Add a comment saying the exact statement is inferred.
