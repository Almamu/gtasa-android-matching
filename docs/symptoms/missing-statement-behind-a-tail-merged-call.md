# Calls of the original that fall into another call: a statement missing from the draft

Family: 4.4

**Symptom:** the original has fewer call sites of a constructor than the draft has `new`s, its copies load their
arguments in several orders and jump into the middle of each other, and the draft (several bytes short) merges all of
them into one call. Look at where the original's merged call *goes next*: if it falls into another call (a `Say`, a
store, another task), that is a statement every one of those branches runs, which the draft has in one branch only.

**Try:** follow each copy's branch to its common tail with `tools/anno.py` and add the statement to every branch that
reaches it. `CEventHandler::ComputePersonalityResponseToDamage` (1816 bytes, the original 1900): the
`TASK_COMPLEX_SMART_FLEE_ENTITY`, `TASK_COMPLEX_FLEE_ENTITY` (both branches) and `TASK_COMPLEX_FLEE_ANY_MEANS` cases all
end in `m_pPed->Say(178, ...)` (their `CTaskComplexFleeAnyMeans`/`SmartFleeEntity`/`FleeEntity` calls all branch to
one `Say`); the draft had it only after `CTaskComplexFleeEntity`. With it the copies kept their own call sites and the
function matched. A logic fix: the peds now say it in those cases too.
