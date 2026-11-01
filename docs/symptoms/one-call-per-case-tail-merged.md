# A call in every case of a switch, tail-merged into one

Family: 4.1

**Symptom:** a switch whose cases each construct something, followed by one shared call; dwcmp reports the shared
call (`SArray::Add`) missing on a line inside the switch, and the DWARF's inlined-call list has that call at the first
and last cases' lines only (1520 and 1556 in `CPedAttractorManager::RegisterPed`). Ours differs only in where the
`default` block sits.

**Try:** put the call in every case (`pAttractor = new CPedAtmAttractor(...); attractors.Add(pAttractor); break;`):
SimplifyCFG merges the copies back into one, keeping the first and last cases' locations. With the call after the
switch, `default: return NULL;` also had to become `default: break;` (the original's default sets nothing and jumps
past `if (pAttractor)`), and `RegisterPed` then matched.
