# Float multiply operands ordered by Reassociate's ranks

Family: 4.6

**Symptom:** one `vmul` (or `vadd`) has its operands swapped against the original's, and swapping them in the source
changes nothing.

**Try:** Reassociate's `canonicalizeOperands` orders every commutative instruction's operands by rank, floats
included: values computed earlier in the function (locals) rank below later loads, whatever the source order. Change
where an operand comes from instead: `CCamera::CalculateMirroredMatrix` matched once its cross product read the new
axes back from `pResult` (`pResult->GetForward().y * pResult->GetUp().x - ...`) rather than from the local vectors
just stored there; GVN later forwards the stored values, but the ranks were decided on the loads.
In `CWeather::Update`'s wind code the ranks came from where the time was read: the draft cached
`CTimer::GetTimeInMilliseconds()` in a local at the top, the original calls it again in each block
(`VarInterp = (CTimer::GetTimeInMilliseconds() & 255) / 256.0f` in the gust block), so the time load ranks after
or before the `WindVariation[]` loads and three `vadd`/`vmul`s swap.
