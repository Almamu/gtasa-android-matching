# A member call passes `this` in the original but not in ours

Family: 4.4

**Symptom:** before a call to a member function defined in the same unit, the original sets `r0` to `this`
(`mov r0, r4`); ours leaves whatever was in `r0` (the IR passes `undef`). The callee itself matches.

**Try:** the callee used `this` in the original before optimisation removed the use. Dead-argument elimination
replaces an argument the callee never uses with `undef` at every call site, even for an exported function, and it
runs before inlining, so a use that later folds away (a local computed from members and never read, a call to an
inline member) is enough to keep `this`. `CGarage::RestoreCarsForThisImpoundingGarage` has an otherwise unused
`CVector Offset` in the DWARF; giving it an initialiser from the garage's members made `CGarage::Update` pass
`this`, while `RestoreCarsForThisHideOut` (no such local) gets `undef` in both.
