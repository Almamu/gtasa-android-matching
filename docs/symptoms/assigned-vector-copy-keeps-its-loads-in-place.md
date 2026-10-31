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
