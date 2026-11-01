# Temporaries from a combined expression shift the locals and every spill slot

Family: 4.9

**Symptom:** a big function is the right size, but most spill slots sit 4 or 8 bytes off, a few aggregate locals
(`DW_OP_breg13 SP+N` in the DWARF) sit elsewhere in the frame and the register allocation differs here and there.
The optimised IR (`-S -emit-llvm`) has `%ref.tmp` allocas the original doesn't need: they come before later locals in
frame-index order, and stack colouring merges the later locals into them, so their offsets change.

**Try:** split the expression the way the line table and the frame say. `CPlane::ProcessFlyingCarStuff`:
`vecSmokePosn = *m_pMat * CVector(RwFrameGetMatrix(...)->pos)` made two 12-byte temporaries; the original has line
816 with only the inlined `CVector(const RwV3d &)` and line 817 with the `CMatrix * CVector` call reading
`vecSmokePosn`'s own slot, so `vecSmokePosn = CVector(...); vecSmokePosn = GetMatrix() * vecSmokePosn;`. That put
`fxMults`/`velAdd` at the original's SP+96/SP+84 and fixed the spill slots (idiff 0.85 to 0.97).
