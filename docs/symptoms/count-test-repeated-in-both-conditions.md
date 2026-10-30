# A count test compiled as `cmp #1; blt` was repeated in both conditions

Family: 4.2

**Symptom:** the original tests a count with `cmp r0, #1; blt` where ours has `cmp r0, #0; ble`, around an if/else-if
whose two arms both need the count.

**Try:** repeat the count test in each condition: `if (n > 0 && GetIsTypePed()) ... else if (n > 0 &&
GetModelIndex() != 345)` instead of one outer `if (n > 0)` (`CVehicle::BladeColSectorList`).
