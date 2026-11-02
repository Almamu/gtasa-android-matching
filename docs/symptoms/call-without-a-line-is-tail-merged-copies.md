# A call with no line: copies in each branch, tail-merged

Family: 4.4

**Symptom:** a call after an `if`/`else if` chain has no line of its own (`tools/lines.py` shows a `file:0` row at
the `blx`, or the call inherits a neighbour's row while its argument setup has rows of an inlined helper), and the
code after it doesn't share an address computation with the call's arguments that ours shares (`addw r6, r5, #0x5a4`
kept for two `GetWeapon()` loads; the original recomputes `add r0, r5, idx; ldr [r0, #0x5a4]` after the call).

**Try:** write the call in every branch of the chain. BranchFolding tail-merges the identical copies and
`getMergedLocation` drops their different lines, while the code after them stays a separate block (so the
DAG doesn't share the address). `CTaskSimpleFight::FightHitObj`: `if (m_nCollisionDamageEffect >= 200)
ObjectDamage(...); else if (...) { ...; ObjectDamage(...); } else ObjectDamage(...);` (line 1240 holds the `else if`'s
two tests; the call's inlined `GetWeapon()` keeps the surviving copy's line 1259).
