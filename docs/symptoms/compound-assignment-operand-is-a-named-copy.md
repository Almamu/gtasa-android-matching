# The operand of an inlined `+=` is a named copy, not the reference

Family: 4.11

**Symptom:** `dwcmp --loclists` shows the `v` of an inlined `CVector::operator+=` with a location in ours (the
register holding `GetPosition()`'s pointer) and none in the original, and the original's line table puts the
`GetPosition()` load on the line before the `+=` (its column the `=` of an assignment). A DWARF local of the type
has `[no location]`. The function is the same size with a few instructions scheduled differently.

**Try:** copy into that local on its own line, then add it: `vecPositionOfCar = vehicle.GetPosition();
vecPositionToRunAnim += vecPositionOfCar;`. SROA splits the copy, so `v` (the local's address) has no location, as
in the original. In `CCarEnterExit::GetPositionToOpenCarDoor` (#1315) it made every instruction align (registers
are left).
