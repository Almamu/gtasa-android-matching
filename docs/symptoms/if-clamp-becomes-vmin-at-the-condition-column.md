# An if-clamp becomes vmin/vmax at the condition's column

Family: 4.6

**Symptom:** a `vmin.f32`/`vmax.f32` (or a select) whose line-table column is that of an `if (` condition (tabs + 5)
and whose line has no other code, with no inlined `CMaths::Min`/`Max` in the DWARF at that line.

**Try:** `if (x > limit) x = limit;` (the assignment on the same or the next line): SimplifyCFG turns it into a
select that the backend emits as `vmin`/`vmax` with the condition's location. Render's water block has two (2970
`if (fCurrentDepth > m_fWaterFullDarknessDepth)`, 3003 `if (gfWaterGreen > fWaterGreenMax)`, both confirmed by the
`>` column: the condition column + the left operand's length + 1) where the draft had `CMaths::Min` calls; with the
original's statement order and locals (DWARF: fDarknessMult, fCurrentDepth, col, fXoffsetFactor, r, g, b,
plusR..plusB) the whole block matches.
