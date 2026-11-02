# A pointer-typed local has no const location

Family: 4.11

**Symptom:** `tools/dwcmp.py --loclists` (or `--inlined` for an inlined copy) shows ours starting with a constant
(`=0xffffffff r1/r0/r3`, `=0 r10`) where the original starts with a register (`r0/r1/r0/r3`, `r10`), and the
original's DWARF types the local as a pointer (`RxClusterDefinition *`) where ours has an integer.

**Try:** declare the locals with the DWARF's pointer type and write the constants as pointers (`NULL`,
`(RxClusterDefinition *)0xFFFFFFFF`). LLVM 5 only emits a constant location for integer and float constants; a null
pointer or an `inttoptr` constant gets a register. The code doesn't change. The opposite case: an inlined helper's
local whose list starts with `=0` in the original but with a register in ours has a `x = 0;` before its first `+=`
(`CalcUnlockPersistentMemSize`'s `blockSize`). `PipelineCalcNumUniqueClusters` and `RxLockedPipeUnlock` (p2define).
