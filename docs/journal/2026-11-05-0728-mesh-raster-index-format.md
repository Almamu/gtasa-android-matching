# 2026-11-05: mesh raster and index format names (#295)

**Done**

- `bamesh.cpp`: `GetMeshPriority` names the packed raster byte's pixel-format mask and RGB888 value using the
  existing `rwRASTERFORMATPIXELFORMATMASK >> 8` and `rwRASTERFORMAT888 >> 8`. The mesh stream reader passes the
  existing `GL_UNSIGNED_SHORT` name to `emu_ArraysIndices` instead of `0x1403`. No headers or types change.
- Both originals' DWARF confirms `rwRASTERFORMAT888` 1536 (`0x600`) and `rwRASTERFORMATPIXELFORMATMASK` 3840
  (`0xf00`): armv7 DIEs `0x0000dd5f` / `0x0000dda1`, arm64 `0x0000dd79` / `0x0000ddbb`.
  `RwRasterGetFormatMacro` in `baraster.h` documents the byte's eight-bit packing. RGB8888 is a different value,
  1280, and is deliberately not used for the original's literal 6.
- NDK r15c's `GLES/gl.h` defines `GL_UNSIGNED_SHORT` as `0x1403`; `emu_ArraysIndices` takes `GLenum` and the
  source's `RxVertexIndex` is `RwUInt16`. Other already-matching callers use this same existing name.
- Windows NDK r15c whole-unit checks match 15/15 functions on both ABIs: 2,156/2,156 bytes armv7 and
  3,184/3,184 bytes arm64. Independently compiled before/after objects have byte-identical allocated sections
  (four armv7, three arm64) and identical resolved relocation targets, offsets, types and addends (90 armv7,
  81 arm64). clang-format 21.1.8 and `git diff --check` pass.

**Integration pending**

- This pass starts from clean upstream `9cc51aaf`. The native collaborator-branch PR remains draft until trusted
  CI passes formatting and both complete source/piece library comparisons.

**Next**

- #295 remains open for other material/mesh literals. No new names or enum values were introduced.
