# A loaded array element kept across a call: the source copied it into a local

Family: 4.9

**Symptom:** after a search loop the original compares a call's result with a register that still holds
`array[i]` loaded inside the loop, and later passes that register on; ours reloads `array[i]` after the call. Or a
store after the loop uses `[base, rI, lsl #2]` with an index register where ours stores through per-iteration
constant addresses (an unrolled loop gives each exit its own `&array[k]`).

**Try:** a value can only survive a call in a register if the source holds it in a local, and a store addressed by
an index after a fully unrolled loop is outside the loop (inside, it shares the load's constant address). Look for
the local in the DWARF: its location list covers the loop's first load. `CStreaming::StreamZoneModels` (#65):
`index = ms_pedsLoaded[i]; if (index == -1 || GetModelInfo(index)->GetNumRefs() == 0) { IndexToBeRemoved = i;
break; }`, then after the loop `index2 = CPopCycle::PickPedMIToStreamInForCurrentZone(); if (index2 != index &&
index2 >= 0)`, `SetModelIsDeletable(index)` and `ms_pedsLoaded[IndexToBeRemoved] = -1`. Don't trust a loop
counter's `DW_AT_const_value 0`: full unrolling (`IndexToBeRemoved`) and loop strength reduction (`Index` in the
same function's gang loop, replaced by down-counting differences) leave only the first `dbg.value`.
