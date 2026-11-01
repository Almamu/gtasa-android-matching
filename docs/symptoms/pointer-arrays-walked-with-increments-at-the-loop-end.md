# Arrays of pointers walked with `p[k]++`, not indexed with `[i]`

Family: 4.5

**Symptom:** a loop over vertices through small arrays of pointers (`RwV3d *mtVerts[3]`, one per source mesh) where
the original's line table has one line per pointer increment at the end of the body (15 lines for 5 arrays × 3) and
the accesses' columns fit `mtVerts[0]->x` (the member 13 characters after the statement's start), but the draft
indexes `mtVerts[0][i].x` and increments only some of them. Sizes are off by tens of bytes, sometimes hundreds,
and the arrays' DWARF locations (stack or none) differ: whether LICM promotes the array slots into registers
depends on the loop's alias sets. LICM's `AliasSetTracker` merges everything once the may-alias sets hold more than
250 pointers (`-alias-set-saturation-threshold`, `build/clang-r15c-src/llvm/lib/Analysis/AliasSetTracker.cpp`), and
with `-fno-strict-aliasing` (no TBAA) and CaptureTracking's 20-use limit an array with many uses counts as captured,
so float stores through its pointers clobber it. The 3-name `BlendGeometry` is just above the threshold (its arrays
stay in memory, loaded once per iteration at the first use's column: `1373:51` is `mtVertexWeights[0]` in the
`AddBoneWeight` call), the 2-name one below it (arrays promoted, no DWARF location).

**Try:** walk every pointer as the line table says (`->` accesses, the increments in the order of the lines), pass
what the columns show (`AddBoneWeight(&boneWeights[0], &boneIndices[0], mtVertexWeights[0]->w0*r1,
mtBoneIndices[0]->b0)`: the member columns give the argument lengths), and copy per element through the walked
pointer (`(&(mtBoneIndices[0]->b0))[j]`). A store the draft lacks also counts (the 3-name one zeroes
`boneIndices[0..3]` in a line of its own, one `str` at its slot). `-mllvm -alias-set-saturation-threshold=N` on the
draft shows whether saturation is what differs (sizes jump when N crosses the draft's count).
`CClothesBuilder::CopyGeometry` (548 to 504) and the 3-name `BlendGeometry` (4148 to 4152) matched this way
(`wip/Code/Clothes/ClothesBuilder.cpp`).
