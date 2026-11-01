# A float-to-int conversion the original repeats in one branch

Family: 4.2

**Symptom:** three branches assign a float expression to an integer local; the original converts (`vcvt.u32.f32`)
once for two of them and separately in the third, which ends in its own return. Ours converts once after all three
(InstCombine folds the phi of three `fptoui` into one). Returning from the branches, casts and early-return shapes
don't change it.

**Try:** look for a line with no code between the branches and what follows: `CPed::SpecialEntityCalcCollisionSteps`
has a second test at line 8141 (two tabs, its store at 8142 at three) that jump threading removes:
`if (!GetPlayerData()) m_fElasticity *= 2.0f;` after the `if (GetPlayerData()) ... else ...`. Threading copies the
join block, conversion included, into the non-player path, so that path keeps its own. The function's one `return`
(every `ret` has its line) and the DWARF's `nNumChecks = const 1` gave the rest of the shape.
