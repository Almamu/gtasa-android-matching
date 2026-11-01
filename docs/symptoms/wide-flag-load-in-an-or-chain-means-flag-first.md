# Wide flag load in an `||` chain: the flag test comes first in the source

Family: 4.8

**Symptom:** `if (!p->m_pFire && (WeaponType == 33 || info->IsWeaponFlagSet(4)))`: the original tests the weapon
type first and then the flag with a 32-bit load and `ands` (`cmp r5, #0x21; beq.w; ldr.w r0, [r8, #0x18]; ands r0,
r0, #4; bne.w`), its then-block laid out far away; ours (the same order in the source) tests the flag with `ldrb;
lsls r0, r0, #0x1d` and falls into the then-block (`CTaskSimplePlayerOnFoot::ProcessPlayerWeapon`, lines 237 and
600).

**Try:** the flag first in the source: `info->IsWeaponFlagSet(4) || WeaponType == 33`. SimplifyCFG folds the cheap
compare's block into the flag's (`or i1 %flag, %rifle`), instruction selection splits the `or` again and the
flag's `and` stays a separate 32-bit value sunk into the second block, which also changes the branch weights and
the layout. The same as [bitfield-test-widened-as-a-middle-and-operand.md](bitfield-test-widened-as-a-middle-and-operand.md)
for `||`; the negated form at line 600 needed `!flag && WeaponType != 33` too.

The same with a null test: `CStuntJumpManager::Update` (stuntjump.cpp line 196, #108) tests `pVehicle` first and then
the ped's `bInVehicle` as a predicated pair (`cmp r4, #0; itt ne; ldrne.w r0, [r5, #0x484]; andsne r0, r0, #0x100`);
`pVehicle == NULL || !flag` folds the null test into the previous test instead, and the line table's columns (load
at 34, the null test at the `||`'s 46, the `ands` at the flag's opening parenthesis) give
`if (!(pPlayerPed->m_nPedFlags.bInVehicle) || pVehicle == NULL)`.
