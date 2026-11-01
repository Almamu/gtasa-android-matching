# A loop over neighbouring elements comes out as two nested loops: it starts at 1

Family: 4.5

**Symptom:** a loop that compares each element with the next and acts when they differ (`for (i = 0; i + 1 < n;
i++) if (a[i]->m != a[i + 1]->m) { ...; start = i + 1; }`) compiles to a "same run" inner loop inside an outer one,
with the index rewritten as an offset from `start` (`&a[start]`, `i - start`); the original is one flat loop with a
single latch (`adds r2, r5, #2; cmp r2, r0` before the back branch) and keeps `i` and `start` in their own registers.
`RpBuildMeshGenerateTriStrip` (bameshop.cpp) was 600 bytes against 616, idiff 0.46.

**Try:** `for (i = 1; i < n; i++)` comparing `a[i-1]` with `a[i]` (and `start = i`, counts `i - start`). With
`i + 1 < n` EarlyCSE merges the condition's `i + 1` with the increment, the `for.inc` block empties and SimplifyCFG
removes it, so the header gets two back edges, one of them carrying `start` unchanged, and LoopSimplify's
`separateNestedLoop` splits the loop in two. The original's columns confirm it: `if (triangles[i-1]->material !=
triangles[i]->material)` puts the loads at 13/29/41/55 in all three of the function's loops (`[i-1]` without spaces).
All three loops written this way, with `indices += mesh->numIndices;` before the header total (line 4484 loads
`numIndices` once), the function's code matches but for a local call's offset.
