**Symptom:** on the path where a pointer tested null, the original writes a fresh zero into the register that
carries it (`mov.w r8, #0`) next to the other locals it clears; ours reuses the register holding the loaded (null)
value, so one `mov` is missing and the block layout around it shifts.

**Try:** test the member and assign the local in each branch: `if (material->texture) { texture =
material->texture; ... } else { texture = NULL; ... }` rather than `texture = material->texture; if (texture)`.
The `phi` then gets a constant from the else edge (`SortPolygons`, `wip/RWMBR/SDK/world/bameshop.cpp`).
