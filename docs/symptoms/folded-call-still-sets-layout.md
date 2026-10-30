# A call that folds away still places its callee

Family: 4.10

**Symptom:** every function of a unit matches, but the relink isn't identical: one function sits elsewhere in the
unit's `.text` (the original has it right after a function that, in our source, never calls it).

**Try:** clang lays a function out where it was first referenced, and an inlined call that folds to nothing still
counts. `CTheScripts::CheckScriptVersion` (it only returns `true`) sits right after `AddScriptToList` in the
original, so `CTheScripts::Init` called it, although no instruction is left of the call; adding the call in Init
put it back. Where in Init and with which arguments is unconfirmed (the line table has a 30-line gap after
`fpos`'s declaration).
