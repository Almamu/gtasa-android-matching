# A chained assignment in an early return merges with the end's store

Family: 4.3

**Symptom:** one path of a function stores the same member as the function's last statement, and the original's
store for both is a single shared `strb` with line 0, reached by a branch from that path; ours keeps two stores (or
merges them differently) and is a few bytes off.

**Try:** an early-return block written `m_nLastCommand = m_nNextCommand = MCOMMAND_IDLE; return;` before the main
path (the inner assignment's column is the second `=`), with the main path ending `m_nLastCommand = m_nNextCommand;
m_nNextCommand = MCOMMAND_IDLE;` (`CTaskSimpleFight::SetPlayerMoveAnim`, where the line table also showed the
blend-out branch first, at depth 2).
