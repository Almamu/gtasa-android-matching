# Data sections in another order: the compile unit's variable DIEs give the definition order

Family: 4.10

**Symptom:** every function of a unit matches, but `make` differs in `.bss`/`.rodata` layout (statics swapped, an
unnamed initializer constant in another place) or in two `$d` mapping symbols of `.symtab` (the unit's `.data` and
`.data.rel.ro` created in the other order). The draft defines its statics in one block at the top.

**Try:** list the compile unit's top-level `DW_TAG_variable` DIEs in order (`llvm-dwarfdump --debug-info` on the
original, the unit's `DW_TAG_compile_unit` up to the next one; each static member's definition is a DIE with
`DW_AT_specification` and its `DW_OP_addr`). Clang emits them in definition order, so they show where the original
defined each global between the functions; constants folded away still leave a DIE without an address. A global's
place in its section is its creation order (definition, or first reference if earlier), so define each one where
that list puts it: before its first user when the code folds its value, after the function whose local constant
(`RwV3d offsetPos = {...}`) precedes it in `.rodata`, after the constructor that creates a vtable's
`.data.rel.ro` when a `.data` global follows it. `PedIntelligence.cpp` went from a dozen differing sections to
identical this way: `m_pPedDecisionTypes` first, the acquaintance scanner's data just before its functions,
`CDecisionMakerTypes`' arrays before `LoadEventIndices`, `m_sDeadPedWalkingTimer` after `ScanForCollisionEvents`
(whose function statics precede it in `.bss`), `ms_iNumCollisionFramesTolerance` between `ProcessAfterPreRender`
and `ProcessStaticCounter`.
