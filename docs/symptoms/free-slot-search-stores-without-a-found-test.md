# A free-slot search that stores without testing bFound

Family: 4.5

**Symptom:** a `while ((loop < N) && (!bFound))` search for a free slot: the original's loop exit (both the
`loop > N-1` test and the found test) branches to one `str` through the slot pointer it computed, with no test of
`bFound` after the loop; ours tests `bFound` (same size, different branches) or stores inside the loop (larger).

**Try:** store unconditionally after the loop (`SuppressedVehicleModels[loop] = NewCarModel;`, writing past the end
when the array is full). The line table confirms it: the store's column is one tab deep, the function body's level.
`CTheScripts::AddToSuppressedCarModelArray` and `AddToVehicleModelsBlockedByScript` (`script10.cpp`) matched this
way, the latter from 184 bytes to the original's 212.
