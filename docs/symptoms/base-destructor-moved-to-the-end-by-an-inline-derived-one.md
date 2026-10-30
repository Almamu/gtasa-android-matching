# A base class's D1/D2 destructors come last in the unit

Family: 4.10

**Symptom:** every function matches, but `make` differs in `.text`: in the piece a class's D1/D2 destructors sit at the
very end of the unit's code (after every other function), while its D0 is in source position; ours emits D1/D2 at the
dtor's definition. In `TaskCar.o`, `CTaskComplexLeaveCar`, `CTaskSimpleCarDrive` and `CTaskComplexCarDriveMission`.

**Try:** a class derived from it whose destructor is inline and trivial (`virtual ~Derived() {}`) and whose vtable this
unit emits: with every virtual of the derived class inline (no key function), constructing it in the unit emits the
weak vtable, so its D2 is emitted at the end of the unit; clang replaces that D2 with the base's (same body) and
`applyReplacements` moves the base function to the replaced one's place, the end. The derived class's weak copies are
then discarded at link time (another unit's copies are kept), so the piece shows only the effect. TaskCar.cpp matched
once `CTaskSimpleCarDriveTimed`, `CTaskComplexCarDriveMissionFleeScene` and `CTaskComplexCarDriveMissionKillPed` got
every virtual inline in `TaskCar.h` (their weak copies are in `script10.o` and `EventHandler.o`), as
`CTaskComplexLeaveCarAndDie` already had. Check the whole binary's symbol table for weak copies of a derived class's
`Clone`/`GetTaskType`/destructor to find it.
