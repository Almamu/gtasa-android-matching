# arm64 keeps a "the index gives the node back" test that armv7 folds away

Family: 4.2

**Symptom:** an index computed from a pointer difference (`node - pipeline->nodes`) and stored in a 32-bit variable;
armv7 matches without any test of it, but arm64 recomputes the element's address from the truncated index (`and x10,
x8, #0xffffffff; madd x10, x10, #size, base`) and compares it with the pointer (`cmp x10, x21; b.ne`) before the
bounds test.

**Try:** the test is in the source: `if (&pipeline->nodes[nodeIndex] == node && nodeIndex < pipeline->numNodes)`.
On armv7 the 32-bit exact division makes it always true and LLVM drops it; on arm64 the truncation to 32 bits keeps
it. `PipelineNode2Index` (inlined in `RxLockedPipeAddPath`, `RxLockedPipeSetEntryPoint`, `RxLockedPipeAddFragment`;
#1750).
