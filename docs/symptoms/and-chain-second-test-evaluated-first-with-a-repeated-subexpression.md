# An && chain whose second test comes first, with a value computed before both

Family: 4.2

**Symptom:** the original computes a difference (or another shared value) before an `&&` chain, then tests a cheap
part of it (`Abs(diff.z) < 5`) before the expensive one (`diff.MagnitudeSqr() < 300`); the draft only matches with
the value in a local the DWARF doesn't have, tests in the binary's order.

**Try:** the tests in the line table's order, each spelling its own expression: `tools/locals.py` shows where each
inlined helper was called. In `CTaskComplexGangLeader::ScanForStuff` (#603) `operator-` and `MagnitudeSqr` are
inlined at line 472 and `CMaths::Abs` at 475, so the source is
`if ((pVehicle->GetPosition() - pPed->GetPosition()).MagnitudeSqr() < 300.0f && CMaths::Abs(...z - ...z) < 5.0f)`
over two lines. The repeated positions are merged by GVN (their inlined copies leave no instructions, so no
DWARF entries) and the cheap compare is evaluated first; both the `.z` of a second difference and the difference of
the two `.z`s match.
