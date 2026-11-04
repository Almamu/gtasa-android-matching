# arm64's csel condition shows how a ternary's test was written

Family: 4.2

**Symptom:** armv7 matches, and arm64 differs in one instruction: `csel x20, x0, x8, ne` in ours where the original
has `csel x20, x8, x0, eq` (the same choice, operands and condition swapped). armv7's code is the same for either
spelling, so it can't tell them apart.

**Try:** the test the other way round: `p == NULL ? "root" : p` for `p ? p : "root"` (`!p ? "root" : p` and
`p != NULL ? p : "root"` give ours). `MOB_ConfigGetEnumByName` in `alConfigMob.c`, which also fixed its inlined copy
in `MOB_ConfigValueStr_KeyStr` (OpenAL Soft, 424/424 on arm64). The same for an
`if`: `if (fpCallBack == NULL) fpCallBack = default;` where `if (!fpCallBack)` gives the swapped `csel`
(`RpWorldSetSectorRenderCallBack`, baworld.cpp).
