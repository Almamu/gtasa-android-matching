# A member set in the constructor body moves the init list's merged store

Family: 4.3

**Symptom:** a constructor has the original's size, but the word that zeroes a run of small members at the start of
the object (bools plus a short, one `str` at `[r4, #8]`) is scheduled after the memset of later members, where the
original stores it last and the pair of zero timers (`strd`) first. The merged store carries the first bool's line,
before the body's `{`, so the members look like they're all in the init list.

**Try:** move one member of the run into the body (`m_nSwimState = SWIM_IDLE;` as the first statement): with only
two bools left, MemCpyOpt doesn't turn the run into a 4-byte memset (an `i32` store at the bools' place); the
SelectionDAG merges the three stores instead, which ends up after the memset. The merged store still takes the
first bool's line, so the line table can't show it; look for unexplained body lines between the `{` and the first
visible statement (`CTaskSimpleSwim::CTaskSimpleSwim`, 1650-1654). IR surgery (moving the `i32` store after the
`llvm.memset`) confirms the order before you look for the source.
