# A `while` over a const table looks like a do-while

Family: 4.5

**Symptom:** the original walks a static const table (`while (Table[Row][i])`) with no test before the first
iteration, so the draft was written as a do-while over a pointer; the DWARF then has the index as a constant
(`DW_AT_const_value 0`), the pointer local with no location, and the loop's line (with the condition's column) at the
bottom test.

**Try:** write the plain `while (Table[Row][i]) { ...; i++; }` the line table gives. InstCombine folds the first
`Table[Row][0] != 0` test over the const initialiser (every row's first entry is non-zero), so the entry test goes,
and LSR's pointer leaves the index with only its first DBG_VALUE. `CTrain::CreateMissionTrain` (`TrainConfigs`,
line 2297 column 9).
