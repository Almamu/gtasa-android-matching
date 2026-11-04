# arm64's 64-bit counter with a 32-bit exit compare shows a zero extension

Family: 4.5

**Symptom:** arm64 only: a loop counter is widened (`add x21, x21, #1`, used as `x21` in 64-bit adds) but the
original's exit test stays 32-bit (`cmp w21, w8`), where ours compares in 64 bits (`cmp x21, x8`). Every other
instruction aligns; armv7 matches either way.

**Why:** IndVarSimplify widens the counter with the kind of its first 64-bit extension (`sext` or `zext`), and widens
a compare only when the compare's signedness matches that kind (or the counter is known non-negative). A signed `int`
counter whose only extensions are `sext` (`(u_native)p + C`) widens the `slt` compare too; one whose first extension is
a `zext` keeps the signed compare narrow, behind a `trunc`.

**Try:** an unsigned conversion where the counter meets 64-bit arithmetic. `CEntity::ProcessLightsForEntity`
(Coronas.cpp) matched on both builds with `(u_native)this + (UInt32)C` in its corona IDs (the cast's spelling is
unconfirmed). `SwapColors` (CustomBuildingDNPipeline.cpp, `uint32 i` in the DWARF) shows the same pair of a 64-bit
increment and a 32-bit compare: look for its zero extension.
