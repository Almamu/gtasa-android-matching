# Constant stores merged before a shared loop

Family: 4.3

**Symptom:** An if/else-if chain that sets one field to a different constant in each arm: the original has each arm
load only its constant (`movs r0, #5; b`) and one shared store (`ldr r1, [r4, #0x444]; strb r0, [r1, #0x20]`)
followed by a loop, and the DWARF lists the field's inlined accessor only for the last arm. Ours stores in each arm
and the function is ~100 bytes shorter (or its jump tables are `tbb` where the original's are `tbh`).

**Try:** The loop that follows belongs after the whole chain, not inside the last `else`: every arm's store then
sinks into the block before it. `CPlayerPed::ProcessWeaponSwitch`'s out-of-ammo part (the search for a weapon with
ammo runs after `m_nChosenWeapon` is set to 1, 2, 5, 4, 3 or `m_nCurrentWeapon - 1`), which also moved that part to
the end of the function and gave its far jump-table targets (`tbh`).
