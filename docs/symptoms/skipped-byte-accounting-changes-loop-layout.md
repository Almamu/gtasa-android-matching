# Skipped-byte accounting changes loop layout

Family: 4.5

**Symptom:** A chunk reader has the same instructions but a misplaced flag-copy
block in its outer loop, adding four bytes. Reordering flags only restores the
size, and changing the inner skip loop to do-while matches code but contradicts
the original's for-loop line-table columns.

**Try:** Restore accounting for bytes skipped from unknown chunks.
`CText::LoadMissionPackText` matched with `NumOfCharactersRead += SizeRead` after
its one-byte read, retaining the for loop and Key-first flags. The count survives
through loop rotation and changes the inner loop's block structure, then disappears
before code generation. This can affect outer-loop placement even though the
counter has no emitted instructions.
