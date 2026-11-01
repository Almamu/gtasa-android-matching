# An inline getter's element at a constant offset in the original, through the indexed address in ours

Family: 4.4

**Symptom:** after a test `idx == 3`, the original reads `settings[3].value` with a constant offset from the array's
base (`ldr r1, [r5, #0x68]`), where ours reuses the address it computed for `settings[idx]` earlier (a pre-indexed
`ldr r0, [r5, #8]!` and `ldr r0, [r5]`); the earlier loads also come out in another order.

**Try:** pass the constant, not the variable that equals it: `if (curSetting == MS_SteerType &&
MobileSettings::Get(MS_SteerType) == -1)` in `CMenuManager::DrawStandardMenus` (the `&&`'s column fits
`curSetting == MS_SteerType`).
