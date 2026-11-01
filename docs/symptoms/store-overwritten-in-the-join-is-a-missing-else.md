# A store that branches to another store of the same field is a missing else

Family: 4.2

**Symptom:** same size, one branch target 4 bytes off: after `vstr s0, [r5]` the original's path goes on to a shared
`movs r0, #0; str r0, [r5]` block, ours skips it (`CPed::CalculateNewVelocity`: the walking branch's
`SetSlopeRollAngle(roll * fRate)` then `SetSlopeRollAngle(0.0f)`).

**Try:** drop the `else`: the original stores the scaled value and then zero unconditionally (a bug in the game,
kept). The zero store's inlined setter sits at the block's level in the DWARF, on the line right after the inner
block's brace (2331); DSE doesn't remove the first store because the second is in the join block.
