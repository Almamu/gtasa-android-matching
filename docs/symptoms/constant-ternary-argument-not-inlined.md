# A ternary of two task types isn't inlined

Family: 4.4

**Symptom:** ours tail-calls (or calls) a same-unit `CreateSubTask` with the id picked by `movwne`, where the original
inlines it: one `new` of the common size, then a `cbz` on the flag choosing between the two constructors.

**Try:** an `if`/`else` with one `CreateSubTask` call per arm, each with a constant: both get inlined and the two
`new`s merge (`CTaskComplexMedicTreatInjuredPed::CreateNextSubTask` and `CreateDealWithNextAccidentTask`, choosing
the enter-car-as-driver or as-passenger task on `m_bIsDriver`). The line table puts the test and both calls on one
line, so the source may be a ternary of two calls, `m_bIsDriver ? CreateSubTask(A) : CreateSubTask(B)`
(**unconfirmed**: it was only tried before another difference in that function was fixed; the `if`/`else` matches).
