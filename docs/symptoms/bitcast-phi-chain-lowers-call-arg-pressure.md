# Stack-argument stores paired around a conversion, from a cast phi chain

Family: 4.9

**Symptom:** a call with stack arguments and a float-to-integer argument (`vcvt.u32.f32`, `VTOUIZS`) is the same size,
but ours converts first and pairs the stack stores into `strd`s where the original stores one argument, converts, then
stores the rest (`str [sp,#c]; vcvt; str [sp,#8]; strd [sp]`). Only the stores' order and pairing differ.

**Try:** count the GPR values live across the stores, then look for a pointer that reaches the call through a second
SSA value. `VTOUIZS` has no pattern, so TableGen marks it `UnmodeledSideEffects` (`ARMGenInstrInfo.inc`): the pre-RA
load/store optimiser won't move stores across it and the machine scheduler orders memory around it, so its place in
the SelectionDAG schedule decides the pairing. The hybrid list scheduler (`-debug-only=pre-RA-sched`) prefers the
deeper node (the stores, chained after `ADJCALLSTACKDOWN`) unless a store is "high pressure": with one more GPR live
(8 of 9) the weapon-type store loses to the `vcvt`. In `CTaskComplexSeekEntity<T>::ControlSubTask`
(`src/Code/Task/TaskSeekEntity.h`) the missing GPR was the boat pointer: written as one `if (pBoatStandingOn)` check
after both branches, InstCombine's `optimizeBitCastFromPhi` gave the call's `CEntity *` cast its own phi chain (the
incoming loads had one use each), so the call took a vreg of its own and the matrix base's vreg died early; with each
branch casting and checking its own `pVehicleStandingOn` (the DWARF's one copy is in the else-if, two lines after its
condition) both uses share one vreg. IR surgery checks it: make the call use the other phi (or keep any value live
across the call) and see whether the stores reorder.
