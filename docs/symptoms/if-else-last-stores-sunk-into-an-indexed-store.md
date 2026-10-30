# If/else last stores sunk into an indexed store

Family: 4.3

**Symptom:** the original sets an array in both branches and then stores through `str r0, [r2, r1, lsl #2]` with
`r1` set to 1 or 0 in each branch (`rpmatfx.cpp`'s `GenBumpedTextureName`, inlined in
`RpMatFXMaterialSetBumpMapTexture` and `_rpMatFXTextureMaskCreate`): an index computed by a branch.

**Try:** two plain branches whose last stores go to different elements: `if (base) { old[0] = base->name; old[1] =
mask->name; } else { old[0] = old[1] = mask->name; }`. SimplifyCFG sinks the two last stores (`old[1]` and `old[0]`)
into one with a phi for the index. A loop or an `old[j++]` form doesn't give it. The merged store has no line row of
its own.
