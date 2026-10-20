**Symptom:** `cmp r0, #0xff; it gt; movgt.w r0, #-1` before a value is used as a byte, where ours has `it ge; movge
r0, #0xff`.

**Try:** assign in both branches instead of clamping in place: `if (x > 255) v = 255; else v = x;` rather than
`v = x; if (v > 255) v = 255;` (`fade_value` in `CMenuManager::DisplayHelperText`).
