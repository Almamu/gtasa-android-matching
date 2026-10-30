# Switch of constant stores becomes an add

Family: 4.1

**Symptom:** the original compares the value case by case (`cmp r0, #3; beq`, `cmp r0, #2; beq`, `cmp r0, #1; bne`)
and loads a constant in each case, but ours turns the `switch` into arithmetic (`subs r1, r0, #1; cmp r1, #3; bhs`
then `add.w r2, r0, #0x20`): SimplifyCFG's switch-to-lookup-table made a linear map out of cases that each store
`constant + value`.

**Try:** an `if`/`else if` chain instead of the `switch`. `CTaskSimpleBeHit::StartAnim` (`m_nDirn` 1/2/3 to
`ANIM_STD_HIT_LEFT`/`BACK`/`RIGHT`, then `m_nHitPower > 5 ? ANIM_STD_HIT_WALK : ANIM_STD_HIT_FRONT`).
