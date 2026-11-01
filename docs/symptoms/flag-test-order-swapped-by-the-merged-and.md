# A flag tested first in the code was second in the source

Family: 4.8

**Symptom:** `if (!pd->m_bFreeAiming && info->IsWeaponFlagSet(1))` followed by an `else if (pd->m_bFreeAiming &&
info->IsWeaponFlagSet(1) && ...)`: the original loads both flags before the first branch (`ldr.w r2, [r8, #0x18];
ldrh r1, [r0, #0x34]; and r0, r2, #1; tst.w r1, #8; bne; cmp r0, #0; beq`, the halfword load with no line-table row
and the `cmp` at line 0), both edges go to the `else if`, which retests both from the same registers. Ours narrows
the bitfield load to `ldrb`/`lsls`, branches on each test separately, and jump threading skips the retests
(`CTaskSimplePlayerOnFoot::ProcessPlayerWeapon`, lines 632 and 712).

**Try:** the other flag first in the source: `info->IsWeaponFlagSet(1) && !pd->m_bFreeAiming`. The two tests then
merge into one `and i1` (GVN's PRE moves the bitfield load up, without a debug location), so jump threading learns
nothing on the `else` edge, and instruction selection splits the `and` with the bitfield test first. A halfword load
without its own row plus a line-0 `cmp` right after it is the sign of such a merged test.
