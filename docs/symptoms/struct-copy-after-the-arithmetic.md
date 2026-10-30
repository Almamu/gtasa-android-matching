# A struct copy's last member is stored after the calls

Family: 4.3

**Symptom:** a `CVector` local copied from a member (`ShadowPos = aStaticShadows[N].Coors;`) has its `x`/`y` stored at
once (`vldr d16` / `vstr d16`) and its `z` copied much later (`ldr r0, [r4, #0x14]; str r0, [sp, #...]` after the
`floorf` calls) in the original; ours copies all of it at the start, and the floor arguments are scheduled
differently. Same size.

**Try:** put the copy where the line table has it. Declare the locals at the top as the DWARF lists them, compute the
values the copy doesn't need first (the half sizes from `Abs()`), then copy, then use. Matched
`CShadows::GeneratePolysForStaticShadow` (copy after the two `MaxDelta` lines) and `CShadows::GunShotSetsOilOnFire`
(both `CVector` copies before the two `.z *= 0.27f` lines, not each copy followed by its scaling).
