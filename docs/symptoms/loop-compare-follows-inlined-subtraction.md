**Symptom:** a removal loop over an `SArray` (`for (unsigned it = 0; it < arr.n(); it++) ... arr.Remove(it)`) tests
`cmp n, it; bhi` in ours where the original has `cmp it, n; blo`, everything else equal; or adds come out as
`cmn`/`add` with swapped operands in the callers of a small inline sum.

**Try:** the operand order inside the inline helpers the loop calls: `SArray::Remove`'s size written
`(numEntries - 1 - index)` with the source `&dataPtr[index] + 1` (InstCombine moves the loop compare next to the
helper's `sub`), and `CPedAttractor::GetNoOfRegisteredPeds` as `m_arrivedPeds.n() + m_attractPeds.n()`
(`CPedAttractorManager::BroadcastDeparture`, `DeRegisterPed`, `CPedAttractor::BroadcastDeparture`). Check the
other users of a shared helper with `make` after changing it.
