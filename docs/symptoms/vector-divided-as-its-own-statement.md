# Stick vector divided after it's built

Family: 4.11

**Symptom:** a `sqrt(x*x + y*y)` with the two products in the other order (`vmul s0, s20, s20` first in the original),
or the pad reads and the scaling in the wrong blocks. The DWARF lists an inlined `CVector2D::operator/=` (or
`operator=`) with its own `call_line`, apart from the line that reads the pad.

**Try:** build the vector from the raw values and divide it in a separate statement, as the inlined calls' lines say:
`CVector2D v = CVector2D(pPad->GetPedWalkLeftRight(), pPad->GetPedWalkUpDown()); v /= 128.0f;` instead of dividing
each argument (`CTaskSimplePlayerOnFoot::PlayerControlDucked`). When one `operator=`/`operator/=` copy serves two
paths (`PlayerControlZeldaWeapon`: one path enters with zeros), the source assigns in both arms of an `if`/`else`
and divides once after it.
