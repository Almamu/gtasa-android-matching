**Symptom:** the original adds 3 to a global pointer and a global count once, after filling three elements, and
reloads the pointer only after the first element's stores; its line table has a statement after each element.

**Try:** increment after each element (`g_pVertex3d++; g_numVertices++;`) instead of indexing `[0]`, `[1]`, `[2]` and
adding 3 at the end; clang folds the increments (`RenderAddTri` in `fxEmitter.cpp`).
