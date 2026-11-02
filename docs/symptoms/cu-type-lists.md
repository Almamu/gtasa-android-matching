# A type the original's compile unit lists and ours doesn't

Family: 4.11

**Symptom:** the unit matches, but the original's CU has an enum or a full class definition ours lacks (or has
only as a declaration). Compare the full (non-declaration) class, struct, enum and union names of both CUs
(`llvm-dwarfdump --debug-info` of the original's CU, cut from the library's dump at its `DW_TAG_compile_unit`, against
`build/cc/<object>`): MobileMenu.cpp lacked `AssocGroupId`, `eRadioStations` and `eSaveTypes`.

**Try:** an enum no DIE refers to was emitted because the source used one of its enumerators in emitted code
(clang's `EmitDeclRefExprDbgValue` emits the enum type; a constant only in an array bound or another constant
expression doesn't): find the literal it replaces (`SaveGameStateType = 6` is `eNormalSave`, `station != 12` is
`RS_MP3`) and include the enum's header (`RadioStations.h`; the original's line-table file list names the headers
its DIEs come from). A class that is only a declaration in ours is emitted in full where the TU requires it
complete, also from an inline function that is never called (`&ms_aAnimBlocks[index]` in `AnimManager.h`): include
the header that does (`AssocGroupId` came in as `CAnimBlock::m_firstAssocGroup` once MobileMenu.cpp included
`AnimManager.h`; the 30 original CUs with a full `CCutsceneMgr` all have full `CAnimBlendAssocGroup`/`CAnimBlock`,
PointLights.cpp has `CCutsceneMgr` without them, so `CutsceneMgr.h` itself doesn't include it). Code never changes.
