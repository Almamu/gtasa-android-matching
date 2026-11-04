# arm64: stores sunk into one block (or not) show an early return or a nested `if`

Family: 4.2

**Symptom:** armv7 matches; on arm64 the original stores a member once in a shared block (`mov w8, #4` or `mov w8,
wzr`, then `b` to one `strh w8, [x19, #0x12]`; or several `new` results then one `str x22, [x19, #0x40]`), where ours
stores in each branch and duplicates the tail (or the reverse: ours sinks every case's store into one, the original
keeps them apart). The line table puts the shared store at line 0 and the tests at columns that show their nesting.

**Try:** the block structure the columns give. SimplifyCFG only sinks the last instructions of a join's predecessors
when all its unconditional predecessors end with them and at most one predecessor is conditional, so which branches
share a join decides it. `CEventHandler::ComputeCreatePartnerTaskResponse`: `if (m_pPartner == NULL) { ... = NULL;
return; }` then a separate `if`/`else if` (both `if`s at column 6), so the two `new` stores share their own join.
`CTaskSimpleSwim::ProcessSwimAnims`: `if (pAnim) { if (cur == total) state = UNDERWATER; } else state = IDLE;` (the
inner test one tab deeper, column 9) for an `if (!pAnim) ... else if (...)`. Not yet found for
`ComputeDraggedOutCarResponse`, `ComputeVehicleDamageResponse` and `ComputePedEnteredVehicleResponse`
(EventHandler.cpp), which differ the same way.
