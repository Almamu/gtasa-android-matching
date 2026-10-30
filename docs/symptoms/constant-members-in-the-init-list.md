# Constant members in the initialiser list

Family: 4.9

**Symptom:** a constructor that stores the same constants many times (`0`, `-1`) matches except that the registers
holding them are swapped (`r1`/`r3`).

**Try:** move the `-1` members into the initialiser list. `CPedGroupIntelligence`'s constructor matched with
`: m_iDecisionMaker(-1), m_iSequenceTaskID(-1)` (the line table has an initialiser-list row at line 758, column 3),
not with them assigned in the body. Whether `m_iDecisionMaker` was really in the list is **unconfirmed** (its store
merges with the body's last one).
