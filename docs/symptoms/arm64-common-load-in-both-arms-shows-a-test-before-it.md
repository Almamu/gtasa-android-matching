# A GOT load hoisted over a branch, but not the load behind it

Family: 4.2

**Symptom:** on arm64 the original loads a global's GOT address before a branch (`adrp; ldr x8; fcmp; b.ge`) and the value
in each arm (`ldr w8, [x8]`), where ours loads both in the arms, or, if both arms start with that load, hoists the value
too and breaks armv7.

**Try:** the two arms' first IR instructions differ, and only the machine code's first instruction is the same, which
the branch folder hoists. So one arm opens with something else: `CPlantMgr::CalculateWindBending`'s line table has the
inner `if (CWeather::Wind < 0.2f)` first and each of its arms computing `0.005f * CMaths::Sin(...)` (the constants at
347:21 and 350:21, the `*`; the shared call hoisted later).
