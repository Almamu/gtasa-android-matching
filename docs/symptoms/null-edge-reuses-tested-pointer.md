# A null edge goes through the later null test instead of jumping past it

Family: 4.2

**Symptom:** a pointer local is set in some branches and tested afterwards (`if (seek_entity) ...`). On the path
where an inner getter returned null, the original branches (`cbz r6`) to the shared `cmp r6, #0`, and the phi carries
the getter's own (null) register. Ours jumps straight to the exit and skips the test, because its phi gets a constant
`NULL` and jump threading folds it.

**Try:** assign the getter's result to the local before testing it, then overwrite it:
`seek_entity = pTaskEnterCar->GetTargetVehicle(); if (seek_entity) seek_entity = pTaskEnterCar->GetTargetVehicle()->pDriver;`.
The phi then carries the tested value, not a constant. `CEventHandler::ComputeBuildingCollisionResponse` matched
this way. The DWARF put the inlined `GetTargetVehicle` on the line before the `if`, which points to the separate
assignment. `if (GetTargetVehicle())` and a `?:` didn't match. This is the opposite of the §4 row where the original
writes a fresh zero (`SortPolygons`).
