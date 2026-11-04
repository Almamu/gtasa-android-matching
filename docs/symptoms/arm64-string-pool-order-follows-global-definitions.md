# arm64 string pool order follows global definitions

Family: 4.10

**Symptom:** every function of a unit matches on arm64, but the unit doesn't link alone: a few bytes of `.rodata`
(a string pool's order) and the `adrp`/`add` offsets of the strings that moved. armv7 shows nothing, as its code
keeps the literal in a constant island next to the function. `PedIntelligence.o`: the original has `"PedEvent.txt"`
before `"m_tough.ped"`, `"m_weak.ped"`, `"m_steal.ped"`; ours had them the other way round.

**Try:** literals are pooled in the order clang emits them, and a namespace-scope array with string initializers
(`char *ms_ped_DM_Names[5] = {...}`) emits its strings where it is defined, like a function emits its own. Move the
array's definition after the function whose literal comes first (the definition's line isn't in the DWARF: a static
member's definition DIE has no `DW_AT_decl_line`). `CDecisionMakerTypesFileLoader::ms_ped_DM_Names` and
`ms_grp_DM_Names` defined after `CDecisionMakerTypes::LoadEventIndices` made `PedIntelligence.o` link; check that
`.data` order doesn't change (no other initialised global between the two places).
