# A loop counter with a register location: the pointers were bumped each iteration

Family: 4.5

**Symptom:** a loop copying into two output arrays (`pIndices[j]`, `pWeights[j]`, then `pIndices += n; pWeights +=
n;` after the loop) is the original's size, but LSR makes ours a byte-offset IV plus a count-down counter where
the original keeps `j` itself (step 1, scaled addressing, `cmp n, j`) and one byte IV; registers and spills differ
around the loop. `tools/dwcmp.py --loclists` shows the counter as a register in the original (`=0 r8`) and only
`const=0` in ours; the original's post-loop pointer advances have no line of their own, and the stores' columns put
`=` right after `pIndices->b0`, not `pIndices[j].b0`.

**Try:** write the outputs through the pointers and bump them in the loop (`pIndices->b0 = ...; *pWeights = ...;
pIndices++; pWeights++;`) with no advance after it; IndVars computes the exit values itself. The columns choose the
spelling (`*pWeights = *(RpSkinGetVertexBoneWeights(pSrcSkin) + j)` puts the call 4 columns after the `=`).
`CClothesBuilder::ConstructGeometryAndSkinArrays` matched this way.
