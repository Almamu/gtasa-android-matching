# A bool tested with `lsls #31` instead of `cmp #1`

Family: 4.8

**Symptom:** the original tests a bool local with `lsls.w r0, rX, #0x1f` / `beq` (only its low bit), ours with
`cmp rX, #1`; ours also zeroes the register on paths where the original leaves it alone.

**Try:** the original assigns the bool only inside the block that uses it, so it's uninitialised on the other
paths (undef in a phi, so the compiler can't assume 0 or 1). Move its `= false` from before the `if` into the
block. `CGarage::Update`'s respray `bChangedColour` matched with `bChangedColour = false;` moved inside the
vehicle block.
