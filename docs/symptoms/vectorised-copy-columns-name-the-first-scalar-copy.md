# A vectorised copy's columns name its first scalar copy

Family: 4.11

**Symptom:** a struct copy is one `vld1`/`vst1` pair (the stack realigned for a `:128` store), the line table puts
the load and the store at columns that no single struct assignment fits, and an inlined accessor that the copy
must have used (`GetBoundRadius`) has no `DW_TAG_inlined_subroutine`. `CVisibilityPlugins::FrustumSphereCB` (#1713).

**Try:** scalar copies, one per member: the SLP vectorizer gives the vector load and store the DebugLoc of its first
scalar (the lowest address), so the store is that copy's `=` and the load its `.x` member name, and the other
copies' accessors leave no instructions (their loads joined the vector load), so they leave no inlined-subroutine
entry either. Which accessor *does* keep an entry, and on which line, orders the copies: there `GetColModel` at 1575
and `GetBoundOffset` at 1576 meant the radius copy came first. The `.x` column (61 where the plain spelling gives
59) was `(pModel->GetColModel().GetBoundOffset()).x`, parenthesised like the function's `return (... != ...);`.
