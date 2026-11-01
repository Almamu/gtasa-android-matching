# A bool set by an if instead of assigned an `||` moves an earlier block

Family: 4.2

**Symptom:** everything matches but block placement: an earlier `if (bFlag || (A() && B()))`'s second operand is
placed after the loop in the original (`lsls; beq far`) and falls through in ours (the block placement trace shows
the tie: `Not a candidate: ... (non-cold CFG conflict)`, the competing edge exactly a quarter of the candidate's).

**Try:** for a later `bool bRes = false; ... bRes = (A() && B()) || C();`, write `if ((A() && B()) || C()) bRes =
true;`. The original's line table puts the last branch of that line at the column of the `((` (an `if` condition's
start), not where an assignment's would be; the different CFG shifts the block frequencies enough to break the tie
the other way. In `CPedAcquaintanceScanner::FindClosestAcquaintance` (`PedIntelligence.cpp`, line 1893).
