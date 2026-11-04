# sizeof arithmetic swaps an arm64 add's operands

Family: 4.7

**Symptom:** One `add w8, w9, w8` against ours `add w8, w8, w9` on arm64, in `x->field += n << k`, with armv7 matching.

**Try:** `n * sizeof(T)` rather than a shift: on arm64 `sizeof` makes the sum 64-bit, and it's narrowed back with the
operands the other way round (**unconfirmed** which pass does it: compare `-print-after-all`); armv7's `size_t` is
32-bit, so its code doesn't change.
`openglSkinAllInOneAtomicInstanceCB` (#1744): `vertexStride += numTexCoords * sizeof(RwV2d)`.
