# Columns spell out a statement's tokens

Family: 4.11

**Symptom:** A function has the original's size, but a group of `cset`/`and`/`orr` or a shift and mask comes out in
another shape or order, and no reordering of the expression gets there.

**Try:** Write the candidate line with the file's tab (1 column) and count: `tools/lines.py --cols` gives the columns
of the operators, so the lengths of the identifiers between them. In `SaveGameForPause` (#1923) `\tif(state == ` puts
`==` at 11, and columns 30 and 88 on one line only fit `state == eCheckpointSave || state == eOddjobSave || state ==
eStartmissionSave || !CTheScripts::...`; columns 11, 24 and 28 on the next odd lines are one `if` each, not one big
condition (our columns are 4 higher: four spaces against a tab, and `if (`). In `dxtSwizzler_DXTCtoATCC` (#1746) `| ` at
29 and 39 fit `color0r | color0g | color0b` with both already shifted, so `(color0 & 0x7c0) >> 1`: same code in three of
four users, but not where the value comes from an `i64` the fourth forwards. In `_rpSkinGenericMatrixBlend` (#1744)
the load order (arm64 keeps it, armv7 doesn't show it) gave `sum + pos` and `sum * w`.
