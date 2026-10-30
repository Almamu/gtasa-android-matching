# Two zeroes in front of a loop come out in the other order

Family: 4.9

**Symptom:** a file-reading loop matches except for two constant moves in front of it, the initial values of two
locals the loop carries (`mov.w sl, #0; movs r5, #0` in the original, swapped in ours). Changing the loop's shape
or the statements' order doesn't fix it.

**Try:** declare every local the DWARF lists, even one nothing uses, where its declaration line puts it, and the
locals on one line in each order. The allocas' order decides the loop header's phis, and the phis' order decides
the order the scheduler emits the constants in. `CAnimManager::ReadAnimAssociationDefinitions` matched once its
unused `int32 j;` (DWARF line 4233, just before the loop) was declared. `CPopulation::LoadPedGroups` matched with
`int32 end, start;` and `int32 pedgrp, i, pedsingroup;`: the DWARF puts each group on one line but can't show their
order within it.
