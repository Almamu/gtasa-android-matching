# Two bitfield tests of one word merged across an `&&` chain

Family: 4.2

**Symptom:** an `&&` chain tests two bits of the same flags word and then a `bool` member; ours folds the two bits
into one mask test (`movw r2, #0x808; tst r1, r2`), the original tests them apart, with a register set between
them and the second bit and the `bool` both branching straight to the join (`tst.w r1, #8; bne` ...
`lsls r1, r1, #20; movs r6, #1; bmi`, `ldrb [r0, #0x85]; bne`). Condition spellings (nested ifs, `||` as a value,
ternaries, `|`) don't change it.

**Try:** move the non-bitfield term between the two bit tests: `!m_bFreeAiming && !m_bDontAllowWeaponChange &&
!m_bInVehicleDontAllowWeaponChange` (`CWidgetPlayerInfo::Draw`). The `bool`'s load keeps SimplifyCFG from folding
its test into the first bit's block, so the second bit's test folds into the `bool`'s block instead (an `or i1` of
two compares), which the backend splits back into two branches with the bit first. With the two bits adjacent,
SimplifyCFG merges them and InstCombine makes one mask. To check such a guess, write the `or i1` into the `-S
-emit-llvm` output and compile it back with `tools/cc.sh --c`: it survives `-O2`.
