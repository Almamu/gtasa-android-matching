# arm64's merged stores show the statement order armv7 hid

Family: 4.3

**Symptom:** two neighbouring pointer (or int) stores come out in the other order on arm64, or arm64 stores a run of
fields as one `stp`/`q` constant in another place, while armv7 matches either way.

**Try:** the line table's order for those statements (`tools/lines.py lib/arm64-v8a/libGTASA.so MANGLED --cols`):
`RwRasterCreate` (offsets before `depth`), `_rwFrameListInitialize` (`numFrames` before `frames`),
`RpHAnimHierarchyDestroy` (`pMatrixArray`, `pMatrixArrayUnaligned`, `pNodeInfo`), `HAnimConstructor`,
`RtAnimInterpolatorSetAnimCallBack` (`time` between callback and data), `RenderQueue::RenderQueue` (two statements,
not `a = b = c`). `RQTexture`'s constructor: the initialiser list on line 65 holds `width` to `format` and `target`,
the four modes are assigned in the body (line 67, one 16-byte constant on arm64). A value loaded into a local the
DWARF lists before a call (`_rwResourcesOpen`'s `arenaSize`) is a separate statement.
