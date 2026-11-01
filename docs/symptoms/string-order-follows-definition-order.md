# Merged strings in another order while every function matches and `.text` is in order

Family: 4.10

**Symptom:** a unit moved to `src/` relinks with all its functions in place but `.rodata` differs: one string of
the unit's `.rodata.str1.1` sits elsewhere (and every literal pool that points past it differs in `.text`).

**Try:** order the function definitions as the DWARF's `DW_AT_decl_line`s do (`tools/locals.py` prints each
function's line). Functions come out in order of first reference, so a draft can have its `.text` right with the
definitions in another order, but string literals are created when a body is compiled, in definition order:
`CStreaming::ReadIniFile`'s `"pe_bRadiosity"` (Init_overlay.cpp) went back before `LoadWeaponData`'s format string
once `CAnimManager::Initialise`, `InitModelIndices` and `ReadIniFile` moved up to their original place after
`CCamera::Init`.
