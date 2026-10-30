# Clamped value tested with != and == threads the later test

Family: 4.2

**Symptom:** a parameter is clamped (`cmp r1, #13; it ge; movge r5, #13`), tested once early on the parameter itself
(`cmp r1, #12; ble`) and once later; the original has no second test and duplicates the stores between them into
both paths, with the "> 12" path laid out right after the first test. Ours keeps the second test (or threads it
but lays the copy out last).

**Try:** clamp with an `if` (`if (Station > RS_OFF) Station = RS_OFF;`, one line in the line table because the store
is speculated) and write the tests as equalities against the clamp value: `Station != RS_OFF && ...` first and
`if (Station == RS_OFF)` later. InstCombine turns the first into the parameter test and LazyValueInfo threads the
second; `<=`/`>` forms and `MIN()` don't (StartRadio(Int8, Int8, float, Bool8) in AERadioTrackManager; of 336 forms
tried by a script, only `!=`/`==` with an `if` clamp matched).
