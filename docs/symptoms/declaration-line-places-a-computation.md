# A computation inside the `if` that uses it, where the original computes it before

Family: 4.3

**Symptom:** a function a few dozen bytes short or long, with registers and spills different throughout, and one
vector computation sitting inside a branch in ours.

**Try:** check the local's declaration line in `tools/locals.py`: when it's before the `if`, compute it there.
`CVehicle::DoVehicleLights`: `CVector lightPos = GetPosition() - 4.0f * matVehicle.GetForward();` is declared at
11054, before the test at 11055; moving it out of the brake test fixed 36 bytes. Also check inlined functions defined
in the same `.cpp`: `tools/locals.py` can miss them (`GetVehicleAppearance` in `DoSunGlare`: a line-table line far
from the function is the sign; `llvm-dwarfdump --debug-info=<subprogram offset> --show-children` lists them).
