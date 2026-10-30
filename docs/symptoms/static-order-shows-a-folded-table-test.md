# Static tables out of order show a test folded from a table load

Family: 4.10

**Symptom:** the unit's functions all match but `make` isn't identical: two file-scope `static const` tables sit in
`.rodata` in the other order. Clang emits internal globals in the order of their first reference, so the original
referenced the second table earlier than the source does, in code that left no load: InstCombine folds a compare of a
load from a constant table (`table[i] != -1`) into compares of the index (`i != 5` when only element 5 is -1).

**Try:** look for a test on the index whose constants pick out one or two elements of the later table and write it as
the table test. `CAEPoliceScannerAudioEntity::AddAudioEvent`: `PlayerVehicleType != 5` was
`gnPlayerVehicleTypeLookup[PlayerVehicleType] != -1`, which put that table before `gnPlayerVehicleColourLookup`.
