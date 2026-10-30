# One field loaded twice in a row

Family: 4.9

**Symptom:** the original loads the same field twice, one load after the other with nothing between them that
writes memory (`vldr s22, [r3, #0x24]` and `vldr s16, [r3, #0x24]`), keeps both values and pushes one more `d`
register. Ours loads it once.

**Try:** this isn't solved yet (`CPopulation::TestSafeForRealObject`). The line table separates the two: one load
is used for `nLeft`..`nTop` at line 1108 with no inlined accessor, the other is `CEntity::GetBoundRadius()` for
`radius` at line 1118. Writing it that way still gives one load: GVN merges them. Something in the original kept
GVN from merging them: maybe a store or call between them, or TBAA access types it treats as no-alias. Clang 5 does
not list base classes in its TBAA struct types. **Unconfirmed**; check with `-mllvm -print-after-all` on a variant
that keeps two loads.
