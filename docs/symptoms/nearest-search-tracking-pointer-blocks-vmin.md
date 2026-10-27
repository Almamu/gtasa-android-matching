# A nearest-distance search compiles to vmin instead of a compare and branch

**Symptom:** a loop keeping the smallest distance compiles to `vmin.f32` in ours, where the original has
`vcmpe`/`blt` to a block that copies the distance.

**Try:** also keep the nearest entity in a local, even if nothing reads it afterwards
(`if (Dist < NearestDist) { NearestDist = Dist; pNearestPed = pPed; }`): the second assignment keeps the branch.
The DWARF lists such a local (`pNearestPed`) in `CPopulation::FindDistanceToNearestPedOfType`, which only matched
with it. Where the original does use `vmin` (`CPopulation::AddPedAtAttractor`), the local isn't assigned in the loop.
