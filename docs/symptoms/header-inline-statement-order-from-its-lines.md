# An inline's statement order from its header lines

Family: 4.4

**Symptom:** a function calls `sinf` before `cosf` (or stores a matrix in another order) where ours, through the
same inline, calls them the other way round; another user of the inline matches.

**Try:** order the inline's statements by the header lines its inlined copies leave (`tools/lines.py` on the user:
`Vehicle.h:986` ... `994`). `CVehicle::SetMatrixForOrientation` sets `xx = Sin`, `yx = -Cos`, `zx`, `xy = Cos`,
`yy = Sin`, `zy`, `xz`, `yz`, `zz` in that order (lines 986-994); with it `CPlane::DoPlaneGenerationAndRemoval`'s
plane branch calls `sinf` first as the original does (idiff 0.88 to 0.91), and `CHeli::GenerateHeli` (whose copy
calls `cosf` first, for a reason not looked into) still matches.
