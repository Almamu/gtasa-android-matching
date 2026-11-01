# A bool flag's default is the other value: its first constant location says which

Family: 4.11

**Symptom:** a function that sets two bool flags in an if/else-if tree and tests them at the end is the right
size minus a few dozen bytes, and the original carries the flags oddly: it normalises a flag to 0/1 again (`mov r6,
r9; cmp r9, #0; it ne; movne r6, #1`) and tests it with `cmp r6, #1`, where ours tests the flag directly.

**Try:** read the flags' location lists (`llvm-dwarfdump --name=MANGLED --show-children`). The first entry is the
initial value: `DW_OP_constu 0x0` at the top where ours starts at `0x1` means the source starts the flag `false`
and sets it `true` in the branches (and in an `else` for the path that keeps the default), not the other way round;
an uninitialised local that starts as `constu 0x0` was initialised to zero. `CPlayerPed::ProcessAnimGroups`:
`bRemoveStdMeleeCombo`/`bRemoveExtraMeleeCombo` start `false`, `nAnimGrp` starts `ANIM_STD_PED`; each combo test
became `if (nAnimGrp != referenced) { if (referenced != ANIM_STD_PED) bRemove = true; ... }` and `else if
(referenced != ANIM_STD_PED) bRemove = true;`, with `else { both = true; }` for the non-melee path. 908 to 944 bytes,
matching.

The same holds for float locals: `CPlane::PreRender`'s `fRetractAngleL`/`fRetractAngleR` start as `constu 0x0` at
the gear switch although the code preloads -85/85 degrees before it, so they are declared `= 0.0f` and the cases
476 and 519/577 set them to -85/85 explicitly (the preload is those cases' constants, hoisted); the location lists
(and the DWARF's local order) then matched exactly.
