**Symptom:** a small `static const` float table indexed by a byte field: the original copies the table into the
function's literal pool and computes `min(index, N-1)` (`cmp; it hs; movhs`) before a load it does early, ahead of the
range test. Ours keeps the table in `.rodata`, loads its address and is shorter.

**Try:** clamp the index in the subscript, `table[x < N - 1 ? x : N - 1]`, even when a later `x < N` test makes the
clamp redundant (`CPopCycle::UpdateDealerStrengths`, `aDealerIncreaseOdds[...]` with `DealerStrength < 15`).
