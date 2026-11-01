# An `&&` chain's register-only test runs before an earlier operand that loads

Family: 4.2

**Symptom:** the original tests a pointer or argument (`cmp rN, #0` / `cmp rA, rB`) before a test that loads from
memory, although the line table's columns put the load test first; or ours folds two tests into one IT block where
the original branches on each. Swapping the two operands in our source doesn't reproduce it.

**Try:** keep the source order the columns give and move the *loading* test earlier: the compiler hoists the cheap
register compare above it on its own. `CTaskSimpleStealthKill::MakeAbortable` matched with
`m_pAnim && m_pAnim->GetAnimId() == ANIM_STEALTH_HIT_PART2 && pEvent && pEvent->GetEventType() == ...` (the code
tests `m_pAnim`, `pEvent`, then the anim id; `m_pAnim && pEvent && m_pAnim->GetAnimId()` tests `pEvent` first), and
`ComputeNearestLivingGroupPed` with `IsAlive() == true && m_nHealth > 0.0f && pMember != &ped` (the code tests
`!= &ped` before the health load; the columns, 80 for the health test and 97 for `!= &ped`, gave the order).
