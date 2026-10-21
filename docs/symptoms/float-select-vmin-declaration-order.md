**Symptom:** a search loop's `if (Distance < NearestDistance) { NearestDistance = Distance; NearestDest = Dest; }`
becomes `vmin.f32` plus `vorr` in ours and conditional moves in the original (`itt lt; movlt r0, r4; vmovlt.f32 s0,
s8`). The function grows by a few bytes. The initial value may also be loaded on both paths into the loop in the
original, where ours loads it once at the entry.

**Try:** the declarations as the DWARF lists them, at the top of the function (`tools/locals.py`), and in the order
that matches. `CFormation::FindNearestAvailableDestination` matched with `float NearestDistance = 10000000.0f;
Int32 NearestDest = -1; Int32 Dest; float Distance;` and the loop assigning `Dest` and `Distance`, not declaring
them. The copy inlined into `DistributeDestinations` matched with it.
