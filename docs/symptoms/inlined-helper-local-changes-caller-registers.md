# A local of an inlined helper changes the caller's registers

Family: 4.11

**Symptom:** a caller with every instruction right but other registers and spills throughout (more than 20
instructions longer, `tools/idiff.py` ratio under 0.5), while the helper it inlines matches as its own out-of-line
copy. Statement order, branch forms, flags and `-g` change nothing, and edits to the caller's IR order only give
partial, unrelated improvements.

**Try:** read the helper's own locals, not just the inlined copy's: `llvm-dwarfdump --name=HELPER --show-children`
on the abstract origin (`DW_AT_inline`) lists every local, including ones the inlined copy leaves out because they
have no location. `_rxOpenGLInstance` (`RWMBR/SDK/world/pipe/p2/mbr/openglpipe.cpp`) matched once
`_rxOpenGLMeshGetNumVerticesAndMinIndex`'s loop read each index into the `const RxVertexIndex index` that its DWARF
declares in a block of the loop (line 568), and compared `minVertIdx > index` (the load's column is in the first
`if`). Without that local, the helper's out-of-line copy still matched; only the vectorised copy inlined into the
caller came out in another order, which changed register allocation in the whole caller.
