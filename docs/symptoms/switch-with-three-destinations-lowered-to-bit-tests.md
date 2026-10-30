# A switch with three destinations becomes bit tests, not a jump table

Family: 4.1

**Symptom:** the original dispatches a switch through `tbb`/`tbh`, ours tests a bit mask (`lsl.w r1, r2, r0; tst r1, #mask`)
and the function differs in size. LLVM lowers a switch to bit tests when its cases go to at most three distinct
destinations; with four or more it builds the jump table.

**Try:** count the original's distinct jump-table targets: if it has a fourth, the source had another case group
there, often the same value written as two separate groups (`CVehicle::InflictDamage`: the weapon groups split in two
gave the original's `tbb`). Explicit cases that return the same as the code after the switch also count as
destinations (`CVehicle::CanBeDeleted`).
