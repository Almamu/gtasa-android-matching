# A multiply by a negative constant becomes a subtract that reuses another product

Family: 4.6

**Symptom:** an inlined helper adds `n * -0.028f` to a point, after its caller computed `n * 0.028f`; the original
multiplies again by `-0.028` (a `vmul` with the negative literal, then `vadd`), ours subtracts the caller's product
(`vsub q8, q8, q5`) and is shorter.

**Try:** Reassociate turns `x + n * -C` into `x - n * C`, then GVN reuses the caller's `n * C` (`-print-after-all`
shows the negative constant already gone after the callee's own simplification). Computing the offset into a
temporary first (`CVector offset = *collNormal * -0.028f;` then `newVerts[i] = collVerts[i] + offset;`) gave the
original's multiply in `CShadows::CastShadowEntityXYZ`, which still doesn't match; the temporary isn't in the DWARF,
so this form is **unconfirmed** as the original's. Check a local `const`'s DWARF value too: there `ZCLIP` was `0`, the
clip value of the vShad tests, not the `-0.028` offset.
