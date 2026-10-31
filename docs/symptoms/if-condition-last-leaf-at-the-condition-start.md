# An `if`'s last compare sits at the condition's first column

Family: 4.11

**Symptom:** in the line table, one compare of an `if` condition carries the column where the condition starts
(right after `if (`), not an operator's column, so its place in the condition looks unknown; or a draft's compares
come out in another order although every column is accounted for.

**Cause (clang 5):** `EmitIfStmt` opens a lexical scope at the condition's start, which sets the current debug
location there. For `A && B && C`, each left operand is emitted under its `&&`'s location (so a first operand takes
the operator's column), but the last leaf's branch is created after those scopes close, so it gets the condition's
start; when its compare folds into the branch, the `cmp` shows that column too. So the compare at the condition's
start is the *last* operand of the condition, whatever its place in the code.

**Try:** put that compare last. `CPopulation::ChooseCivilianOccupation`: `MI != AvoidThisOccupation` (column 8, the
condition's start) is the last of `MI >= 0 && CStreaming::HasModelLoaded(MI) &&
CModelInfo::GetModelInfo(MI)->GetNumRefs() == Usage && MI != AvoidThisOccupation` (the inlined GetModelInfo's call
line confirmed the usage test is on that line); with it third the draft's compares came out in another order. The
same rule reads `if(` against `if (`: the last leaf is at the `if`'s column plus 3 or 4. `CPed::IsPointerValid`
(column 5 at one tab, `if(`) also showed the original's polarity: `if (Index < 0 || Index >= 140) return false;`
(`||` at column 15) and `if (m_listEntryInfo.GetHeadPtr() == NULL && this != FindPlayerPed(-1)) return false;
return true;` placed the `return false` block as the original does.
