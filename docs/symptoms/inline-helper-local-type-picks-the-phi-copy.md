# An inlined helper's local type picks which of two equal phis a compare uses

Family: 4.9

**Symptom:** one register differs inside an inlined helper in a loop (`cmp r0, r5` where the original has
`cmp r0, r4`); both registers hold the same value, carried by two loop phis, one `RwRaster *` and one `i8 *` (the
helper stores the value through a `void *` global and passes it to a `void *` parameter).

**Try:** check the helper's locals' types in the DWARF (`tools/locals.py` lists the inlined helper's locals):
`RenderBegin`'s `currRaster` is `void *`, ours was `RwRaster *`. With `void *currRaster`, `currRaster != pRaster`
compares the `i8 *` copy and uses the original's register. `FxEmitterBP_c::Render` matched (and `RenderHeatHaze` got
closer).
