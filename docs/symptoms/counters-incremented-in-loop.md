**Symptom:** constant stores to globals after a loop that the line table puts inside the loop body, and loop values
built by adding odd constants to an induction variable (`movt r1, #0x1` reused from an earlier `0x10003` store).

**Try:** the loop probably bumped the globals itself and indexed with them: `TempBufferRenderIndexList
[TempBufferIndicesStored + 1] = TempBufferVerticesStored - 1; ... TempBufferIndicesStored += 6;`. Clang folds the
final values into constant stores after the loop. In `CCoronas::RenderSunReflection` the index list used the
counters while the vertices were indexed with `Segment * 2 + 4`; using one form for both changed which induction
variables clang kept.
