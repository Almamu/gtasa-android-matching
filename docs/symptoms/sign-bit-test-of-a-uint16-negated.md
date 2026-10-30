# Sign-bit test of a 16-bit value written negated

Family: 4.7

**Symptom:** the original tests a `UInt16`'s top bit with `cmp.w rN, #-1; ble`, with the then-block's constants first
in the literal pool (or `-1` hoisted into a register where the test is inlined twice); ours has `cmp #0; blt`, the
pool reversed, or a `tst #0x8000`.

**Try:** `if (!(x < 0x8000)) A; else B;`. `CRunningScript::ReadArrayInformation` (global array first) matched that way,
and so did its inlined copies in every command handler; `if (x & 0x8000)` gives the wrong pool order.
