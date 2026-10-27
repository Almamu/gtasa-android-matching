**Symptom:** a position written back with `SetPosition` is copied in integer registers in the original (`ldrd r6,
r9, [sp]`, `str r6, [r0, #0x30]`) and kept in `s` registers in ours, with an extra `vldr`/`vstr` pair per path.

**Try:** start from a whole-vector copy and change only the component that differs: `CVector pedPos =
pPed->GetPosition(); float pedZ = pedPos.z; if (...) pedPos = mat * offset; pedPos.z = pedZ;
pPed->SetPosition(pedPos);` (`CTaskInteriorSitInChair::ProcessPed`, the DWARF's `pedPos`/`pedZ` locals), not
`SetPosition(CVector(pedPos.x, pedPos.y, pedZ))`.
