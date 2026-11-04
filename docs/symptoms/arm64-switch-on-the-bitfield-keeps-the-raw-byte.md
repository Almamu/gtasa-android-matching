# A switch on the bitfield itself keeps the raw byte for a later type test

Family: 4.8

**Symptom:** On arm64 a function one instruction short: a later inlined type test (`GetIsTypeObject()`, `and w8, w8,
#7; cmp w8, #4`) in the original masks the type byte again, where ours reuses the masked value an earlier `switch`
computed (`and w8, w8, #7` kept, the test is a bare `cmp`). The original's `switch` masks into another register
(`and w9, w8, #7`) and keeps `w8` raw, and its line table has no header line for the `switch` (no inlined getter).

**Try:** `switch (m_info.nType)` on the bitfield directly rather than through an inline getter that returns `int32`
(`switch (GetType())`): `CEntity::PreRender` (#1850; armv7 matches either way).
