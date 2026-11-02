# The order of a unit's functions shows which arm of an if/else comes first

Family: 4.10

**Symptom:** with every function matching, the relink puts a callee (`FightStrike`) before others
(`StartAnim`, `ChooseAttackPlayer`, `ChooseAttackAI`) that the original emits ahead of it; all of them are first
called from one function (`CTaskSimpleFight::ProcessPed`), and in the draft the call to the misplaced one comes first.

**Try:** functions are emitted in the order of their first reference, so the original's caller referenced the
others first: compare the source lines of the calls in the original (`tools/anno.py -l`). There the no-animation
arm's calls (lines 340-345) came before `FightStrike`'s (439): the source is `if (m_pAnim == NULL) { ... } else
{ ... }` with the arms in the other order (the test's single row at the condition's column says `== NULL`, not
`!m_pAnim`, which gives the load its own column). The function's code didn't change.
