# A virtual function sits right after the destructor that inlines it

Family: 4.10

**Symptom:** every function matches but `make` differs in function order: the original places `DeleteRwObject` right
after `CVehicle::~CVehicle` (base-object destructor), which inlines it; ours keeps it at its definition.

**Try:** a qualified call, `CVehicle::DeleteRwObject();`. An unqualified call in a destructor is a virtual call that
LLVM devirtualises and inlines later, so clang never declares the function there; a qualified call does, and the
function takes that place in the module (first reference). The same unit's `RemoveVehicleUpgrade` needed
`if (replacement) RemoveReplacementUpgrade(id); else RemoveUpgrade(id);` (the other way round in the draft) so that
`RemoveReplacementUpgrade` is referenced first. `src/Code/Vehicles/Vehicle.cpp`.
