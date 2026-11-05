# A pointer local indexed in each use, not pointing at the element, swaps two IV registers

Family: 4.5

**Symptom:** arm64 swaps the registers of two induction variables in a loop (`x22`/`x23`: the `j * 4` and `j * 16`
offsets) and the increments come in another order; armv7 matches either way. The IR edit that matches is the
pointer's phi ahead of the counter's, which indvars' widened phi always precedes in ours.

**Why:** `BoneIndices *pSrc = (BoneIndices *)&RpSkinGetVertexBoneIndices(pSrcSkin)[j];` then `pSrc->b0` makes one
address per iteration; `BoneIndices *pSrc = (BoneIndices *)RpSkinGetVertexBoneIndices(pSrcSkin);` then
`pSrc[j].b0` (four times) makes four GEPs from the call's result, and LSR then builds its IVs in the original's order.

**Tell:** the line table: the call has a row of its own on the local's declaration line (1859:38, the call's column),
while the `+ j * 4` add has the uses' line (1868:41), not the declaration's.
`CClothesBuilder::ConstructGeometryAndSkinArrays` (`ClothesBuilder.cpp`).
