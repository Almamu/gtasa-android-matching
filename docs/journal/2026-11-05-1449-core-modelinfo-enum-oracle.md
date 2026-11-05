# 2026-11-05: Code/Core and ModelInfo intent: each unit's enums against its compile unit

**Done** (PRs #2197 and this one; issues #1593, #1594, #1598, #1615, #1585, #1606): listed each unit's enum types
in the original's compile unit and in our object, and moved each unit toward the original's list: literals named
where the original's CU has the enum (`COLLTYPE1-4` and `CFileObjectInstance::FLAG_*` in FileLoader,
`CVehicleAnimGroup::GET_IN...` and `RT_AIR...` added to their headers as the DWARF has them, the camera modes, the
popcycle dimensions, the surface types in `CTempColModels::Initialise`, ...), and our own "names ours" enums the
original's CUs lack (`MODELID_*`, `NUM_MODEL_INFOS`, `NUM_PED_COL_SPHERES`, `COMPRULE_*`) turned into defines.
`Init_overlay.cpp`'s HUD sprite table is the DWARF's `sFilename WeaponFilenames[6]`, not `const char *[6][2]`.

**Learned**
- Slicing one CU out of `llvm-dwarfdump --debug-info lib/armeabi-v7a/libGTASA.so` (3.5 s, 525 MB of text) works
  better than the split pieces: a piece's `.debug_info` can't be parsed on its own (its abbreviation offsets point
  into the whole `.debug_abbrev`). CU names use backslashes (`..\Core\FileLoader.cpp`); match on the base name.
- `tools/dwcmp.py --inlined` also catches inlined accessors the original doesn't have (`GetType`, `SetStatus`,
  `GetIsTypeVehicle`, `CMaths::Min` for a `MIN`): the original read `m_info.nType` directly in `Entity.cpp`.
- `CPopCycle::Initialise`'s counters (the DWARF's names) are the other way round from what they count: `Time` runs
  over the 20 zone types and `Zone` over the 12 times of day.

**Next**
- `Streaming.h`'s `STREAMING_NOTLOADED...` are the DWARF's `STRINFO_NOTLOADED, STRINFO_LOADED,
  STRINFO_LOADREQUESTED, STRINFO_LOADING, STRINFO_LOADING_LARGEFILE`: every unit inlining `HasModelLoaded` carries
  our names. `ABORT_PRIORITY_*` is an enum in the original's CUs, not in ours.
- `Camera.h` lacks the DWARF's `MOVIECAM0...NOT_IN_OBBE_MODE_YET` (Camera.h:66), `FRUSTUM_*`; `hud.h` lacks
  `HUD_FIST...HUD_END`; the open PRs touching those headers should land first. `Camera.cpp` (#1590) has ~30 enums
  its CU names and ours doesn't; `Stats.cpp` (#1601) waits for #2117's stat enums.
