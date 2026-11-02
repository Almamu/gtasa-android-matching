# The same pointer passed as the parameter or as its typed local moves registers all over

Family: 4.9

**Symptom:** a function is a few bytes off (or the right size with other registers from the entry block on) and the
original passes a different register to a call than ours, though both registers hold the same pointer on that path:
`mov r1, r8` (the parameter `pEntity`) where ours has `mov r1, r6` (the local `pThisPed = (CPed *)pEntity`, or NULL);
or the original tests for NULL a register that the condition just tested in another (a second phi of the same values,
`cmpne r8, #0` after `cmp r11, #0`).

**Try:** check each call's argument registers against the original's (`tools/anno.py` around every `bl`) and swap the
argument between the parameter and the local, both ways. `CWeapon::Fire` matched (32 bytes, the entry's `this`/
`pEntity`/`pThisPed` registers) with `FireSniper((CPed *)pEntity, ...)` and `FireM16_1stPerson((CPed *)pEntity)`;
`CWeapon::FireInstantHit` gained 4 bytes from `((CPed *)pEntity)->m_aPedFrames[6]` (the original's load is based on
pEntity's r5) and its last 16 from `TargetWeaponRangeMultiplier(pTarget, pThisPed)` in two places: the `CPed *` to
`CEntity *` conversion of the phi gets a phi of its own (InstCombine's bitcast-of-phi folding, as in
`bitcast-phi-chain-lowers-call-arg-pressure.md`), which isn't known to be non-null, so the inlined `pOwner` test stays,
on the second register. The line table can't tell them apart (the same columns); the registers can.
