# Pointer fix-ups written as byte pointers make a callee cheap enough to inline

Family: 4.4

**Symptom:** a same-unit callee that the original calls out of line (`blx` through the PLT) is inlined into its
callers in ours, though the callee itself matches. `tools/cc.sh ... -Rpass-analysis=inline` shows the call just
under the threshold (`cost=210 (threshold=225)`).

**Try:** the shape of an inlined helper's pointer arithmetic. `MoveGeometryMemory` (inlined into
`TidyUpModelInfo2`) relocates the geometry's pointers by the distance the block moved. Written with byte pointers,
`(RpTriangle *)((uint8 *)p->triangles + offset)` with `offset = (uint8 *)pNew - (uint8 *)pOld`, it costs 210 and
`TidyUpModelInfo2` gets inlined into `CGame::TidyUpMemory` and `ProcessTidyUpMemory`. Written as integers,
`(RpTriangle *)((int32)p->triangles + offset)` with `offset = (int32)pNew - (int32)pOld` (the DWARF's `offset` is
an `int32`), the same machine code costs more (the `ptrtoint`/`inttoptr` pairs count) and all four calls stay calls,
as in the original (`Code/Core/Game.cpp`).

- Check the remark before and after: a `noinline` attribute would match too, but it's a FAKEMATCH.
