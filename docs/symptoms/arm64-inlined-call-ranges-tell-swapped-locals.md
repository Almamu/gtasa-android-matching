# An inlined call's code ranges tell which local is which

Family: 4.11

**Symptom:** arm64 loads the operands of two similar computations in another order (the ped's position after a node's
coordinates in the original, before them in ours), and the two arms of an `if`/`else if` stop sharing their tail when
the statements are moved to follow the DWARF's declaration lines.

**Try:** read which instructions each inlined call covers (`tools/locals.py`): the original's names can be the other
way round. In `CTaskComplexFollowNodeRoute::ComputePathNodes` the `FromSubtract` inlined on `v1`'s line covers the
vector `fmls` of `m_vTarget - vPos` and the one on `v2`'s line the scalar `m_vTarget - pPed->GetPosition()`, and the
inlined `Magnitude` of `f2`'s line covers the scalar sum: `GetCoors(vPos)` first, `v1` from `vPos`, `v2` from the
ped, and `if (f1 > f2 + 3.0f)`. Same logic, both builds match.
