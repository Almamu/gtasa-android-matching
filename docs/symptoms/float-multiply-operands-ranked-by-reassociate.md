# Float multiply operands ordered by Reassociate's ranks

Family: 4.6

**Symptom:** one `vmul` (or `vadd`) has its operands swapped against the original's, and swapping them in the source
changes nothing.

**Try:** Reassociate's `canonicalizeOperands` orders every commutative instruction's operands by rank, floats
included: values computed earlier in the function (locals) rank below later loads, whatever the source order. Change
where an operand comes from instead: `CCamera::CalculateMirroredMatrix` matched once its cross product read the new
axes back from `pResult` (`pResult->GetForward().y * pResult->GetUp().x - ...`) rather than from the local vectors
just stored there; GVN later forwards the stored values, but the ranks were decided on the loads.
