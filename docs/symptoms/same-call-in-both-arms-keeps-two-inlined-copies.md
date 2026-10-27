**Symptom:** the original has two identical inlined copies of a callee (two `new` + constructor sequences that
differ only in their scheduling) where ours has one, so ours is shorter and the stores after it are scheduled
differently.

**Try:** write the call once per arm instead of folding the conditions: in
`CTaskComplexArrestPed::CreateNextSubTask`, `if (type == SEEK) { if (achieved) return CreateSubTask(ARREST); else
return CreateSubTask(SEEK); } else return CreateSubTask(SEEK);` keeps two inlined seek-entity constructions, as the
original has; `if (type == SEEK && achieved) return CreateSubTask(ARREST); return CreateSubTask(SEEK);` merges them.
The same shape of the pursuit task's `CreateSubTask` (`if (m_pClosestPlayer) ... else pSubTask = NULL;`) didn't
matter; its case order (the line table's) did.
