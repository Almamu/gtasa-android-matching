# A test for a float being zero lays its blocks out the other way round

Family: 4.2

**Symptom:** `if (GetStatValue(i) == 0.0f) A; else B;` falls through into `A` in ours (`bne` to `B`), while the
original branches `beq` to `A`, placed after `B`; the blocks are otherwise the same.

**Try:** `if (!GetStatValue(i))`. `CStats::RegisterFastestTime` and `RegisterBestPosition` matched in shape with
it, keeping `A` first in the source as the line table has it. (Swapping the branches with `!= 0.0f` gives the
same code as `!`, but contradicts the line table.)
