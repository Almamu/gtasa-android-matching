# Outputs advanced in the for increment

Family: 4.5

**Symptom:** a loop over vertices one spill slot and 4 bytes off (`x86matbl.cpp`'s `_rpSkinGenericMatrixBlend`): the
original walks the two input arrays as two pointers (biased by 4 and 8) and both outputs by one shared byte offset,
ours shares one offset for the inputs. Indexing the inputs or walking them by pointer didn't change it.

**Try:** advance the output byte pointers in the loop's increment (`for (i = 0; i < numVertices; vertices += stride,
normals += stride, ++i)`) and index the inputs (`&originalVertices[i]`). The line table had the increments on lines
of their own between the `for` and the body's first declaration, and the DWARF has no per-vertex pointer locals.
