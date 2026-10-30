# Inlined destructors duplicated per exit

Family: 4.2

**Symptom:** the original has two copies of the local objects' inlined destructors (`OSArray::~OSArray`, three
`free` tests each), one on an early `return NULL` path that then jumps to the shared epilogue, one before the normal
return; ours has one copy that both paths share, and its own block order. The DWARF's top lexical block (with all
the locals) starts after the function's first test, and the destructors' call line is a closing brace a few lines
before the function's own.

**Try:** the body inside `if (test) { ... }` with the early return inside it and `return x;` after the block, not
`if (!test) return x;` first. Leaving the block runs its cleanups for two destinations (the early return and the
code after the block), and the threaded cleanup switch duplicates them. `_rpGeometryNativeRead` (native.cpp):
`if (RpGeometryGetFlags(geometry) & rpGEOMETRYNATIVE) { ... if (!RwStreamRead(...)) return NULL; ... }
return geometry;`.
