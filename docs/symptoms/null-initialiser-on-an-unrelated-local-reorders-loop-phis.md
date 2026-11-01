# Two induction variables' start values swap registers: an `= NULL` initialiser elsewhere

Family: 4.5

**Symptom:** a loop matches but for the registers of two induction variables set up in its preheader: the original
computes the pointer's start first (`add.w r2, r8, #4; ... adds r3, r6, #1`), ours the counter's (`adds r2, r6, #1;
... add.w r3, r8, #4`), and the two registers are swapped through the body. Statement orders, the increments' order
and the loop condition's form change nothing.

**Try:** permute the loop header's phis by IR surgery (`-S -emit-llvm`, reorder, compile with
`-Xclang -disable-llvm-passes`; all 24 orders of four phis take a second) to find the pair whose order matters,
then `tools/m2rorder.py --search` for the alloca changes that give it. `RpBuildMeshGenerateTrivialTriStrip`
(bameshop) matched when the counter's phi came before the triangle pointer's; of the changes m2rorder listed, the
only one the DWARF allows (it lists no other local, and the others are parameters or a local used in one block) was
taking `result` off mem2reg's quick path with a second store: `RpMeshHeader *result = NULL;`. The null initialiser
leaves no trace in the DWARF (its `dbg.value` never resolves), as with `outMeshInfo` in the same file.
