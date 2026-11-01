# Location-list shapes compared for every local

Family: 4.11

**Symptom:** a same-size function or a size gap where the code differs in a few selects, a hoisted constant or
register choices, and `dwcmp` reports nothing: the locals and inlined calls agree.

**Try:** compare each local's location list as a shape (the sequence of `DW_OP_constu N` values, register and
stack entries, consecutive duplicates collapsed) between the original and ours, for every local of the function at
once (`llvm-dwarfdump --name=MANGLED --show-children` on both, parse the `DW_TAG_variable` blocks). Each difference
names a statement: `0 1` where ours has a register means `bool b = false; if (x) b = true;` (`CVehicle::
DoDriveByShootings`' `bLookLeft`/`bLookRight`, set from `GetLookLeft` or the camera's `LookingLeft`), a `1` that
starts at the top of a branch means the assignment is that branch's first statement (`bCanShootFwd`), `1 0` against
ours' `0 1` means the flag starts true and is cleared (`FireInstantHit`'s `bDoGunFlash`: gives the original's
`it eq; moveq`), and a switch's per-case constants show which case was written first and which assignments come
after a test (`FireInstantHit`'s gun-shell switch: AK case first, its two assignments after the counter test).
With these, `DoDriveByShootings` went from ratio 0.88 to 0.975; the line table's columns gave the rest (the camera
test is `Mode == MODE_TOPDOWN || m_bObbeCinematicCarCamOn || Mode == MODE_TWOPLAYER_IN_CAR_AND_SHOOTING`: `||` at
68 is right after `CCam::MODE_TOPDOWN`, `m_bObbeCinematicCarCamOn` at 81), and it matches.
