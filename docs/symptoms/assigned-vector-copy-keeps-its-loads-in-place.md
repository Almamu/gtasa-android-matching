# A vector copy's ldm scheduled after the following loads

Family: 4.9

**Symptom:** after a `CrossProduct` (an sret call), the original copies the result with `ldm`/`stm` right after the
call, ahead of the next statement's float loads; ours (component copies from a vector initialised by the call,
`CVector up = CrossProduct(...); m.xz = up.x; ...`) has the same instructions but schedules the `ldm` after those
loads. Making the copy's loads `volatile`, or an empty `__asm__` memory barrier after them, puts them back.

**Try:** the DWARF's shape: a vector declared on its own line and assigned from the call, then copied component by
component (`CVector ThirdVec; ... ThirdVec = CrossProduct(Matrix.GetRight(), Matrix.GetForward()); Matrix.xz =
ThirdVec.x; Matrix.yz = ThirdVec.y; Matrix.zz = ThirdVec.z;`), in
`CCompressedMatrixNotAligned::DecompressIntoFullMatrix`. The line table shows it: the `ldm` on the assignment's `=`,
the `stm` on the first component copy's `=`, the other two copies' lines with no code.

**Also:** the same shape can decide code far from the copy. In `CVehicleRecording::RestoreInfoForCar` (record.cpp,
`RestoreInfoForMatrix` inlined at its top), `CVector ThirdVec = CrossProduct(...)` left the bitfield store at the
end (`m_nVehicleFlags.bIsHandbrakeOn`, an i64 read-modify-write) with only its low word stored: 424 bytes against 436,
where the original also stores the unchanged high word. No spelling of the bitfield statement changed it; the IR
showed it depends only on where the flags load sits relative to the stores before it (SelectionDAG node order), so
an unrelated statement's IR shape can decide it. Declaring `CVector ThirdVec;` at the top (the DWARF's declaration
line, 902) and assigning it at 912 (the `ldm` on the `=`, column 11) matched both `RestoreInfoForCar` and
`InterpolateInfoForCar` (which inlines the same helper). Check the inlined helpers' DWARF locals (`tools/locals.py`
lists them under the inlined call) when a function's difference doesn't move with its own statements.
