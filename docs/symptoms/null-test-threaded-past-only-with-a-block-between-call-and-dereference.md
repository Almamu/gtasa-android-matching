# Null test threaded past only with a block between the call and the dereference

Family: 4.2

**Symptom:** the original jumps from an early failure straight to a cleanup call (`RwCameraDestroy(tileCamera)`),
skipping the `if (tileCamera)` test that the other paths take, while ours tests it on every path; the rest is the
same. LazyValueInfo only proves a pointer non-null from a dereference (`tileCamera->beginUpdate = ...`) when the
pointer is defined in another block: a call result dereferenced in its own block stays "overdefined", so jump
threading keeps the test.

**Try:** look in the line table for the dereferences starting one indent deeper than the call after a few lines
without code, and put an `if` there on something the compiler proves true by jump-threading time (a parameter
checked non-NULL above, or a struct field read back after a call). `RtTileRender` (`rttilerd.cpp`) got the
original's CFG and size with `if (camera) { ... }` around everything from the first dereference of `tileCamera`;
`if (tileRenderType == 1)` on the constant parameter doesn't work (IPSCCP folds it before the block reaches jump
threading), nor do `if (1)`, `do { } while (0)` or a GEP like `if (oldView)` (InstCombine folds them first).
