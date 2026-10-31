# A null check after three set-up paths: nested `if (p)` blocks, not early returns

Family: 4.2

**Symptom:** after three paths that set a pointer (create, or take the parameter), the original keeps the pointer's
address in a phi spilled once at the join and has no row for the `if (!p) return NULL;` after them; ours spills in one
path too, 2 bytes more. The line table has the null-source path first and the allocation tests one level deeper
than the create (`if (p)` blocks).

**Try:** the line table's shape: `if (!sourceImage) { p = Create(); if (p) { if (Alloc(p) == NULL) return NULL;
Set(p); } } else { if (RwImageGetDepth(sourceImage) != 32) { ...same... } else p = sourceImage; } if (!p) return
NULL;`. `TextureRasterDefaultBuildMipmaps` (`src/RWMBR/SDK/src/batextur.cpp`) matched. A call and its test on one
column (`973:17` for both) means the condition starts with the call: `if (Alloc(p) == NULL)`, not `if (!Alloc(p))`.
